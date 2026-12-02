#include "keyboard.hpp"
#include "../helpers/process.hpp"
#include <algorithm>

namespace Wlawnch::Core::Window::Input {

Keyboard::Keyboard(History &h, KeyboardCallbacks cb, KeybindingManager &kb,
                   const Wlawnch::Config::UiConfig &cfg)
    : history(h), keybindings(kb), callbacks(cb) {
  keybindings.load_config(cfg);
}

void Keyboard::set_result_count(int count) {
  result_count = count;
  current_has_submenu.resize(count, false);
  if (selected_index >= count)
    selected_index = std::max(0, count - 1);
}

void Keyboard::set_text(const std::string &text, bool notify) {
  search_text = text;
  caret_position = static_cast<int>(search_text.size());
  if (notify)
    callbacks.on_update();
}

void Keyboard::set_result_has_submenu(int index, bool has) {
  if (index >= 0 && index < static_cast<int>(current_has_submenu.size()))
    current_has_submenu[index] = has;
}

bool Keyboard::get_result_has_submenu(int index) const {
  if (index >= 0 && index < static_cast<int>(current_has_submenu.size()))
    return current_has_submenu[index];
  return false;
}

void Keyboard::clear() {
  search_text.clear();
  caret_position = 0;
  input_selected = false;
  selected_index = 0;
  result_count = 0;
  context_scope = "*";
  current_has_submenu.clear();
}

void Keyboard::push_undo() { history.push(search_text); }

bool Keyboard::is_continuation_byte(char c) { return (c & 0xC0) == 0x80; }

void Keyboard::handle_key(uint32_t keycode, xkb_keysym_t sym,
                          struct xkb_state *xkb_state) {
  uint32_t mods = 0;
  auto effective = static_cast<xkb_state_component>(XKB_STATE_MODS_DEPRESSED |
                                                    XKB_STATE_MODS_LATCHED);

  if (xkb_state_mod_name_is_active(xkb_state, XKB_MOD_NAME_CTRL, effective))
    mods |= MOD_CTRL;
  if (xkb_state_mod_name_is_active(xkb_state, XKB_MOD_NAME_ALT, effective))
    mods |= MOD_ALT;
  if (xkb_state_mod_name_is_active(xkb_state, XKB_MOD_NAME_SHIFT, effective))
    mods |= MOD_SHIFT;
  if (xkb_state_mod_name_is_active(xkb_state, "Mod4", effective) ||
      xkb_state_mod_name_is_active(xkb_state, XKB_MOD_NAME_LOGO, effective))
    mods |= MOD_SUPER;

  Action action = keybindings.get_action(sym, mods);

  switch (action) {
  case Action::SELECT_INPUT:
    if (!search_text.empty()) {
      input_selected = true;
      callbacks.on_render();
    }
    break;

  case Action::COPY:
    if (!search_text.empty()) {
      std::string escaped;
      for (char c : search_text) {
        if (c == '\'')
          escaped += "'\\''";
        else
          escaped += c;
      }
      Wlawnch::Proc::exec_detached("echo -n '" + escaped + "' | wl-copy");
    }
    break;

  case Action::CUT:
    if (!search_text.empty()) {
      push_undo();
      Wlawnch::Proc::exec_detached("echo -n '" + search_text + "' | wl-copy");
      search_text.clear();
      caret_position = 0;
      input_selected = false;
      callbacks.on_update();
    }
    break;

  case Action::PASTE: {
    std::string clipboard = Wlawnch::Proc::exec("wl-paste --no-newline");
    if (!clipboard.empty()) {
      push_undo();
      if (input_selected) {
        search_text.clear();
        caret_position = 0;
        input_selected = false;
      }
      search_text.insert(caret_position, clipboard);
      caret_position += static_cast<int>(clipboard.size());
      callbacks.on_update();
    }
    break;
  }

  case Action::CLEAR_INPUT:
    if (!search_text.empty()) {
      push_undo();
      search_text.clear();
      caret_position = 0;
      input_selected = false;
      callbacks.on_update();
    }
    break;

  case Action::UNDO: {
    std::string s = history.pop_undo();
    if (!s.empty()) {
      search_text = s;
      caret_position = static_cast<int>(search_text.size());
      input_selected = false;
      callbacks.on_update();
    }
    break;
  }

  case Action::EXIT:
    if (input_selected) {
      input_selected = false;
      callbacks.on_render();
    } else {
      callbacks.on_stop();
    }
    break;

  case Action::EXECUTE:
    if (callbacks.on_execute && selected_index >= 0 &&
        selected_index < result_count)
      callbacks.on_execute(selected_index);
    break;

  case Action::PIN:
    if (callbacks.on_pin && selected_index >= 0 &&
        selected_index < result_count)
      callbacks.on_pin(selected_index);
    break;

  case Action::UNPIN:
    if (callbacks.on_unpin && selected_index >= 0 &&
        selected_index < result_count)
      callbacks.on_unpin(selected_index);
    break;

  case Action::NAV_UP:
  case Action::QUERY_HISTORY_UP:
    if (reverse_navigation) {
      if (selected_index < result_count - 1) {
        selected_index++;
        callbacks.on_render();
      }
    } else if (selected_index > 0) {
      selected_index--;
      callbacks.on_render();
    }
    break;

  case Action::NAV_DOWN:
  case Action::QUERY_HISTORY_DOWN:
    if (reverse_navigation) {
      if (selected_index > 0) {
        selected_index--;
        callbacks.on_render();
      }
    } else if (selected_index < result_count - 1) {
      selected_index++;
      callbacks.on_render();
    }
    break;

  case Action::NAV_LEFT:
    if (caret_position > 0) {
      caret_position--;
      while (caret_position > 0 &&
             is_continuation_byte(search_text[caret_position]))
        caret_position--;
      input_selected = false;
      callbacks.on_render();
    }
    break;

  case Action::NAV_RIGHT:
    if (caret_position < static_cast<int>(search_text.size())) {
      caret_position++;
      while (caret_position < static_cast<int>(search_text.size()) &&
             is_continuation_byte(search_text[caret_position]))
        caret_position++;
      input_selected = false;
      callbacks.on_render();
    }
    break;

  case Action::NAV_WORD_BACK:
    if (caret_position > 0) {
      int pos = caret_position;
      while (pos > 0 && search_text[pos - 1] == ' ')
        pos--;
      while (pos > 0 && search_text[pos - 1] != ' ')
        pos--;
      if (pos < caret_position) {
        caret_position = pos;
        input_selected = false;
        callbacks.on_render();
      }
    }
    break;

  case Action::NAV_WORD_FWD:
    if (caret_position < static_cast<int>(search_text.size())) {
      int pos = caret_position;
      while (pos < static_cast<int>(search_text.size()) &&
             search_text[pos] != ' ')
        pos++;
      while (pos < static_cast<int>(search_text.size()) &&
             search_text[pos] == ' ')
        pos++;
      if (pos > caret_position) {
        caret_position = pos;
        input_selected = false;
        callbacks.on_render();
      }
    }
    break;

  case Action::NAV_HOME:
    caret_position = 0;
    input_selected = false;
    callbacks.on_render();
    break;

  case Action::NAV_END:
    caret_position = static_cast<int>(search_text.size());
    input_selected = false;
    callbacks.on_render();
    break;

  case Action::DELETE_CHAR_BACK:
    if (input_selected) {
      search_text.clear();
      caret_position = 0;
      input_selected = false;
      callbacks.on_update();
    } else if (!search_text.empty() && caret_position > 0) {
      int prev_pos = caret_position - 1;
      while (prev_pos > 0 && is_continuation_byte(search_text[prev_pos]))
        prev_pos--;
      search_text.erase(prev_pos, caret_position - prev_pos);
      caret_position = prev_pos;
      callbacks.on_update();
    }
    break;

  case Action::DELETE_CHAR_FWD:
    if (input_selected) {
      search_text.clear();
      caret_position = 0;
      input_selected = false;
      callbacks.on_update();
    } else if (caret_position < static_cast<int>(search_text.size())) {
      int next_pos = caret_position + 1;
      while (next_pos < static_cast<int>(search_text.size()) &&
             is_continuation_byte(search_text[next_pos]))
        next_pos++;
      search_text.erase(caret_position, next_pos - caret_position);
      callbacks.on_update();
    }
    break;

  case Action::DELETE_WORD_BACK:
    if (input_selected) {
      search_text.clear();
      caret_position = 0;
      input_selected = false;
      callbacks.on_update();
    } else if (caret_position > 0) {
      int pos = caret_position;
      while (pos > 0 && search_text[pos - 1] == ' ')
        pos--;
      while (pos > 0 && search_text[pos - 1] != ' ')
        pos--;
      if (pos < caret_position) {
        search_text.erase(pos, caret_position - pos);
        caret_position = pos;
        callbacks.on_update();
      }
    }
    break;

  case Action::DELETE_WORD_FWD:
    if (input_selected) {
      search_text.clear();
      caret_position = 0;
      input_selected = false;
      callbacks.on_update();
    } else if (caret_position < static_cast<int>(search_text.size())) {
      int pos = caret_position;
      while (pos < static_cast<int>(search_text.size()) &&
             search_text[pos] != ' ')
        pos++;
      while (pos < static_cast<int>(search_text.size()) &&
             search_text[pos] == ' ')
        pos++;
      if (pos > caret_position) {
        search_text.erase(caret_position, pos - caret_position);
        callbacks.on_update();
      }
    }
    break;

  case Action::SUBMENU_ENTER:
    if (selected_index >= 0 && selected_index < result_count &&
        get_result_has_submenu(selected_index)) {
      if (callbacks.on_submenu_enter)
        callbacks.on_submenu_enter(selected_index);
    }
    break;

  case Action::SUBMENU_BACK:
    if (callbacks.on_submenu_back)
      callbacks.on_submenu_back();
    break;

  case Action::CONTEXT_SWITCH: {
    std::string target = keybindings.get_context_target(sym, mods);
    if (!target.empty() && callbacks.on_context_switch)
      callbacks.on_context_switch(target);
    break;
  }

  case Action::ABBR_EXPAND: {
    if (callbacks.on_expand_abbr && !search_text.empty() &&
        caret_position > 0) {
      int word_start = caret_position - 1;
      while (word_start >= 0 && search_text[word_start] != ' ')
        word_start--;
      word_start++;
      std::string trigger_word =
          search_text.substr(word_start, caret_position - word_start);

      std::string current_scope = context_scope;
      if (current_scope == "*" && search_text[0] == ':') {
        size_t first_space = search_text.find(' ');
        current_scope = (first_space != std::string::npos)
                            ? search_text.substr(0, first_space)
                            : search_text;
      }

      std::string expanded =
          callbacks.on_expand_abbr(trigger_word, current_scope);
      if (expanded != trigger_word) {
        search_text.replace(word_start, caret_position - word_start, expanded);
        caret_position = word_start + static_cast<int>(expanded.size());
      }
    }

    char buf[128];
    if (xkb_state &&
        xkb_state_key_get_utf8(xkb_state, keycode, buf, sizeof(buf)) > 0) {
      if (static_cast<unsigned char>(buf[0]) >= 32) {
        if (input_selected) {
          search_text.clear();
          caret_position = 0;
          input_selected = false;
        }
        std::string input_str(buf);
        search_text.insert(caret_position, input_str);
        caret_position += static_cast<int>(input_str.size());
      }
    }
    callbacks.on_update();
    break;
  }

  case Action::NONE: {
    char buf[128];
    if (xkb_state &&
        xkb_state_key_get_utf8(xkb_state, keycode, buf, sizeof(buf)) > 0) {
      if (static_cast<unsigned char>(buf[0]) < 32)
        return;

      if (input_selected) {
        search_text.clear();
        caret_position = 0;
        input_selected = false;
      }
      std::string input_str(buf);
      search_text.insert(caret_position, input_str);
      caret_position += static_cast<int>(input_str.size());
      callbacks.on_update();
    }
    break;
  }
  }
}

} // namespace Wlawnch::Core::Window::Input
