#include "../helpers/gfx.hpp"
#include "components/preview.hpp"
#include "renderer.hpp"
#include <algorithm>
#include <cmath>

namespace Wlawnch::Core::Window::Render {

namespace {
bool is_horizontal(const std::string &dir) {
  return dir == "h" || dir == "horizontal";
}
} // namespace

double estimate_component_height(
    const std::string &name, const Wlawnch::Config::UiConfig &cfg,
    const RenderState &state, Wlawnch::ImageCache::ImageCache *image_cache) {
  if (name == "input") {
    if (!cfg.input_visible)
      return 0;
    BLFont font = Wlawnch::Gfx::get_font(
        cfg.input_font_family, cfg.input_font_size, cfg.input_font_weight);
    BLFontMetrics fm = font.metrics();
    return fm.ascent + fm.descent + cfg.input_padding.top +
           cfg.input_padding.bottom + cfg.input_margin.top +
           cfg.input_margin.bottom;
  }
  if (name == "input_prompt" && cfg.input_prompt_enable) {
    BLFont font = Wlawnch::Gfx::get_font(cfg.input_prompt_font_family,
                                           cfg.input_prompt_font_size,
                                           cfg.input_prompt_font_weight);
    BLFontMetrics fm = font.metrics();
    return fm.ascent + fm.descent + cfg.input_prompt_padding.top +
           cfg.input_prompt_padding.bottom + cfg.input_prompt_margin.top +
           cfg.input_prompt_margin.bottom;
  }
  if (name == "results_count" && cfg.results_count_enable) {
    BLFont font = Wlawnch::Gfx::get_font(cfg.results_count_font_family,
                                           cfg.results_count_font_size,
                                           cfg.results_count_font_weight);
    BLFontMetrics fm = font.metrics();
    return fm.ascent + fm.descent + cfg.results_count_padding.top +
           cfg.results_count_padding.bottom + cfg.results_count_margin.top +
           cfg.results_count_margin.bottom;
  }
  if (name == "clock" && cfg.clock_enable) {
    BLFont font = Wlawnch::Gfx::get_font(
        cfg.clock_font_family, cfg.clock_font_size, cfg.clock_font_weight);
    BLFontMetrics fm = font.metrics();
    return fm.ascent + fm.descent + cfg.clock_padding.top +
           cfg.clock_padding.bottom + cfg.clock_margin.top +
           cfg.clock_margin.bottom;
  }
  if (name == "breadcrumbs" && cfg.breadcrumbs_enable &&
      !state.breadcrumb_trail.empty()) {
    BLFont font = Wlawnch::Gfx::get_font(
        cfg.breadcrumbs_font_family, cfg.breadcrumbs_font_size,
        cfg.breadcrumbs_font_weight, cfg.breadcrumbs_font_path);
    BLFontMetrics fm = font.metrics();
    return fm.ascent + fm.descent + cfg.breadcrumbs_padding.top +
           cfg.breadcrumbs_padding.bottom + cfg.breadcrumbs_margin.top +
           cfg.breadcrumbs_margin.bottom;
  }
  if (name == "preview" && cfg.preview_enable && !state.results.empty()) {
    return Components::Preview::get_height(cfg, state, image_cache) +
           cfg.preview_margin.top + cfg.preview_margin.bottom;
  }
  return 0;
}

double estimate_component_width(const std::string &name,
                                const Wlawnch::Config::UiConfig &cfg,
                                const RenderState &state) {
  if (name == "input") {
    if (!cfg.input_visible)
      return 0;
    BLFont font = Wlawnch::Gfx::get_font(
        cfg.input_font_family, cfg.input_font_size, cfg.input_font_weight);
    BLTextMetrics tm;
    BLGlyphBuffer gb;
    std::string text = cfg.input_placeholder_text.empty()
                           ? "Wlawnch..."
                           : cfg.input_placeholder_text;
    gb.set_utf8_text(text.c_str(), text.size());
    font.shape(gb);
    font.get_text_metrics(gb, tm);
    double prompt_w = 0;
    if (cfg.input_prompt_enable) {
      BLFont pfont = Wlawnch::Gfx::get_font(cfg.input_prompt_font_family,
                                              cfg.input_prompt_font_size,
                                              cfg.input_prompt_font_weight);
      BLTextMetrics ptm;
      BLGlyphBuffer pgb;
      std::string ptext =
          cfg.input_prompt_text.empty() ? ">>" : cfg.input_prompt_text;
      pgb.set_utf8_text(ptext.c_str(), ptext.size());
      pfont.shape(pgb);
      pfont.get_text_metrics(pgb, ptm);
      prompt_w = ptm.advance.x + cfg.input_prompt_padding.left +
                 cfg.input_prompt_padding.right + cfg.input_prompt_margin.left +
                 cfg.input_prompt_margin.right;
    }
    return prompt_w + std::max(120.0, tm.advance.x + 30.0) +
           cfg.input_padding.left + cfg.input_padding.right +
           cfg.input_margin.left + cfg.input_margin.right;
  }
  if (name == "results_count" && cfg.results_count_enable) {
    BLFont font = Wlawnch::Gfx::get_font(cfg.results_count_font_family,
                                           cfg.results_count_font_size,
                                           cfg.results_count_font_weight);
    BLTextMetrics tm;
    BLGlyphBuffer gb;
    std::string text = "999 results";
    gb.set_utf8_text(text.c_str(), text.size());
    font.shape(gb);
    font.get_text_metrics(gb, tm);
    return tm.advance.x + cfg.results_count_padding.left +
           cfg.results_count_padding.right + cfg.results_count_margin.left +
           cfg.results_count_margin.right;
  }
  if (name == "clock" && cfg.clock_enable) {
    BLFont font = Wlawnch::Gfx::get_font(
        cfg.clock_font_family, cfg.clock_font_size, cfg.clock_font_weight);
    BLTextMetrics tm;
    BLGlyphBuffer gb;
    std::string text = "00:00 PM";
    gb.set_utf8_text(text.c_str(), text.size());
    font.shape(gb);
    font.get_text_metrics(gb, tm);
    return tm.advance.x + cfg.clock_padding.left + cfg.clock_padding.right +
           cfg.clock_margin.left + cfg.clock_margin.right;
  }
  if (name == "breadcrumbs" && cfg.breadcrumbs_enable &&
      !state.breadcrumb_trail.empty()) {
    BLFont font = Wlawnch::Gfx::get_font(
        cfg.breadcrumbs_font_family, cfg.breadcrumbs_font_size,
        cfg.breadcrumbs_font_weight, cfg.breadcrumbs_font_path);
    BLTextMetrics tm;
    BLGlyphBuffer gb;
    std::string text = "Home / Sub";
    gb.set_utf8_text(text.c_str(), text.size());
    font.shape(gb);
    font.get_text_metrics(gb, tm);
    return tm.advance.x + cfg.breadcrumbs_padding.left +
           cfg.breadcrumbs_padding.right + cfg.breadcrumbs_margin.left +
           cfg.breadcrumbs_margin.right;
  }
  if (name == "preview" && cfg.preview_enable && !state.results.empty()) {
    return cfg.preview_image_size + cfg.preview_padding.left +
           cfg.preview_padding.right + cfg.preview_margin.left +
           cfg.preview_margin.right + 100.0;
  }
  return 0;
}

int Renderer::get_visible_count(int height,
                                const Wlawnch::Config::UiConfig &cfg) {
  if (!cached_metrics.valid)
    update_metrics(cfg);
  if (cached_metrics.item_height <= 0)
    return 1;

  double input_h_approx = (cfg.input_font_size * 1.5) +
                          (cfg.input_padding.top + cfg.input_padding.bottom);

  double count_h = 0;
  if (cfg.results_count_enable) {
    count_h = cfg.results_count_font_size * 1.5 +
              cfg.results_count_padding.top + cfg.results_count_padding.bottom;
  }

  double preview_h = 0;
  if (cfg.preview_enable && cfg.layout_preview_side == "bottom") {
    preview_h = cfg.preview_image_size + cfg.preview_padding.top +
                cfg.preview_padding.bottom;
  }

  double clock_h = 0;
  if (cfg.clock_enable) {
    clock_h = cfg.clock_font_size * 1.5 + cfg.clock_padding.top +
              cfg.clock_padding.bottom;
  }

  double start_y = cfg.window_border_width + input_h_approx + count_h;
  double results_start_y = start_y + cfg.results_margin.top;
  double available_h = height - results_start_y - cfg.results_margin.bottom -
                       preview_h - clock_h - cfg.results_padding.top -
                       cfg.results_padding.bottom - cfg.window_padding.top -
                       cfg.window_padding.bottom;

  int cols = is_horizontal(cfg.results_direction)
                 ? std::max(1, cfg.results_column)
                 : 1;
  int visible_rows = std::max(
      1,
      static_cast<int>(std::floor(available_h / cached_metrics.item_height)));
  return visible_rows * cols;
}

void Renderer::update_metrics(const Wlawnch::Config::UiConfig &cfg) {
  BLFont font = Wlawnch::Gfx::get_font(cfg.result_item_default_font_family,
                                         cfg.result_item_default_font_size,
                                         cfg.result_item_default_font_weight);
  BLFontMetrics metrics = font.metrics();
  double name_h = metrics.ascent + metrics.descent;

  double comment_h = 0;
  if (cfg.result_item_comment_enable) {
    BLFont cfont =
        Wlawnch::Gfx::get_font(cfg.result_item_default_font_family,
                                 cfg.result_item_default_comment_font_size,
                                 cfg.result_item_default_comment_font_weight);
    BLFontMetrics cmetrics = cfont.metrics();
    comment_h = cmetrics.ascent + cmetrics.descent;
  }

  double text_gap = 4.0;
  bool item_h_mode = is_horizontal(cfg.result_item_direction);

  double item_inner_h = 0;
  if (item_h_mode) {
    double icon_h = cfg.result_item_icon_enable
                        ? (cfg.result_item_icon_size + cfg.result_item_icon_gap)
                        : 0;
    item_inner_h = icon_h + name_h;
    if (cfg.result_item_comment_enable)
      item_inner_h += text_gap + comment_h;
  } else {
    double text_h = name_h;
    if (cfg.result_item_comment_enable)
      text_h += text_gap + comment_h;
    double icon_h = cfg.result_item_icon_enable ? cfg.result_item_icon_size : 0;
    item_inner_h = std::max(icon_h, text_h);
  }

  cached_metrics.item_height = (cfg.result_item_default_padding.top +
                                cfg.result_item_default_padding.bottom) +
                               item_inner_h + cfg.results_gap;
  cached_metrics.valid = true;
}

} // namespace Wlawnch::Core::Window::Render
