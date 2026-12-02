#pragma once

#include "parse.hpp"
#include <map>
#include <string>
#include <vector>

namespace Wlawnch::Config {

struct UiConfig {
  // appearance
  std::string appearance_theme;
  std::string appearance_preset;
  std::vector<std::string> layout_order;
  std::string layout_direction;
  std::string layout_preview_side;
  int layout_preview_ratio = 30;

  // window
  int window_width = 300;
  int window_height = 300;
  std::vector<std::string> window_anchor;
  Padding window_margin;
  Padding window_padding;
  int window_border_radius = 0;
  int window_border_width = 0;
  Color window_background;
  Color window_border_color;
  bool window_exclusive = false;
  bool window_ignore_exclusive = false;
  std::string window_keyboard;
  std::string window_font_family;
  std::string window_font_path;
  int window_font_size = 14;
  std::string window_font_weight;

  // input
  bool input_visible = true;
  std::string input_font_family;
  std::string input_font_path;
  int input_font_size = 14;
  std::string input_font_weight;
  Color input_color;
  Color input_placeholder_color;
  std::string input_placeholder_text;
  Color input_background;
  Color input_caret_color;
  double input_caret_width = 2.0;
  Color input_selection_background;
  Color input_selection_color;
  Padding input_padding;
  Padding input_margin;
  int input_border_radius = 0;
  int input_border_width = 0;
  Color input_border_color;
  std::string input_align;

  // input prompt
  bool input_prompt_enable = false;
  std::string input_prompt_text;
  std::string input_prompt_side;
  std::string input_prompt_font_family;
  std::string input_prompt_font_path;
  int input_prompt_font_size = 14;
  std::string input_prompt_font_weight;
  Color input_prompt_color;
  Color input_prompt_background;
  int input_prompt_border_radius = 0;
  int input_prompt_border_width = 0;
  Color input_prompt_border_color;
  Padding input_prompt_padding;
  Padding input_prompt_margin;

  // results
  std::string results_direction;
  int results_column = 4;
  Padding results_margin;
  Padding results_padding;
  int results_gap = 0;
  Color results_background;
  Color results_border_color;
  int results_border_width = 0;
  int results_border_radius = 0;
  bool results_scrollbar_enable = false;
  Color results_scrollbar_thumb_color;
  int results_scrollbar_thumb_radius = 0;
  int results_scrollbar_track_width = 2;
  Color results_scrollbar_track_color;
  Padding results_scrollbar_track_padding;
  Padding results_scrollbar_track_margin;
  int results_scrollbar_track_radius = 0;
  std::string results_scroll;
  bool results_reverse = false;
  bool results_show_help = false;

  // result item
  std::string result_item_direction;
  bool result_item_icon_enable = false;
  int result_item_icon_size = 24;
  int result_item_icon_gap = 12;
  bool result_item_comment_enable = false;
  bool result_item_highlight_enable = false;

  // result item default
  std::string result_item_default_font_family;
  std::string result_item_default_font_path;
  int result_item_default_font_size = 14;
  std::string result_item_default_font_weight;
  std::string result_item_default_align;
  Color result_item_default_color;
  Color result_item_default_background;
  int result_item_default_border_radius = 0;
  int result_item_default_border_width = 0;
  Color result_item_default_border_color;
  Padding result_item_default_padding;
  Padding result_item_default_margin;
  std::string result_item_default_comment_font_family;
  std::string result_item_default_comment_font_path;
  int result_item_default_comment_font_size = 10;
  std::string result_item_default_comment_font_weight;
  Color result_item_default_comment_color;
  std::string result_item_default_highlight_font_family;
  std::string result_item_default_highlight_font_path;
  int result_item_default_highlight_font_size = 14;
  std::string result_item_default_highlight_font_weight;
  Color result_item_default_highlight_color;

  // result item selected
  std::string result_item_selected_font_family;
  std::string result_item_selected_font_path;
  int result_item_selected_font_size = 14;
  std::string result_item_selected_font_weight;
  std::string result_item_selected_align;
  Color result_item_selected_color;
  Color result_item_selected_background;
  int result_item_selected_border_radius = 0;
  int result_item_selected_border_width = 0;
  Color result_item_selected_border_color;
  Padding result_item_selected_padding;
  Padding result_item_selected_margin;
  std::string result_item_selected_comment_font_family;
  std::string result_item_selected_comment_font_path;
  int result_item_selected_comment_font_size = 10;
  std::string result_item_selected_comment_font_weight;
  Color result_item_selected_comment_color;
  std::string result_item_selected_highlight_font_family;
  std::string result_item_selected_highlight_font_path;
  int result_item_selected_highlight_font_size = 14;
  std::string result_item_selected_highlight_font_weight;
  Color result_item_selected_highlight_color;

  // preview
  bool preview_enable = false;
  std::string preview_direction;
  Padding preview_padding;
  Padding preview_margin;
  Color preview_background;
  int preview_gap_v = 5;
  int preview_gap_h = 5;
  bool preview_image_enable = true;
  int preview_image_size = 64;
  bool preview_icon_enable = true;
  int preview_icon_size = 16;
  bool preview_icon_fallback = false;
  bool preview_name_enable = true;
  std::string preview_name_font_family;
  std::string preview_name_font_path;
  int preview_name_font_size = 14;
  std::string preview_name_font_weight;
  Color preview_name_color;
  bool preview_comment_enable = true;
  std::string preview_comment_font_family;
  std::string preview_comment_font_path;
  int preview_comment_font_size = 12;
  std::string preview_comment_font_weight;
  Color preview_comment_color;

  // results count
  bool results_count_enable = false;
  std::string results_count_format;
  std::string results_count_font_family;
  std::string results_count_font_path;
  int results_count_font_size = 11;
  std::string results_count_font_weight;
  Color results_count_color;
  std::string results_count_align;
  Padding results_count_padding;
  Padding results_count_margin;

  // clock
  bool clock_enable = false;
  std::string clock_format;
  std::string clock_font_family;
  std::string clock_font_path;
  int clock_font_size = 14;
  std::string clock_font_weight;
  Color clock_color;
  Padding clock_padding;
  Padding clock_margin;
  std::string clock_align;

  // breadcrumbs
  bool breadcrumbs_enable = false;
  std::string breadcrumbs_separator;
  std::string breadcrumbs_font_family;
  std::string breadcrumbs_font_path;
  int breadcrumbs_font_size = 11;
  std::string breadcrumbs_font_weight;
  Color breadcrumbs_color;
  std::string breadcrumbs_align;
  Padding breadcrumbs_padding;
  Padding breadcrumbs_margin;

  // keybindings
  std::string keybindings_inherit;
  std::map<std::string, std::string> keybindings;

  // theme
  std::map<std::string, Color> theme_colors;
};

void set_ui_defaults(UiConfig &config);

} // namespace Wlawnch::Config
