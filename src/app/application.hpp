#pragma once

#include "../config/manager.hpp"
#include "../config/policy.hpp"
#include "../helpers/image_cache.hpp"
#include "../icons/icon_renderer.hpp"
#include "../input/history.hpp"
#include "../input/keybinding_manager.hpp"
#include "../input/keyboard.hpp"
#include "../input/modifiers.hpp"
#include "../input/pointer.hpp"
#include "../ipc/server.hpp"
#include "../render/buffer.hpp"
#include "../render/render_state.hpp"
#include "../render/renderer.hpp"
#include "../wayland/display.hpp"
#include "../wayland/layer_surface.hpp"
#include "../wayland/registry.hpp"
#include "../wayland/seat.hpp"

#include <atomic>
#include <chrono>
#include <lawnch/lawnch.h>
#include <memory>
#include <mutex>
#include <optional>
#include <string>
#include <vector>

namespace Wlawnch::App {

class ResultSetOwner {
public:
  explicit ResultSetOwner(LawnchResultSet raw) noexcept : raw_(raw) {}
  ~ResultSetOwner() { lawnch_results_free(&raw_); }

  ResultSetOwner(const ResultSetOwner &) = delete;
  ResultSetOwner &operator=(const ResultSetOwner &) = delete;

  const LawnchResultSet &raw() const noexcept { return raw_; }

private:
  LawnchResultSet raw_{nullptr, 0};
};

class Application {
public:
  Application(std::unique_ptr<IPC::Server> ipc_server,
              std::optional<std::string> config_path,
              std::optional<std::string> merge_config_path,
              bool verbose = false, bool print_logs = false);
  ~Application();

  Application(const Application &) = delete;
  Application &operator=(const Application &) = delete;

  void run();
  void stop();

private:
  struct NavLevel {
    std::string module_id;
    std::string submenu_kind;
    std::string token;
    std::string label;
    std::string saved_input;
  };

  struct WakeupState {
    int fd = -1;
    std::atomic<bool> alive{true};
    std::atomic<bool> throttle_active{false};
  };

  void resize(int width, int height);
  void render_frame();
  void render_frame_impl();
  void signal_wakeup();
  void teardown_before_replace();

  std::vector<Core::Window::Render::GuiResult>
  marshal_results(const LawnchResultSet &rs);
  std::vector<Core::Window::Render::GuiResult> build_module_help_results();

  void on_keyboard_update();
  void on_keyboard_execute(int index);
  void on_keyboard_render();
  void on_submenu_enter(int index);
  void on_submenu_back();
  void on_context_switch(const std::string &target);
  void on_pin(int index);
  void on_unpin(int index);
  void on_pointer_scroll(double delta);
  void on_search_results(std::vector<Core::Window::Render::GuiResult> results,
                         std::shared_ptr<ResultSetOwner> raw_owner);

  std::unique_ptr<IPC::Server> ipc_server;
  Wlawnch::Config::ConfigManager config_mgr_;
  Wlawnch::Config::ClientPolicy client_policy_;
  Core::Window::Input::ModifierEngine modifiers_;

  // ctx_ must be declared before worker owners (icon_renderer_, image_cache_,
  // active_result_set_) so workers and result handles release before
  // lawnch_destroy().
  std::unique_ptr<LawnchContext, decltype(&lawnch_destroy)> ctx_;
  std::unique_ptr<Wlawnch::Icons::IconRenderer> icon_renderer_;
  std::unique_ptr<Wlawnch::ImageCache::ImageCache> image_cache_;

  std::unique_ptr<Core::Window::Wayland::Display> display;
  std::unique_ptr<Core::Window::Wayland::Registry> registry;
  std::unique_ptr<Core::Window::Wayland::LayerSurface> layer_surface;
  std::unique_ptr<Core::Window::Wayland::Seat> seat;

  Core::Window::Input::History history;
  Core::Window::Input::KeybindingManager keybindings;
  std::unique_ptr<Core::Window::Input::Keyboard> keyboard;
  std::unique_ptr<Core::Window::Input::Pointer> pointer;

  Core::Window::Render::Renderer renderer;
  Core::Window::Render::Buffer buffer;

  std::vector<NavLevel> nav_stack;
  std::vector<Core::Window::Render::GuiResult> current_results;
  std::shared_ptr<ResultSetOwner> active_result_set_;
  std::mutex results_mutex;
  int scroll_offset = 0;

  bool running = true;
  std::shared_ptr<WakeupState> wakeup_state;

  std::atomic<bool> render_pending{false};
  std::chrono::steady_clock::time_point last_render_time;
};

} // namespace Wlawnch::App
