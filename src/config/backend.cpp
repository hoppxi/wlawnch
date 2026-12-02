#include "backend.hpp"
#include "../helpers/logger.hpp"

#include <algorithm>
#include <sstream>
#include <string_view>
#include <toml++/toml.hpp>
#include <vector>

namespace Wlawnch::Config {

namespace {

const toml::table *get_table(const toml::table &root, std::string_view path) {
  auto node = root.at_path(path);
  return (node && node.is_table()) ? node.as_table() : nullptr;
}

std::vector<std::string> read_string_list(const toml::node *node) {
  std::vector<std::string> out;
  if (!node)
    return out;
  if (auto s = node->as_string()) {
    if (!s->get().empty())
      out.push_back(s->get());
    return out;
  }
  if (auto arr = node->as_array()) {
    for (const auto &el : *arr) {
      if (auto s = el.as_string(); s && !s->get().empty()) {
        out.push_back(s->get());
      }
    }
  }
  return out;
}

std::vector<std::string> split_ws(const std::string &s) {
  std::istringstream ss(s);
  std::vector<std::string> out;
  std::string tok;
  while (ss >> tok)
    out.push_back(std::move(tok));
  return out;
}

void apply_general(LawnchContext *ctx, const toml::table &root,
                   BackendState &state) {
  const toml::table *t = get_table(root, "general");
  if (!t)
    return;

  if (auto b = (*t)["resolve-icons"].as_boolean()) {
    lawnch_set_resolve_icons(ctx, b->get());
  }

  if (auto v = (*t)["icon-theme"].as_string()) {
    lawnch_set_icon_theme(ctx, v->get().c_str());
  }

  if (const toml::table *icon = get_table(*t, "icon")) {
    if (auto v = (*icon)["theme"].as_string()) {
      lawnch_set_icon_theme(ctx, v->get().c_str());
    }
    if (icon->contains("dirs")) {
      auto dirs = read_string_list((*icon)["dirs"].node());
      std::vector<const char *> ptrs;
      ptrs.reserve(dirs.size() + 1);
      for (const auto &d : dirs)
        ptrs.push_back(d.c_str());
      ptrs.push_back(nullptr);
      lawnch_set_icon_dirs(ctx, dirs.empty() ? nullptr : ptrs.data());
    }
  }

  if (auto v = (*t)["locale"].as_string()) {
    lawnch_set_locale(ctx, v->get().c_str());
  }

  if (const toml::table *h = get_table(*t, "history")) {
    bool changed = false;
    if (auto v = (*h)["enable"].as_boolean()) {
      state.history_enable = v->get();
      changed = true;
    }
    if (auto v = (*h)["max-size"].as_integer()) {
      state.history_max_size = static_cast<int>(v->get());
      changed = true;
    }
    if (changed) {
      lawnch_set_history(ctx, state.history_enable, state.history_max_size);
    }
  }

  if (const toml::table *p = get_table(*t, "pins")) {
    if (auto v = (*p)["enable"].as_boolean()) {
      state.pins_enable = v->get();
      lawnch_set_pins_enabled(ctx, state.pins_enable);
    }
  }
}

void apply_launch(const toml::table &root, LaunchPolicy &launch) {
  const toml::table *t = get_table(root, "launch");
  if (!t)
    return;

  if (auto v = (*t)["terminal"].as_string())
    launch.terminal = v->get();
  if (auto v = (*t)["terminal-flag"].as_string())
    launch.terminal_flag = v->get();
  if (auto v = (*t)["wrapper"].as_string()) {
    launch.wrapper = split_ws(v->get());
  } else if (t->contains("wrapper")) {
    launch.wrapper = read_string_list((*t)["wrapper"].node());
  }
}

void apply_routing(const toml::table &root, RoutingPolicy &routing) {
  const toml::table *t = get_table(root, "routing");
  if (!t)
    return;

  if (t->contains("default-modules")) {
    routing.default_modules = read_string_list((*t)["default-modules"].node());
  }
  if (t->contains("forced-modules")) {
    routing.forced_modules = read_string_list((*t)["forced-modules"].node());
  }

  if (const toml::table *trigs = get_table(*t, "triggers")) {
    routing.triggers.clear();
    for (const auto &[k, v] : *trigs) {
      std::string trig(k.str());
      if (auto mod = v.as_string();
          mod && !trig.empty() && !mod->get().empty()) {
        routing.triggers.emplace_back(std::move(trig), mod->get());
      }
    }
    std::sort(routing.triggers.begin(), routing.triggers.end(),
              [](const auto &a, const auto &b) {
                return a.first.size() > b.first.size();
              });
  }
}

void apply_modifiers(const toml::table &root,
                     std::vector<ModifierRule> &modifiers) {
  auto arr = root["modifier"].as_array();
  if (!arr)
    return;

  modifiers.clear();
  for (const auto &node : *arr) {
    const toml::table *t = node.as_table();
    if (!t)
      continue;

    ModifierRule rule;
    if (auto v = (*t)["trigger"].as_string())
      rule.trigger = v->get();
    if (auto v = (*t)["expanded"].as_string())
      rule.expanded = v->get();
    if (auto v = (*t)["type"].as_string())
      rule.type = v->get();
    if (t->contains("scope"))
      rule.scopes = read_string_list((*t)["scope"].node());
    if (rule.scopes.empty())
      rule.scopes.push_back("*");

    if (!rule.trigger.empty())
      modifiers.push_back(std::move(rule));
  }
}

void apply_modules(LawnchContext *ctx, const toml::table &root) {
  const toml::table *t = get_table(root, "module");
  if (!t)
    return;

  for (const auto &[key, val] : *t) {
    std::string module_id(key.str());
    const toml::table *mt = val.as_table();
    if (!mt)
      continue;

    for (const auto &[mk, mv] : *mt) {
      std::string mk_str(mk.str());
      if (mk_str == "enable")
        continue;

      if (auto s = mv.as_string()) {
        lawnch_module_set_config(ctx, module_id.c_str(), mk_str.c_str(),
                                 s->get().c_str());
      } else if (auto i = mv.as_integer()) {
        std::string v = std::to_string(i->get());
        lawnch_module_set_config(ctx, module_id.c_str(), mk_str.c_str(),
                                 v.c_str());
      } else if (auto f = mv.as_floating_point()) {
        std::string v = std::to_string(f->get());
        lawnch_module_set_config(ctx, module_id.c_str(), mk_str.c_str(),
                                 v.c_str());
      } else if (auto b = mv.as_boolean()) {
        lawnch_module_set_config(ctx, module_id.c_str(), mk_str.c_str(),
                                 b->get() ? "true" : "false");
      } else if (auto arr = mv.as_array()) {
        std::string joined;
        for (size_t idx = 0; idx < arr->size(); ++idx) {
          if (idx > 0)
            joined += ", ";
          if (auto sv = (*arr)[idx].as_string())
            joined += sv->get();
        }
        lawnch_module_set_config(ctx, module_id.c_str(), mk_str.c_str(),
                                 joined.c_str());
      }
    }

    if (auto b = (*mt)["enable"].as_boolean()) {
      if (b->get()) {
        lawnch_module_enable(ctx, module_id.c_str());
      } else {
        lawnch_module_disable(ctx, module_id.c_str());
      }
    }
  }
}

} // namespace

bool apply_backend_config(LawnchContext *ctx, const std::string &path,
                          BackendState &state, bool reset) {
  if (!ctx || path.empty())
    return false;

  toml::table tbl;
  try {
    tbl = toml::parse_file(path);
  } catch (const toml::parse_error &e) {
    Wlawnch::Logger::log("Config", Wlawnch::Logger::LogLevel::WARNING,
                         "Unable to parse backend config '" + path +
                             "': " + std::string(e.what()));
    return false;
  }

  if (reset) {
    lawnch_reset_config(ctx);
    state = BackendState{};
  }

  apply_general(ctx, tbl, state);
  apply_launch(tbl, state.policy.launch);
  apply_routing(tbl, state.policy.routing);
  apply_modifiers(tbl, state.policy.modifiers);

  if (const toml::table *results = get_table(tbl, "widget.results")) {
    if (auto v = (*results)["limit"].as_integer()) {
      lawnch_set_results_limit(ctx, static_cast<int>(v->get()));
    }
  }

  apply_modules(ctx, tbl);
  return true;
}

} // namespace Wlawnch::Config
