#include "application.hpp"
#include "../config/backend.hpp"
#include "../helpers/fs.hpp"
#include "../helpers/logger.hpp"
#include "router.hpp"

#include <cerrno>
#include <cstdint>
#include <cstring>
#include <filesystem>
#include <poll.h>
#include <stdexcept>
#include <sys/eventfd.h>
#include <unistd.h>
#include <utility>
#include <vector>

namespace fs = std::filesystem;

namespace Wlawnch::App {

namespace {

Wlawnch::Logger::LogLevel map_log_level(LawnchLogLevel lvl) {
  switch (lvl) {
  case LAWNCH_LOG_CRITICAL:
    return Wlawnch::Logger::LogLevel::CRITICAL;
  case LAWNCH_LOG_ERROR:
    return Wlawnch::Logger::LogLevel::ERROR;
  case LAWNCH_LOG_WARNING:
    return Wlawnch::Logger::LogLevel::WARNING;
  case LAWNCH_LOG_INFO:
    return Wlawnch::Logger::LogLevel::INFO;
  case LAWNCH_LOG_DEBUG:
    return Wlawnch::Logger::LogLevel::DEBUG;
  }
  return Wlawnch::Logger::LogLevel::INFO;
}

} // namespace

Application::Application(std::unique_ptr<IPC::Server> ipc,
                         std::optional<std::string> config_path,
                         std::optional<std::string> merge_config_path,
                         bool verbose, bool print_logs)
    : ipc_server(std::move(ipc)), ctx_(nullptr, &lawnch_destroy),
      wakeup_state(std::make_shared<WakeupState>()) {
  std::string log_path = Wlawnch::Fs::get_log_path("wlawnch").string();
  Wlawnch::Logger::init(log_path, verbose, print_logs);

  std::string cfg_path = config_path.value_or(
      (Wlawnch::Fs::get_config_home() / "wlawnch" / "config.toml").string());

  config_mgr_.Load(cfg_path);
  if (merge_config_path.has_value()) {
    config_mgr_.Merge(*merge_config_path);
  }
  const auto &gui_cfg = config_mgr_.Get();

  LawnchConfig lcfg;
  lawnch_config_defaults(&lcfg);
  lcfg.client_id = "wlawnch";
  lcfg.resolve_icons = gui_cfg.result_item_icon_enable ||
                       (gui_cfg.preview_enable && gui_cfg.preview_icon_enable);
  lcfg.log_cb = [](void *, LawnchLogLevel lvl, const char *logger,
                   const char *msg) {
    Wlawnch::Logger::log(logger ? logger : "liblawnch", map_log_level(lvl),
                         msg ? msg : "");
  };

  LawnchContext *raw_ctx = nullptr;
  LawnchStatus st = lawnch_create_ex(&lcfg, &raw_ctx);
  if (st != LAWNCH_OK || !raw_ctx) {
    const char *err = lawnch_last_error();
    throw std::runtime_error(err && *err ? err : lawnch_status_string(st));
  }
  ctx_.reset(raw_ctx);

  Config::BackendState backend_state;
  if (fs::exists(cfg_path)) {
    Config::apply_backend_config(ctx_.get(), cfg_path, backend_state, false);
  }
  if (merge_config_path.has_value()) {
    Config::apply_backend_config(ctx_.get(), *merge_config_path, backend_state,
                                 false);
  }
  client_policy_ = std::move(backend_state.policy);
  modifiers_.set_rules(client_policy_.modifiers);

  wakeup_state->fd = ::eventfd(0, EFD_NONBLOCK | EFD_CLOEXEC);
  if (wakeup_state->fd < 0) {
    throw std::runtime_error("Failed to create eventfd: " +
                             std::string(std::strerror(errno)));
  }

  if (ipc_server) {
    ipc_server->init();
    ipc_server->set_on_kill([this]() { stop(); });
  }

  icon_renderer_ = std::make_unique<Wlawnch::Icons::IconRenderer>(ctx_.get());
  icon_renderer_->set_render_callback([this]() {
    render_pending = true;
    signal_wakeup();
  });

  fs::path preview_cache_dir =
      Wlawnch::Fs::get_cache_home() / "wlawnch" / "previews";
  image_cache_ =
      std::make_unique<Wlawnch::ImageCache::ImageCache>(preview_cache_dir);
  image_cache_->set_render_callback([this]() {
    render_pending = true;
    signal_wakeup();
  });

  renderer.set_icon_renderer(icon_renderer_.get());
  renderer.set_image_cache(image_cache_.get());

  Core::Window::Input::KeyboardCallbacks kb_cb;
  kb_cb.on_update = [this]() { on_keyboard_update(); };
  kb_cb.on_execute = [this](int index) { on_keyboard_execute(index); };
  kb_cb.on_stop = [this]() { stop(); };
  kb_cb.on_render = [this]() { on_keyboard_render(); };
  kb_cb.on_submenu_enter = [this](int index) { on_submenu_enter(index); };
  kb_cb.on_submenu_back = [this]() { on_submenu_back(); };
  kb_cb.on_context_switch = [this](const std::string &target) {
    on_context_switch(target);
  };
  kb_cb.on_pin = [this](int index) { on_pin(index); };
  kb_cb.on_unpin = [this](int index) { on_unpin(index); };
  kb_cb.on_expand_abbr = [this](const std::string &word,
                                const std::string &scope) -> std::string {
    std::string text = keyboard ? keyboard->get_text() : "";
    auto route = resolve_query_route(scope, text, client_policy_.routing);
    return modifiers_.expand_abbr(word, route.active_scope);
  };

  keyboard = std::make_unique<Core::Window::Input::Keyboard>(
      history, std::move(kb_cb), keybindings, gui_cfg);
  keyboard->set_reverse_navigation(gui_cfg.results_reverse);

  Core::Window::Input::PointerCallbacks ptr_cb;
  ptr_cb.on_scroll = [this](double delta) { on_pointer_scroll(delta); };
  pointer = std::make_unique<Core::Window::Input::Pointer>(std::move(ptr_cb));

  display = std::make_unique<Core::Window::Wayland::Display>();
  registry = std::make_unique<Core::Window::Wayland::Registry>(*display);

  if (!registry->has_required_globals()) {
    throw std::runtime_error(
        "Wayland compositor does not support required globals "
        "(compositor, shm, seat, wlr-layer-shell)");
  }

  // Attach seat listener immediately after registry bind so
  // wl_seat::capabilities is never consumed by an intervening roundtrip.
  seat = std::make_unique<Core::Window::Wayland::Seat>(registry->seat,
                                                       *keyboard, *pointer);

  layer_surface = std::make_unique<Core::Window::Wayland::LayerSurface>(
      registry->compositor, registry->layer_shell, registry->output);
  layer_surface->on_configure = [this](int w, int h) { resize(w, h); };
  layer_surface->on_closed = [this]() { stop(); };
  layer_surface->apply_config(gui_cfg);

  on_keyboard_update();
  display->roundtrip();
}

Application::~Application() {
  if (wakeup_state)
    wakeup_state->alive = false;

  icon_renderer_.reset();
  image_cache_.reset();
  active_result_set_.reset();

  buffer.destroy();

  seat.reset();
  layer_surface.reset();
  registry.reset();
  display.reset();

  if (wakeup_state && wakeup_state->fd >= 0) {
    ::close(wakeup_state->fd);
    wakeup_state->fd = -1;
  }

  ctx_.reset();
}

void Application::teardown_before_replace() {
  stop();
  icon_renderer_.reset();
  image_cache_.reset();
  layer_surface.reset();
  seat.reset();
  registry.reset();
  display.reset();
  ipc_server.reset();
}

void Application::signal_wakeup() {
  if (!wakeup_state || !wakeup_state->alive.load() || wakeup_state->fd < 0)
    return;
  uint64_t val = 1;
  ssize_t ignored = ::write(wakeup_state->fd, &val, sizeof(val));
  (void)ignored;
}

std::vector<Core::Window::Render::GuiResult>
Application::marshal_results(const LawnchResultSet &rs) {
  std::vector<Core::Window::Render::GuiResult> out;
  out.reserve(rs.count);
  for (size_t i = 0; i < rs.count; ++i) {
    const auto &src = rs.items[i];
    Core::Window::Render::GuiResult dst;
    if (src.module_id)
      dst.module_id = src.module_id;
    if (src.item_id)
      dst.item_id = src.item_id;
    if (src.name)
      dst.name = src.name;
    if (src.comment)
      dst.comment = src.comment;
    if (src.icon)
      dst.icon = src.icon;
    if (src.icon_path)
      dst.icon_path = src.icon_path;
    if (src.category)
      dst.category = src.category;
    if (src.preview_image)
      dst.preview_image_path = src.preview_image;
    dst.score = src.score;
    dst.track_history = src.track_history;
    dst.is_pinned = src.is_pinned;
    dst.action_kind = src.action.kind;
    dst.in_terminal = src.action.in_terminal;

    dst.has_submenu = src.submenu.valid;
    if (src.submenu.valid) {
      if (src.submenu.module_id)
        dst.submenu_module_id = src.submenu.module_id;
      if (src.submenu.submenu_kind)
        dst.submenu_kind = src.submenu.submenu_kind;
      if (src.submenu.token)
        dst.submenu_token = src.submenu.token;
    }

    out.push_back(std::move(dst));
  }
  return out;
}

void Application::stop() {
  if (keyboard)
    keyboard->clear();
  running = false;
  signal_wakeup();
}

void Application::run() {
  int display_fd = display->get_fd();
  int repeat_fd = seat ? seat->get_repeat_timer_fd() : -1;
  int ipc_fd = ipc_server ? ipc_server->get_fd() : -1;
  int wake_fd = wakeup_state ? wakeup_state->fd : -1;

  while (running) {
    while (display->prepare_read() != 0) {
      if (display->dispatch_pending() < 0) {
        running = false;
        break;
      }
    }
    if (!running) {
      display->cancel_read();
      break;
    }

    if (display->flush() < 0) {
      display->cancel_read();
      running = false;
      break;
    }

    std::vector<pollfd> fds;
    size_t idx_display = 0;
    fds.push_back({display_fd, POLLIN, 0});

    size_t idx_repeat = static_cast<size_t>(-1);
    if (repeat_fd >= 0) {
      idx_repeat = fds.size();
      fds.push_back({repeat_fd, POLLIN, 0});
    }

    size_t idx_ipc = static_cast<size_t>(-1);
    if (ipc_fd >= 0) {
      idx_ipc = fds.size();
      fds.push_back({ipc_fd, POLLIN, 0});
    }

    size_t idx_wake = static_cast<size_t>(-1);
    if (wake_fd >= 0) {
      idx_wake = fds.size();
      fds.push_back({wake_fd, POLLIN, 0});
    }

    int ret = ::poll(fds.data(), fds.size(), -1);
    if (ret < 0) {
      display->cancel_read();
      if (errno == EINTR)
        continue;
      break;
    }

    if (fds[idx_display].revents & (POLLERR | POLLHUP | POLLNVAL)) {
      display->cancel_read();
      running = false;
      break;
    }

    if (fds[idx_display].revents & POLLIN) {
      if (display->read_events() < 0) {
        running = false;
        break;
      }
      if (display->dispatch_pending() < 0) {
        running = false;
        break;
      }
    } else {
      display->cancel_read();
    }

    if (idx_repeat != static_cast<size_t>(-1) &&
        (fds[idx_repeat].revents & POLLIN)) {
      seat->handle_repeat();
    }

    if (idx_ipc != static_cast<size_t>(-1) && (fds[idx_ipc].revents & POLLIN)) {
      ipc_server->process_messages();
    }

    if (idx_wake != static_cast<size_t>(-1) &&
        (fds[idx_wake].revents & POLLIN)) {
      uint64_t val = 0;
      while (::read(wake_fd, &val, sizeof(val)) > 0) {
      }

      if (render_pending.load()) {
        render_frame_impl();
      }
    }
  }
}

} // namespace Wlawnch::App
