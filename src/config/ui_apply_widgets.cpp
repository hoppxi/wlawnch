#include "toml_helpers.hpp"

namespace Wlawnch::Config::Detail {

using namespace TomlHelpers;

namespace {

void apply_font_block(const toml::table &tbl, const UiConfig &cfg,
                      std::string &family, std::string &path, int &size,
                      std::string &weight) {
  if (auto fnode = tbl["font"]; fnode) {
    if (auto ft = fnode.as_table()) {
      family = getStr(*ft, "family", cfg.window_font_family);
      std::string fb = ft->contains("family") ? "" : cfg.window_font_path;
      path = getStr(*ft, "path", fb);
      size = getInt(*ft, "size", cfg.window_font_size);
      weight = getStr(*ft, "weight", cfg.window_font_weight);
      return;
    }
  }
  family = cfg.window_font_family;
  path = cfg.window_font_path;
  size = cfg.window_font_size;
  weight = cfg.window_font_weight;
}

void apply_results(const toml::table &root, UiConfig &config) {
  auto *t = getTable(root, "widget.results");
  if (!t)
    return;

  auto &tc = config.theme_colors;
  config.results_direction = getStr(*t, "direction", config.results_direction);
  config.results_column = getInt(*t, "column", config.results_column);
  config.results_margin = getPadding(*t, "margin", config.results_margin);
  config.results_padding = getPadding(*t, "padding", config.results_padding);
  config.results_gap = getInt(*t, "gap", config.results_gap);
  config.results_background =
      getColor(*t, "background", tc, config.results_background);

  if (auto bnode = (*t)["border"]; bnode) {
    if (auto bt = bnode.as_table()) {
      config.results_border_radius =
          getInt(*bt, "radius", config.results_border_radius);
      config.results_border_width =
          getInt(*bt, "width", config.results_border_width);
      config.results_border_color =
          getColor(*bt, "color", tc, config.results_border_color);
    }
  }

  config.results_scroll = getStr(*t, "scroll", config.results_scroll);
  config.results_reverse = getBool(*t, "reverse", config.results_reverse);
  config.results_show_help = getBool(*t, "show-help", config.results_show_help);

  if (auto *sb = getTable(root, "widget.results.scrollbar")) {
    config.results_scrollbar_enable =
        getBool(*sb, "enable", config.results_scrollbar_enable);

    if (auto thumb_node = (*sb)["thumb"]; thumb_node) {
      if (auto thumb_tbl = thumb_node.as_table()) {
        config.results_scrollbar_thumb_color = getColor(
            *thumb_tbl, "color", tc, config.results_scrollbar_thumb_color);
        config.results_scrollbar_thumb_radius =
            getInt(*thumb_tbl, "radius", config.results_scrollbar_thumb_radius);
      }
    }

    if (auto track_node = (*sb)["track"]; track_node) {
      if (auto track_tbl = track_node.as_table()) {
        config.results_scrollbar_track_width =
            getInt(*track_tbl, "width", config.results_scrollbar_track_width);
        config.results_scrollbar_track_color = getColor(
            *track_tbl, "color", tc, config.results_scrollbar_track_color);
        config.results_scrollbar_track_padding = getPadding(
            *track_tbl, "padding", config.results_scrollbar_track_padding);
        config.results_scrollbar_track_margin = getPadding(
            *track_tbl, "margin", config.results_scrollbar_track_margin);
        config.results_scrollbar_track_radius =
            getInt(*track_tbl, "radius", config.results_scrollbar_track_radius);
      }
    }
  }
}

void apply_result_item(const toml::table &root, UiConfig &config) {
  auto &tc = config.theme_colors;

  if (auto *t = getTable(root, "widget.results.item")) {
    config.result_item_comment_enable =
        getBool(*t, "comment", config.result_item_comment_enable);
    config.result_item_highlight_enable =
        getBool(*t, "highlight", config.result_item_highlight_enable);
    config.result_item_direction =
        getStr(*t, "direction", config.result_item_direction);

    if (auto inode = (*t)["icon"]; inode) {
      if (auto it = inode.as_table()) {
        config.result_item_icon_size =
            getInt(*it, "size", config.result_item_icon_size);
        config.result_item_icon_gap =
            getInt(*it, "gap", config.result_item_icon_gap);
        config.result_item_icon_enable =
            getBool(*it, "enable", config.result_item_icon_enable);
      }
    }
  }

  if (auto *t = getTable(root, "widget.results.item.default")) {
    apply_font_block(*t, config, config.result_item_default_font_family,
                     config.result_item_default_font_path,
                     config.result_item_default_font_size,
                     config.result_item_default_font_weight);

    config.result_item_default_color =
        getFontColor(*t, tc, config.result_item_default_color);
    config.result_item_default_background =
        getColor(*t, "background", tc, config.result_item_default_background);

    if (auto bnode = (*t)["border"]; bnode) {
      if (auto bt = bnode.as_table()) {
        config.result_item_default_border_radius =
            getInt(*bt, "radius", config.result_item_default_border_radius);
        config.result_item_default_border_width =
            getInt(*bt, "width", config.result_item_default_border_width);
        config.result_item_default_border_color =
            getColor(*bt, "color", tc, config.result_item_default_border_color);
      }
    }
    config.result_item_default_padding =
        getPadding(*t, "padding", config.result_item_default_padding);
    config.result_item_default_margin =
        getPadding(*t, "margin", config.result_item_default_margin);
    config.result_item_default_align =
        getStr(*t, "align", config.result_item_default_align);

    if (auto cnode = (*t)["comment"]; cnode) {
      if (auto ct = cnode.as_table()) {
        apply_font_block(*ct, config,
                         config.result_item_default_comment_font_family,
                         config.result_item_default_comment_font_path,
                         config.result_item_default_comment_font_size,
                         config.result_item_default_comment_font_weight);
        config.result_item_default_comment_color =
            getFontColor(*ct, tc, config.result_item_default_comment_color);
      }
    }

    if (auto hnode = (*t)["highlight"]; hnode) {
      if (auto ht = hnode.as_table()) {
        apply_font_block(*ht, config,
                         config.result_item_default_highlight_font_family,
                         config.result_item_default_highlight_font_path,
                         config.result_item_default_highlight_font_size,
                         config.result_item_default_highlight_font_weight);
        config.result_item_default_highlight_color =
            getFontColor(*ht, tc, config.result_item_default_highlight_color);
      }
    }

    config.result_item_selected_font_family = config.result_item_default_font_family;
    config.result_item_selected_font_path = config.result_item_default_font_path;
    config.result_item_selected_font_size = config.result_item_default_font_size;
    config.result_item_selected_font_weight = config.result_item_default_font_weight;
    config.result_item_selected_align = config.result_item_default_align;
    config.result_item_selected_color = config.result_item_default_color;
    config.result_item_selected_background = config.result_item_default_background;
    config.result_item_selected_border_radius = config.result_item_default_border_radius;
    config.result_item_selected_border_width = config.result_item_default_border_width;
    config.result_item_selected_border_color = config.result_item_default_border_color;
    config.result_item_selected_padding = config.result_item_default_padding;
    config.result_item_selected_margin = config.result_item_default_margin;
    config.result_item_selected_comment_font_family = config.result_item_default_comment_font_family;
    config.result_item_selected_comment_font_path = config.result_item_default_comment_font_path;
    config.result_item_selected_comment_font_size = config.result_item_default_comment_font_size;
    config.result_item_selected_comment_font_weight = config.result_item_default_comment_font_weight;
    config.result_item_selected_comment_color = config.result_item_default_comment_color;
    config.result_item_selected_highlight_font_family = config.result_item_default_highlight_font_family;
    config.result_item_selected_highlight_font_path = config.result_item_default_highlight_font_path;
    config.result_item_selected_highlight_font_size = config.result_item_default_highlight_font_size;
    config.result_item_selected_highlight_font_weight = config.result_item_default_highlight_font_weight;
    config.result_item_selected_highlight_color = config.result_item_default_highlight_color;
  }

  if (auto *t = getTable(root, "widget.results.item.selected")) {
    if (auto fnode = (*t)["font"]; fnode) {
      if (auto ft = fnode.as_table()) {
        config.result_item_selected_font_family =
            getStr(*ft, "family", config.result_item_selected_font_family);
        std::string fb = ft->contains("family")
                             ? ""
                             : config.result_item_selected_font_path;
        config.result_item_selected_font_path = getStr(*ft, "path", fb);
        config.result_item_selected_font_size =
            getInt(*ft, "size", config.result_item_selected_font_size);
        config.result_item_selected_font_weight =
            getStr(*ft, "weight", config.result_item_selected_font_weight);
      }
    }

    config.result_item_selected_color =
        getFontColor(*t, tc, config.result_item_selected_color);
    config.result_item_selected_background =
        getColor(*t, "background", tc, config.result_item_selected_background);

    if (auto cnode = (*t)["comment"]; cnode) {
      if (auto ct = cnode.as_table()) {
        apply_font_block(*ct, config,
                         config.result_item_selected_comment_font_family,
                         config.result_item_selected_comment_font_path,
                         config.result_item_selected_comment_font_size,
                         config.result_item_selected_comment_font_weight);
        config.result_item_selected_comment_color =
            getFontColor(*ct, tc, config.result_item_selected_comment_color);
      }
    }

    if (auto hnode = (*t)["highlight"]; hnode) {
      if (auto ht = hnode.as_table()) {
        apply_font_block(*ht, config,
                         config.result_item_selected_highlight_font_family,
                         config.result_item_selected_highlight_font_path,
                         config.result_item_selected_highlight_font_size,
                         config.result_item_selected_highlight_font_weight);
        config.result_item_selected_highlight_color =
            getFontColor(*ht, tc, config.result_item_selected_highlight_color);
      }
    }

    if (auto bnode = (*t)["border"]; bnode) {
      if (auto bt = bnode.as_table()) {
        config.result_item_selected_border_radius =
            getInt(*bt, "radius", config.result_item_selected_border_radius);
        config.result_item_selected_border_width =
            getInt(*bt, "width", config.result_item_selected_border_width);
        config.result_item_selected_border_color = getColor(
            *bt, "color", tc, config.result_item_selected_border_color);
      }
    }

    config.result_item_selected_padding =
        getPadding(*t, "padding", config.result_item_selected_padding);
    config.result_item_selected_margin =
        getPadding(*t, "margin", config.result_item_selected_margin);
    config.result_item_selected_align =
        getStr(*t, "align", config.result_item_selected_align);
  }
}

void apply_results_count(const toml::table &root, UiConfig &config) {
  auto *t = getTable(root, "widget.results.count");
  if (!t)
    return;

  auto &tc = config.theme_colors;
  config.results_count_enable =
      getBool(*t, "enable", config.results_count_enable);
  config.results_count_format =
      getStr(*t, "format", config.results_count_format);
  apply_font_block(*t, config, config.results_count_font_family,
                   config.results_count_font_path, config.results_count_font_size,
                   config.results_count_font_weight);
  config.results_count_color = getFontColor(*t, tc, config.results_count_color);
  config.results_count_align = getStr(*t, "align", config.results_count_align);
  config.results_count_padding =
      getPadding(*t, "padding", config.results_count_padding);
  config.results_count_margin =
      getPadding(*t, "margin", config.results_count_margin);
}

void apply_preview(const toml::table &root, UiConfig &config) {
  auto &tc = config.theme_colors;

  if (auto *t = getTable(root, "widget.preview")) {
    config.preview_enable = getBool(*t, "enable", config.preview_enable);
    config.preview_direction =
        getStr(*t, "direction", config.preview_direction);
    config.preview_image_size =
        getInt(*t, "preview-image-size", config.preview_image_size);
    config.preview_background =
        getColor(*t, "background", tc, config.preview_background);
    config.preview_padding = getPadding(*t, "padding", config.preview_padding);
    config.preview_margin = getPadding(*t, "margin", config.preview_margin);

    if (auto gnode = (*t)["gap"]; gnode) {
      if (auto gt = gnode.as_table()) {
        config.preview_gap_v = getInt(*gt, "v", config.preview_gap_v);
        config.preview_gap_h = getInt(*gt, "h", config.preview_gap_h);
      } else if (auto gi = gnode.as_integer()) {
        int g = static_cast<int>(gi->get());
        config.preview_gap_v = g;
        config.preview_gap_h = g;
      }
    }
  }

  if (auto *t = getTable(root, "widget.preview.image")) {
    config.preview_image_enable =
        getBool(*t, "enable", config.preview_image_enable);
    config.preview_image_size =
        getInt(*t, "size", config.preview_image_size);
  }

  if (auto *t = getTable(root, "widget.preview.icon")) {
    config.preview_icon_enable =
        getBool(*t, "enable", config.preview_icon_enable);
    config.preview_icon_size = getInt(*t, "size", config.preview_icon_size);
    config.preview_icon_fallback =
        getBool(*t, "fallback", config.preview_icon_fallback);
  }

  if (auto *t = getTable(root, "widget.preview.name")) {
    config.preview_name_enable =
        getBool(*t, "enable", config.preview_name_enable);
    apply_font_block(*t, config, config.preview_name_font_family,
                     config.preview_name_font_path,
                     config.preview_name_font_size,
                     config.preview_name_font_weight);
    config.preview_name_color = getFontColor(*t, tc, config.preview_name_color);
  }

  if (auto *t = getTable(root, "widget.preview.name.icon")) {
    config.preview_icon_enable =
        getBool(*t, "enable", config.preview_icon_enable);
    config.preview_icon_size = getInt(*t, "size", config.preview_icon_size);
    config.preview_icon_fallback =
        getBool(*t, "fallback", config.preview_icon_fallback);
  }

  if (auto *t = getTable(root, "widget.preview.comment")) {
    config.preview_comment_enable =
        getBool(*t, "enable", config.preview_comment_enable);
    apply_font_block(*t, config, config.preview_comment_font_family,
                     config.preview_comment_font_path,
                     config.preview_comment_font_size,
                     config.preview_comment_font_weight);
    config.preview_comment_color =
        getFontColor(*t, tc, config.preview_comment_color);
  }
}

void apply_clock(const toml::table &root, UiConfig &config) {
  auto *t = getTable(root, "widget.clock");
  if (!t)
    return;

  auto &tc = config.theme_colors;
  config.clock_enable = getBool(*t, "enable", config.clock_enable);
  config.clock_format = getStr(*t, "format", config.clock_format);
  apply_font_block(*t, config, config.clock_font_family, config.clock_font_path,
                   config.clock_font_size, config.clock_font_weight);
  config.clock_color = getFontColor(*t, tc, config.clock_color);
  config.clock_align = getStr(*t, "align", config.clock_align);
  config.clock_padding = getPadding(*t, "padding", config.clock_padding);
  config.clock_margin = getPadding(*t, "margin", config.clock_margin);
}

void apply_breadcrumbs(const toml::table &root, UiConfig &config) {
  auto *t = getTable(root, "widget.breadcrumbs");
  if (!t)
    return;

  auto &tc = config.theme_colors;
  config.breadcrumbs_enable = getBool(*t, "enable", config.breadcrumbs_enable);
  config.breadcrumbs_separator =
      getStr(*t, "separator", config.breadcrumbs_separator);
  apply_font_block(*t, config, config.breadcrumbs_font_family,
                   config.breadcrumbs_font_path, config.breadcrumbs_font_size,
                   config.breadcrumbs_font_weight);
  config.breadcrumbs_color = getFontColor(*t, tc, config.breadcrumbs_color);
  config.breadcrumbs_align = getStr(*t, "align", config.breadcrumbs_align);
  config.breadcrumbs_padding =
      getPadding(*t, "padding", config.breadcrumbs_padding);
  config.breadcrumbs_margin =
      getPadding(*t, "margin", config.breadcrumbs_margin);
}

} // namespace

void apply_widgets(const toml::table &root, UiConfig &config) {
  apply_results(root, config);
  apply_result_item(root, config);
  apply_results_count(root, config);
  apply_preview(root, config);
  apply_clock(root, config);
  apply_breadcrumbs(root, config);
}

} // namespace Wlawnch::Config::Detail
