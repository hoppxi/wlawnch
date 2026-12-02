#include "../helpers/logger.hpp"
#include "application.hpp"

#include <algorithm>
#include <cstdint>
#include <thread>
#include <unistd.h>

namespace Wlawnch::App {

void Application::resize(int width, int height) {
  try {
    if (!registry || !registry->shm)
      return;
    buffer.create(registry->shm, width, height);
    render_frame_impl();
  } catch (const std::exception &e) {
    Wlawnch::Logger::log("App", Wlawnch::Logger::LogLevel::ERROR, e.what());
    stop();
  }
}
void Application::render_frame() {
  auto now = std::chrono::steady_clock::now();
  auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(
      now - last_render_time);

  if (elapsed.count() >= 16) {
    render_frame_impl();
    return;
  }

  render_pending = true;
  if (wakeup_state && !wakeup_state->throttle_active.exchange(true)) {
    int wait_ms = static_cast<int>(16 - elapsed.count());
    auto state = wakeup_state;
    std::thread([state, wait_ms]() {
      std::this_thread::sleep_for(std::chrono::milliseconds(wait_ms));
      state->throttle_active = false;
      if (state->alive.load() && state->fd >= 0) {
        uint64_t val = 1;
        ssize_t ignored = write(state->fd, &val, sizeof(val));
        (void)ignored;
      }
    }).detach();
  }
}

void Application::render_frame_impl() {
  if (!layer_surface || !layer_surface->is_configured() || !buffer.is_valid())
    return;

  render_pending = false;
  const auto &cfg = config_mgr_.Get();

  Core::Window::Render::RenderState state;
  if (keyboard) {
    state.search_text = keyboard->get_text();
    state.caret_position = keyboard->get_caret();
    state.input_selected = keyboard->is_input_selected();
    state.selected_index = keyboard->get_selected_index();
  }

  {
    std::lock_guard<std::mutex> lock(results_mutex);
    state.results = current_results;
  }

  state.breadcrumb_trail.reserve(nav_stack.size());
  for (const auto &lvl : nav_stack) {
    state.breadcrumb_trail.push_back(lvl.label);
  }

  int total_results = static_cast<int>(state.results.size());
  int visible_count = renderer.get_visible_count(buffer.get_height(), cfg);
  if (visible_count > 0 && total_results > 0) {
    if (state.selected_index < scroll_offset) {
      scroll_offset = state.selected_index;
    } else if (state.selected_index >= scroll_offset + visible_count) {
      scroll_offset = state.selected_index - visible_count + 1;
    }
    int max_offset = std::max(0, total_results - visible_count);
    scroll_offset = std::clamp(scroll_offset, 0, max_offset);
  } else {
    scroll_offset = 0;
  }
  state.scroll_offset = scroll_offset;

  BLContext &ctx = buffer.get_context();
  renderer.render(ctx, buffer.get_width(), buffer.get_height(), cfg, state);
  ctx.flush(BL_CONTEXT_FLUSH_SYNC);

  layer_surface->commit(buffer.get_wl_buffer());
  last_render_time = std::chrono::steady_clock::now();
}

} // namespace Wlawnch::App
