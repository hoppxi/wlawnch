#include "toml_helpers.hpp"

namespace Wlawnch::Config::Detail {

using namespace TomlHelpers;

namespace {

void apply_appearance(const toml::table &root, UiConfig &config) {
  auto *t = getTable(root, "appearance");
  if (!t)
    return;

  config.appearance_theme = getStr(*t, "theme", config.appearance_theme);
  config.appearance_preset = getStr(*t, "preset", config.appearance_preset);

  if (auto *l = getTable(*t, "layout")) {
    config.layout_order = getStrArray(*l, "order", config.layout_order);
    config.layout_direction =
        getStr(*l, "direction", config.layout_direction);
    config.layout_preview_side =
        getStr(*l, "preview-side", config.layout_preview_side);
    config.layout_preview_ratio =
        getInt(*l, "preview-ratio", config.layout_preview_ratio);
  }
}

void apply_keybindings(const toml::table &root, UiConfig &config) {
  auto *t = getTable(root, "keybindings");
  if (!t)
    return;

  config.keybindings_inherit =
      getStr(*t, "inherit", config.keybindings_inherit);
  for (auto &[key, val] : *t) {
    std::string k(key.str());
    if (k == "inherit")
      continue;
    if (auto s = val.as_string())
      config.keybindings[k] = s->get();
  }
}

void apply_window(const toml::table &root, UiConfig &config) {
  auto *t = getTable(root, "window");
  if (!t)
    return;

  auto &tc = config.theme_colors;

  config.window_width = getInt(*t, "width", config.window_width);
  config.window_height = getInt(*t, "height", config.window_height);

  if (auto anchor_node = (*t)["anchor"]; anchor_node) {
    if (auto arr = anchor_node.as_array()) {
      std::vector<std::string> anchors;
      for (auto &el : *arr) {
        if (auto s = el.as_string())
          anchors.push_back(s->get());
      }
      if (!anchors.empty())
        config.window_anchor = anchors;
    }
  }

  config.window_margin = getPadding(*t, "margin", config.window_margin);
  config.window_background =
      getColor(*t, "background", tc, config.window_background);

  if (auto bnode = (*t)["border"]; bnode) {
    if (auto bt = bnode.as_table()) {
      config.window_border_radius =
          getInt(*bt, "radius", config.window_border_radius);
      config.window_border_width =
          getInt(*bt, "width", config.window_border_width);
      config.window_border_color =
          getColor(*bt, "color", tc, config.window_border_color);
    }
  }

  config.window_exclusive = getBool(*t, "exclusive", config.window_exclusive);
  config.window_ignore_exclusive =
      getBool(*t, "ignore-exclusive", config.window_ignore_exclusive);
  config.window_keyboard = getStr(*t, "keyboard", config.window_keyboard);

  if (auto fnode = (*t)["font"]; fnode) {
    if (auto ft = fnode.as_table()) {
      config.window_font_family =
          getStr(*ft, "family", config.window_font_family);
      config.window_font_path = getStr(*ft, "path", config.window_font_path);
      config.window_font_size = getInt(*ft, "size", config.window_font_size);
      config.window_font_weight =
          getStr(*ft, "weight", config.window_font_weight);
    }
  }
}

void apply_input(const toml::table &root, UiConfig &config) {
  auto *t = getTable(root, "widget.input");
  if (!t)
    return;

  auto &tc = config.theme_colors;

  if (auto fnode = (*t)["font"]; fnode) {
    if (auto ft = fnode.as_table()) {
      config.input_font_family =
          getStr(*ft, "family", config.window_font_family);
      std::string fallback_path =
          ft->contains("family") ? "" : config.window_font_path;
      config.input_font_path = getStr(*ft, "path", fallback_path);
      config.input_font_size = getInt(*ft, "size", config.window_font_size);
      config.input_font_weight =
          getStr(*ft, "weight", config.window_font_weight);
    }
  } else {
    config.input_font_family = config.window_font_family;
    config.input_font_path = config.window_font_path;
    config.input_font_size = config.window_font_size;
    config.input_font_weight = config.window_font_weight;
  }

  config.input_color = getFontColor(*t, tc, config.input_color);
  config.input_background =
      getColor(*t, "background", tc, config.input_background);

  if (auto pnode = (*t)["placeholder"]; pnode) {
    if (auto pt = pnode.as_table()) {
      config.input_placeholder_text =
          getStr(*pt, "text", config.input_placeholder_text);
      config.input_placeholder_color =
          getFontColor(*pt, tc, config.input_placeholder_color);
    }
  }

  if (auto bnode = (*t)["border"]; bnode) {
    if (auto bt = bnode.as_table()) {
      config.input_border_radius =
          getInt(*bt, "radius", config.input_border_radius);
      config.input_border_width =
          getInt(*bt, "width", config.input_border_width);
      config.input_border_color =
          getColor(*bt, "color", tc, config.input_border_color);
    }
  }

  if (auto cnode = (*t)["caret"]; cnode) {
    if (auto ct = cnode.as_table()) {
      config.input_caret_width =
          getDouble(*ct, "width", config.input_caret_width);
      config.input_caret_color =
          getColor(*ct, "color", tc, config.input_caret_color);
    }
  }

  if (auto snode = (*t)["selection"]; snode) {
    if (auto st = snode.as_table()) {
      config.input_selection_background =
          getColor(*st, "background", tc, config.input_selection_background);
      config.input_selection_color =
          getFontColor(*st, tc, config.input_selection_color);
    }
  }

  config.input_padding = getPadding(*t, "padding", config.input_padding);
  config.input_margin = getPadding(*t, "margin", config.input_margin);
  config.input_align = getStr(*t, "align", config.input_align);
  config.input_visible = getBool(*t, "visible", config.input_visible);
}

void apply_input_prompt(const toml::table &root, UiConfig &config) {
  auto *t = getTable(root, "widget.input.prompt");
  if (!t)
    return;

  auto &tc = config.theme_colors;

  config.input_prompt_enable =
      getBool(*t, "enable", config.input_prompt_enable);
  config.input_prompt_text = getStr(*t, "text", config.input_prompt_text);
  config.input_prompt_side = getStr(*t, "side", config.input_prompt_side);

  if (auto fnode = (*t)["font"]; fnode) {
    if (auto ft = fnode.as_table()) {
      config.input_prompt_font_family =
          getStr(*ft, "family", config.window_font_family);
      std::string fallback_path =
          ft->contains("family") ? "" : config.window_font_path;
      config.input_prompt_font_path = getStr(*ft, "path", fallback_path);
      config.input_prompt_font_size =
          getInt(*ft, "size", config.window_font_size);
      config.input_prompt_font_weight =
          getStr(*ft, "weight", config.window_font_weight);
    }
  } else {
    config.input_prompt_font_family = config.window_font_family;
    config.input_prompt_font_path = config.window_font_path;
    config.input_prompt_font_size = config.window_font_size;
    config.input_prompt_font_weight = config.window_font_weight;
  }

  config.input_prompt_color = getFontColor(*t, tc, config.input_prompt_color);
  config.input_prompt_background =
      getColor(*t, "background", tc, config.input_prompt_background);

  if (auto bnode = (*t)["border"]; bnode) {
    if (auto bt = bnode.as_table()) {
      config.input_prompt_border_radius =
          getInt(*bt, "radius", config.input_prompt_border_radius);
      config.input_prompt_border_width =
          getInt(*bt, "width", config.input_prompt_border_width);
      config.input_prompt_border_color =
          getColor(*bt, "color", tc, config.input_prompt_border_color);
    }
  }

  config.input_prompt_padding =
      getPadding(*t, "padding", config.input_prompt_padding);
  config.input_prompt_margin =
      getPadding(*t, "margin", config.input_prompt_margin);
}

} // namespace

void apply_window_and_input(const toml::table &root, UiConfig &config) {
  apply_appearance(root, config);
  apply_keybindings(root, config);
  apply_window(root, config);
  apply_input(root, config);
  apply_input_prompt(root, config);
}

} // namespace Wlawnch::Config::Detail
