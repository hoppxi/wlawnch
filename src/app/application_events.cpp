#include "../helpers/logger.hpp"
#include "../helpers/string.hpp"
#include "application.hpp"
#include "launcher.hpp"
#include "router.hpp"

#include <algorithm>
#include <utility>
#include <vector>

namespace Wlawnch::App {

std::vector<Core::Window::Render::GuiResult>
Application::build_module_help_results() {
  std::vector<Core::Window::Render::GuiResult> out;
  LawnchModuleInfoSet mods{nullptr, 0};
  if (lawnch_get_modules(ctx_.get(), &mods) != LAWNCH_OK)
    return out;

  for (size_t i = 0; i < mods.count; ++i) {
    const auto &m = mods.items[i];
    if (!m.enabled || !m.abi_compatible || !m.id)
      continue;

    std::string primary_trig;
    std::string trig_label;
    for (const auto &[trig, mod_id] : client_policy_.routing.triggers) {
      if (mod_id == m.id) {
        if (primary_trig.empty())
          primary_trig = trig;
        if (!trig_label.empty())
          trig_label += ", ";
        trig_label += trig;
      }
    }

    Core::Window::Render::GuiResult r;
    r.module_id = m.id;
    r.item_id = std::string("help:") + m.id;
    r.name = !trig_label.empty() ? trig_label : (m.name ? m.name : m.id);
    r.comment = m.description && *m.description ? m.description
                                                : (m.name ? m.name : m.id);
    r.icon = "system-search";
    r.track_history = false;
    r.is_help_entry = true;
    r.help_insert_text = primary_trig;
    out.push_back(std::move(r));
  }

  lawnch_module_info_free(&mods);
  return out;
}

void Application::on_keyboard_update() {
  if (!ctx_)
    return;

  std::string text = keyboard ? keyboard->get_text() : "";
  std::string scope = keyboard ? keyboard->get_context_scope() : "*";

  LawnchResultSet rs{nullptr, 0};
  LawnchStatus st = LAWNCH_OK;
  bool inside_submenu = !nav_stack.empty();

  if (inside_submenu) {
    const NavLevel &lvl = nav_stack.back();
    std::string expanded = modifiers_.expand_alias(text, lvl.module_id);
    LawnchSubmenuRef ref{};
    ref.valid = true;
    ref.module_id = lvl.module_id.c_str();
    ref.submenu_kind =
        lvl.submenu_kind.empty() ? nullptr : lvl.submenu_kind.c_str();
    ref.token = lvl.token.c_str();
    st = lawnch_query_submenu(ctx_.get(), &ref, expanded.c_str(), &rs);
  } else {
    QueryRoute route = resolve_query_route(scope, text, client_policy_.routing);
    std::string expanded =
        modifiers_.expand_alias(route.effective_term, route.active_scope);

    if (route.modules.empty()) {
      st = lawnch_query(ctx_.get(), nullptr, expanded.c_str(), &rs);
    } else if (route.modules.size() == 1) {
      st = lawnch_query(ctx_.get(), route.modules.front().c_str(),
                        expanded.c_str(), &rs);
    } else {
      std::vector<const char *> ptrs;
      ptrs.reserve(route.modules.size());
      for (const auto &id : route.modules)
        ptrs.push_back(id.c_str());
      st = lawnch_query_many(ctx_.get(), ptrs.data(), ptrs.size(),
                             expanded.c_str(), &rs);
    }
  }

  std::shared_ptr<ResultSetOwner> raw_owner;
  std::vector<Core::Window::Render::GuiResult> results;
  if (st == LAWNCH_OK) {
    raw_owner = std::make_shared<ResultSetOwner>(rs);
    results = marshal_results(raw_owner->raw());
  } else {
    lawnch_results_free(&rs);
    if (st != LAWNCH_ERR_MODULE_NOT_FOUND) {
      const char *err = lawnch_last_error();
      Wlawnch::Logger::log("App", Wlawnch::Logger::LogLevel::WARNING,
                           err ? err : lawnch_status_string(st));
    }
  }

  if (!inside_submenu && results.empty() && text.empty() &&
      config_mgr_.Get().results_show_help) {
    results = build_module_help_results();
    raw_owner.reset();
  }

  on_search_results(std::move(results), std::move(raw_owner));
}

void Application::on_search_results(
    std::vector<Core::Window::Render::GuiResult> results,
    std::shared_ptr<ResultSetOwner> raw_owner) {
  {
    std::lock_guard<std::mutex> lock(results_mutex);
    current_results = std::move(results);
    active_result_set_ = std::move(raw_owner);
  }
  scroll_offset = 0;

  if (keyboard) {
    std::lock_guard<std::mutex> lock(results_mutex);
    keyboard->set_result_count(static_cast<int>(current_results.size()));
    for (size_t i = 0; i < current_results.size(); ++i) {
      keyboard->set_result_has_submenu(static_cast<int>(i),
                                       current_results[i].has_submenu);
    }
    keyboard->set_selected_index(0);
  }

  render_frame();
}

void Application::on_keyboard_execute(int index) {
  Core::Window::Render::GuiResult matched;
  std::shared_ptr<ResultSetOwner> raw_owner;
  const LawnchResult *raw_item = nullptr;

  {
    std::lock_guard<std::mutex> lock(results_mutex);
    if (index < 0 || index >= static_cast<int>(current_results.size()))
      return;
    matched = current_results[static_cast<size_t>(index)];
    raw_owner = active_result_set_;
    if (raw_owner && static_cast<size_t>(index) < raw_owner->raw().count) {
      raw_item = &raw_owner->raw().items[static_cast<size_t>(index)];
    }
  }

  if (matched.is_help_entry) {
    if (!matched.help_insert_text.empty() && keyboard) {
      keyboard->set_selected_index(0);
      keyboard->set_text(matched.help_insert_text + " ", true);
    } else if (!matched.module_id.empty()) {
      on_context_switch(matched.module_id);
    }
    return;
  }

  if (!raw_item)
    return;

  if (raw_item->track_history && raw_item->module_id && raw_item->item_id) {
    lawnch_record_usage(ctx_.get(), raw_item->module_id, raw_item->item_id);
  }

  if (raw_item->action.kind == LAWNCH_ACTION_CUSTOM) {
    CustomCallbacks custom_cb;
    custom_cb.on_requery = [this](const std::string &q) {
      if (keyboard)
        keyboard->set_text(q, true);
    };
    custom_cb.on_switch_module = [this](const std::string &mod) {
      on_context_switch(mod);
    };
    CustomOutcome out = Launcher::dispatch_custom(
        raw_item->action.custom_kind ? raw_item->action.custom_kind : "",
        raw_item->action.custom_payload ? raw_item->action.custom_payload : "",
        custom_cb);
    if (out != CustomOutcome::KeepOpen)
      stop();
    return;
  }

  if (raw_item->action.kind == LAWNCH_ACTION_EXEC &&
      (raw_item->action.in_terminal ||
       !client_policy_.launch.wrapper.empty())) {
    if (raw_item->action.replace_process) {
      LawnchAction copied = raw_item->action;
      teardown_before_replace();
      Launcher::run_replace(copied, client_policy_.launch);
    }
    std::string err;
    if (!Launcher::spawn_exec(raw_item->action, client_policy_.launch, err)) {
      Wlawnch::Logger::log("App", Wlawnch::Logger::LogLevel::ERROR, err);
    }
    stop();
    return;
  }

  if (raw_item->action.kind == LAWNCH_ACTION_EXEC &&
      raw_item->action.replace_process) {
    LawnchActivationResult act{};
    teardown_before_replace();
    lawnch_activate(ctx_.get(), raw_item, &act);
    lawnch_activation_result_free(&act);
    return;
  }

  LawnchActivationResult act{};
  LawnchStatus st = lawnch_activate(ctx_.get(), raw_item, &act);
  if (st != LAWNCH_OK) {
    const char *err = lawnch_last_error();
    Wlawnch::Logger::log("App", Wlawnch::Logger::LogLevel::ERROR,
                         err ? err : lawnch_status_string(st));
    lawnch_activation_result_free(&act);
    return;
  }

  switch (act.outcome) {
  case LAWNCH_ACTIVATE_DONE:
    lawnch_activation_result_free(&act);
    stop();
    break;

  case LAWNCH_ACTIVATE_KEEP_OPEN:
    lawnch_activation_result_free(&act);
    on_keyboard_update();
    break;

  case LAWNCH_ACTIVATE_REQUERY: {
    std::string next_q = act.new_query ? act.new_query : "";
    lawnch_activation_result_free(&act);
    if (keyboard)
      keyboard->set_text(next_q, true);
    break;
  }

  case LAWNCH_ACTIVATE_SUBMENU: {
    if (act.submenu.valid && act.submenu.module_id && act.submenu.token) {
      std::string saved = keyboard ? keyboard->get_text() : "";
      nav_stack.push_back(
          {act.submenu.module_id,
           act.submenu.submenu_kind ? act.submenu.submenu_kind : "",
           act.submenu.token, matched.name, std::move(saved)});
      lawnch_activation_result_free(&act);
      if (keyboard) {
        keyboard->clear();
        keyboard->set_text("", true);
      } else {
        on_keyboard_update();
      }
    } else {
      lawnch_activation_result_free(&act);
    }
    break;
  }

  case LAWNCH_ACTIVATE_ERROR:
    Wlawnch::Logger::log("App", Wlawnch::Logger::LogLevel::ERROR,
                         act.message ? act.message
                                     : "Module activation failed");
    lawnch_activation_result_free(&act);
    break;
  }
}

void Application::on_keyboard_render() { render_frame(); }

void Application::on_submenu_enter(int index) {
  Core::Window::Render::GuiResult item;
  {
    std::lock_guard<std::mutex> lock(results_mutex);
    if (index < 0 || index >= static_cast<int>(current_results.size()))
      return;
    item = current_results[static_cast<size_t>(index)];
  }
  if (!item.has_submenu || item.submenu_module_id.empty() ||
      item.submenu_token.empty()) {
    return;
  }

  std::string saved_input = keyboard ? keyboard->get_text() : "";
  nav_stack.push_back({item.submenu_module_id, item.submenu_kind,
                       item.submenu_token,
                       item.name.empty() ? item.submenu_token : item.name,
                       std::move(saved_input)});

  if (keyboard) {
    keyboard->clear();
    keyboard->set_text("", true);
  } else {
    on_keyboard_update();
  }
}

void Application::on_submenu_back() {
  if (nav_stack.empty())
    return;

  NavLevel prev = std::move(nav_stack.back());
  nav_stack.pop_back();

  if (keyboard) {
    keyboard->set_selected_index(0);
    keyboard->set_text(prev.saved_input, true);
  } else {
    on_keyboard_update();
  }
}

void Application::on_context_switch(const std::string &target) {
  nav_stack.clear();
  if (!keyboard) {
    on_keyboard_update();
    return;
  }

  keyboard->set_selected_index(0);
  if (target == "*" || target.empty()) {
    keyboard->set_context_scope("*");
    keyboard->set_text("", true);
    return;
  }

  // Support switching either by trigger string (":app") or direct module ID
  // ("app").
  if (target[0] == ':' || target[0] == '=' || target[0] == '>') {
    keyboard->set_context_scope("*");
    keyboard->set_text(target + " ", true);
  } else {
    keyboard->set_context_scope(target);
    keyboard->set_text("", true);
  }
}

void Application::on_pin(int index) {
  Core::Window::Render::GuiResult item;
  {
    std::lock_guard<std::mutex> lock(results_mutex);
    if (index < 0 || index >= static_cast<int>(current_results.size()))
      return;
    item = current_results[static_cast<size_t>(index)];
  }

  if (item.is_help_entry || item.module_id.empty() || item.item_id.empty())
    return;

  lawnch_pin(ctx_.get(), item.module_id.c_str(), item.item_id.c_str(),
             item.name.c_str(), item.icon.c_str(), item.comment.c_str());
  on_keyboard_update();
}

void Application::on_unpin(int index) {
  Core::Window::Render::GuiResult item;
  {
    std::lock_guard<std::mutex> lock(results_mutex);
    if (index < 0 || index >= static_cast<int>(current_results.size()))
      return;
    item = current_results[static_cast<size_t>(index)];
  }

  if (item.is_help_entry || item.module_id.empty() || item.item_id.empty())
    return;

  lawnch_unpin(ctx_.get(), item.module_id.c_str(), item.item_id.c_str());
  on_keyboard_update();
}

void Application::on_pointer_scroll(double delta) {
  int total_results = 0;
  {
    std::lock_guard<std::mutex> lock(results_mutex);
    total_results = static_cast<int>(current_results.size());
  }
  if (total_results <= 0 || !keyboard)
    return;

  const auto &cfg = config_mgr_.Get();
  int step = delta > 0 ? 1 : -1;
  int selected = keyboard->get_selected_index();

  if (cfg.results_scroll == "fixed") {
    int visible_count =
        std::max(1, renderer.get_visible_count(buffer.get_height(), cfg));
    int max_offset = std::max(0, total_results - visible_count);
    scroll_offset = std::clamp(scroll_offset + step, 0, max_offset);
    if (selected < scroll_offset) {
      keyboard->set_selected_index(scroll_offset);
    } else if (selected >= scroll_offset + visible_count) {
      keyboard->set_selected_index(
          std::min(total_results - 1, scroll_offset + visible_count - 1));
    }
  } else {
    int next = std::clamp(selected + step, 0, total_results - 1);
    keyboard->set_selected_index(next);
  }

  render_frame();
}

} // namespace Wlawnch::App
