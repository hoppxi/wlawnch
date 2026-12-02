#pragma once

#include "../config/ui.hpp"
#include "history.hpp"
#include "keybinding_manager.hpp"
#include <functional>
#include <string>
#include <vector>
#include <xkbcommon/xkbcommon.h>

namespace Wlawnch::Core::Window::Input {

struct KeyboardCallbacks {
  std::function<void()> on_update;
  std::function<void(int index)> on_execute;
  std::function<void()> on_stop;
  std::function<void()> on_render;
  std::function<void(int index)> on_submenu_enter;
  std::function<void()> on_submenu_back;
  std::function<void(const std::string &trigger)> on_context_switch;
  std::function<void(int index)> on_pin;
  std::function<void(int index)> on_unpin;
  std::function<std::string(const std::string &word, const std::string &scope)>
      on_expand_abbr;
};

class Keyboard {
public:
  Keyboard(History &history, KeyboardCallbacks callbacks,
           KeybindingManager &keybindings,
           const Wlawnch::Config::UiConfig &config);

  void handle_key(uint32_t keycode, xkb_keysym_t sym,
                  struct xkb_state *xkb_state);

  void set_result_count(int count);
  void set_result_has_submenu(int index, bool has);
  bool get_result_has_submenu(int index) const;

  const std::string &get_text() const { return search_text; }
  void set_text(const std::string &text, bool notify = true);
  int get_caret() const { return caret_position; }
  int get_selected_index() const { return selected_index; }
  void set_selected_index(int idx) { selected_index = idx; }
  void set_reverse_navigation(bool reverse) { reverse_navigation = reverse; }
  bool is_input_selected() const { return input_selected; }

  void set_context_scope(const std::string &scope) { context_scope = scope; }
  const std::string &get_context_scope() const { return context_scope; }

  void clear();

private:
  History &history;
  KeybindingManager &keybindings;
  KeyboardCallbacks callbacks;

  std::string search_text;
  std::string context_scope = "*";
  int caret_position = 0;
  int selected_index = 0;
  bool input_selected = false;
  bool reverse_navigation = false;

  int result_count = 0;
  std::vector<bool> current_has_submenu;

  void push_undo();
  bool is_continuation_byte(char c);
};

} // namespace Wlawnch::Core::Window::Input
