#pragma once

#include <lawnch/lawnch.h>
#include <string>
#include <vector>

namespace Wlawnch::Core::Window::Render {

struct GuiResult {
  std::string module_id;
  std::string item_id;
  std::string name;
  std::string comment;
  std::string icon;
  std::string icon_path;
  std::string category;
  std::string preview_image_path;
  int score = 0;
  bool track_history = true;
  bool has_submenu = false;
  bool is_pinned = false;

  std::string submenu_module_id;
  std::string submenu_kind;
  std::string submenu_token;

  LawnchActionKind action_kind = LAWNCH_ACTION_NONE;
  bool in_terminal = false;

  bool is_help_entry = false;
  std::string help_insert_text;
};

struct RenderState {
  std::string search_text;
  int caret_position = 0;
  bool input_selected = false;

  std::vector<GuiResult> results;
  int selected_index = 0;
  int scroll_offset = 0;

  std::vector<std::string> breadcrumb_trail;
};

} // namespace Wlawnch::Core::Window::Render
