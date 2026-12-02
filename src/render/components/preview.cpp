#include "preview.hpp"
#include "../../helpers/gfx.hpp"
#include "../../helpers/image_cache.hpp"
#include "../../icons/icon_renderer.hpp"
#include "../render_state.hpp"
#include <algorithm>
#include <deque>
#include <unordered_map>

namespace Wlawnch::Core::Window::Render::Components {

namespace {

std::unordered_map<std::string, BLImage> preview_lru;
std::deque<std::string> preview_lru_order;
constexpr size_t LRU_MAX = 5;

BLImage *get_cached_preview(const std::string &path) {
  auto it = preview_lru.find(path);
  if (it != preview_lru.end()) {
    auto pos =
        std::find(preview_lru_order.begin(), preview_lru_order.end(), path);
    if (pos != preview_lru_order.end()) {
      preview_lru_order.erase(pos);
      preview_lru_order.push_front(path);
    }
    return &it->second;
  }
  return nullptr;
}

void cache_preview(const std::string &path, BLImage img) {
  if (preview_lru.size() >= LRU_MAX && !preview_lru_order.empty()) {
    preview_lru.erase(preview_lru_order.back());
    preview_lru_order.pop_back();
  }
  preview_lru_order.push_front(path);
  preview_lru[path] = std::move(img);
}

bool is_horizontal(const std::string &dir) {
  return dir == "h" || dir == "horizontal";
}

struct PreviewAssets {
  BLImage preview_image;
  bool has_preview_image = false;
  bool use_fallback_icon = false;
  bool has_icon = false;
  std::string icon_name;
  std::string icon_path;
};

PreviewAssets resolve_assets(const Wlawnch::Config::UiConfig &cfg,
                             const GuiResult &selected,
                             Wlawnch::ImageCache::ImageCache *image_cache) {
  PreviewAssets assets;
  assets.icon_name = selected.icon;
  assets.icon_path = selected.icon_path;
  assets.has_icon = cfg.preview_icon_enable && !selected.icon.empty();

  if (cfg.preview_image_enable && !selected.preview_image_path.empty() &&
      image_cache) {
    std::filesystem::path image_path =
        image_cache->get_image(selected.preview_image_path,
                               cfg.preview_image_size, cfg.preview_image_size);

    if (!image_path.empty()) {
      if (BLImage *cached = get_cached_preview(image_path.string())) {
        assets.preview_image = *cached;
        assets.has_preview_image = true;
      } else if (assets.preview_image.read_from_file(
                     image_path.string().c_str()) == BL_SUCCESS) {
        cache_preview(image_path.string(), assets.preview_image);
        assets.has_preview_image = true;
      }
    }
  }

  if (cfg.preview_image_enable && !assets.has_preview_image &&
      cfg.preview_icon_fallback && !selected.icon.empty()) {
    assets.use_fallback_icon = true;
  }

  return assets;
}

void draw_icon(BLContext &ctx, const std::string &icon_name,
               const std::string &icon_path, double x, double y, double size,
               Wlawnch::Icons::IconRenderer *icon_renderer) {
  if (icon_renderer) {
    icon_renderer->render_icon(ctx, icon_name, x, y, size, icon_path);
  }
}

void draw_text(BLContext &ctx, const std::string &text_content, double x,
               double y, double w_avail, const std::string &family, int size,
               const std::string &weight, const std::string &path,
               const Wlawnch::Config::Color &color,
               const std::string &align = "center") {
  BLFont font = Gfx::get_font(family, size, weight, path);
  BLFontMetrics fm = font.metrics();
  std::string text = Gfx::truncate_text(text_content, font, w_avail);

  BLTextMetrics tm;
  BLGlyphBuffer gb;
  gb.set_utf8_text(text.c_str());
  font.shape(gb);
  font.get_text_metrics(gb, tm);

  double text_x = x;
  if (align == "center")
    text_x = x + (w_avail - tm.advance.x) / 2.0;
  else if (align == "right")
    text_x = x + w_avail - tm.advance.x;

  ctx.set_fill_style(Gfx::toBLColor(color));
  ctx.fill_utf8_text(BLPoint(text_x, y + fm.ascent), font, text.c_str());
}

double get_text_height(const std::string &family, int size,
                       const std::string &weight, const std::string &path) {
  BLFont font = Gfx::get_font(family, size, weight, path);
  BLFontMetrics fm = font.metrics();
  return fm.ascent + fm.descent;
}

double calc_vertical_height(const Wlawnch::Config::UiConfig &cfg,
                            const PreviewAssets &assets,
                            const GuiResult &selected) {
  double image_h = 0;
  if (cfg.preview_image_enable &&
      (assets.has_preview_image || assets.use_fallback_icon)) {
    image_h = cfg.preview_image_size;
  }

  double name_h = 0;
  if (cfg.preview_name_enable) {
    name_h = get_text_height(cfg.preview_name_font_family,
                             cfg.preview_name_font_size,
                             cfg.preview_name_font_weight,
                             cfg.preview_name_font_path);
  }

  double comment_h = 0;
  if (cfg.preview_comment_enable && !selected.comment.empty()) {
    comment_h = get_text_height(cfg.preview_comment_font_family,
                                cfg.preview_comment_font_size,
                                cfg.preview_comment_font_weight,
                                cfg.preview_comment_font_path);
  }

  double text_h = (name_h > 0 && comment_h > 0)
                      ? (name_h + cfg.preview_gap_v + comment_h)
                      : (name_h + comment_h);
  return cfg.preview_padding.top + std::max(image_h, text_h) +
         cfg.preview_padding.bottom;
}

double calc_horizontal_height(const Wlawnch::Config::UiConfig &cfg,
                              const PreviewAssets &assets,
                              const GuiResult &selected) {
  double total_h = 0;
  if (cfg.preview_image_enable &&
      (assets.has_preview_image || assets.use_fallback_icon)) {
    total_h += cfg.preview_image_size;
  }

  if (cfg.preview_name_enable) {
    double name_h = get_text_height(cfg.preview_name_font_family,
                                    cfg.preview_name_font_size,
                                    cfg.preview_name_font_weight,
                                    cfg.preview_name_font_path);
    if (total_h > 0)
      total_h += cfg.preview_gap_v;
    total_h += name_h;
  }

  if (cfg.preview_comment_enable && !selected.comment.empty()) {
    double comment_h = get_text_height(cfg.preview_comment_font_family,
                                       cfg.preview_comment_font_size,
                                       cfg.preview_comment_font_weight,
                                       cfg.preview_comment_font_path);
    if (total_h > 0)
      total_h += cfg.preview_gap_v;
    total_h += comment_h;
  }

  return cfg.preview_padding.top + total_h + cfg.preview_padding.bottom;
}

void draw_vertical_layout(BLContext &ctx,
                          const Wlawnch::Config::UiConfig &cfg,
                          const PreviewAssets &assets,
                          const GuiResult &selected, double x, double y,
                          double available_w,
                          Wlawnch::Icons::IconRenderer *icon_renderer) {
  double content_x = x + cfg.preview_padding.left;
  double content_y = y + cfg.preview_padding.top;
  double content_w =
      available_w - cfg.preview_padding.left - cfg.preview_padding.right;

  double text_start_x = content_x;
  if (cfg.preview_image_enable &&
      (assets.has_preview_image || assets.use_fallback_icon)) {
    double image_size = cfg.preview_image_size;
    if (assets.has_preview_image && !assets.preview_image.is_empty()) {
      double img_x =
          content_x + (image_size - assets.preview_image.width()) / 2.0;
      double img_y =
          content_y + (image_size - assets.preview_image.height()) / 2.0;
      ctx.blit_image(BLPoint(img_x, img_y), assets.preview_image);
    } else if (assets.use_fallback_icon && !assets.icon_name.empty()) {
      draw_icon(ctx, assets.icon_name, assets.icon_path, content_x, content_y,
                image_size, icon_renderer);
    }
    text_start_x = content_x + image_size + cfg.preview_gap_h;
  }

  double text_w = content_w - (text_start_x - content_x);
  double current_text_y = content_y;

  if (cfg.preview_name_enable) {
    double name_h = get_text_height(cfg.preview_name_font_family,
                                    cfg.preview_name_font_size,
                                    cfg.preview_name_font_weight,
                                    cfg.preview_name_font_path);
    double name_x = text_start_x;
    double name_w = text_w;

    if (assets.has_icon && cfg.preview_icon_enable &&
        assets.has_preview_image && !assets.use_fallback_icon) {
      double icon_y = current_text_y + (name_h - cfg.preview_icon_size) / 2.0;
      draw_icon(ctx, assets.icon_name, assets.icon_path, name_x, icon_y,
                cfg.preview_icon_size, icon_renderer);
      name_x += cfg.preview_icon_size + cfg.preview_gap_h;
      name_w -= cfg.preview_icon_size + cfg.preview_gap_h;
    }

    draw_text(ctx, selected.name, name_x, current_text_y, name_w,
              cfg.preview_name_font_family, cfg.preview_name_font_size,
              cfg.preview_name_font_weight, cfg.preview_name_font_path,
              cfg.preview_name_color, "left");
    current_text_y += name_h + cfg.preview_gap_v;
  }

  if (cfg.preview_comment_enable && !selected.comment.empty()) {
    draw_text(ctx, selected.comment, text_start_x, current_text_y, text_w,
              cfg.preview_comment_font_family, cfg.preview_comment_font_size,
              cfg.preview_comment_font_weight, cfg.preview_comment_font_path,
              cfg.preview_comment_color, "left");
  }
}

void draw_horizontal_layout(BLContext &ctx,
                            const Wlawnch::Config::UiConfig &cfg,
                            const PreviewAssets &assets,
                            const GuiResult &selected, double x, double y,
                            double available_w,
                            Wlawnch::Icons::IconRenderer *icon_renderer) {
  double content_x = x + cfg.preview_padding.left;
  double content_y = y + cfg.preview_padding.top;
  double content_w =
      available_w - cfg.preview_padding.left - cfg.preview_padding.right;
  double current_y = content_y;

  if (cfg.preview_image_enable &&
      (assets.has_preview_image || assets.use_fallback_icon)) {
    double image_size = cfg.preview_image_size;
    if (assets.has_preview_image && !assets.preview_image.is_empty()) {
      double img_x =
          content_x + (content_w - assets.preview_image.width()) / 2.0;
      ctx.blit_image(BLPoint(img_x, current_y), assets.preview_image);
    } else if (assets.use_fallback_icon && !assets.icon_name.empty()) {
      double icon_x = content_x + (content_w - image_size) / 2.0;
      draw_icon(ctx, assets.icon_name, assets.icon_path, icon_x, current_y,
                image_size, icon_renderer);
    }
    current_y += image_size + cfg.preview_gap_v;
  }

  if (cfg.preview_name_enable) {
    double name_h = get_text_height(cfg.preview_name_font_family,
                                    cfg.preview_name_font_size,
                                    cfg.preview_name_font_weight,
                                    cfg.preview_name_font_path);

    if (assets.has_icon && cfg.preview_icon_enable &&
        assets.has_preview_image && !assets.use_fallback_icon) {
      BLFont name_font = Gfx::get_font(cfg.preview_name_font_family,
                                       cfg.preview_name_font_size,
                                       cfg.preview_name_font_weight,
                                       cfg.preview_name_font_path);
      std::string truncated = Gfx::truncate_text(
          selected.name, name_font,
          content_w - cfg.preview_icon_size - cfg.preview_gap_h);

      BLGlyphBuffer gb;
      gb.set_utf8_text(truncated.c_str());
      name_font.shape(gb);
      BLTextMetrics tm;
      name_font.get_text_metrics(gb, tm);

      double unit_w = cfg.preview_icon_size + cfg.preview_gap_h + tm.advance.x;
      double unit_x = content_x + (content_w - unit_w) / 2.0;
      double icon_y = current_y + (name_h - cfg.preview_icon_size) / 2.0;
      draw_icon(ctx, assets.icon_name, assets.icon_path, unit_x, icon_y,
                cfg.preview_icon_size, icon_renderer);

      double text_x = unit_x + cfg.preview_icon_size + cfg.preview_gap_h;
      BLFontMetrics fm = name_font.metrics();
      ctx.set_fill_style(Gfx::toBLColor(cfg.preview_name_color));
      ctx.fill_utf8_text(BLPoint(text_x, current_y + fm.ascent), name_font,
                         truncated.c_str());
    } else {
      draw_text(ctx, selected.name, content_x, current_y, content_w,
                cfg.preview_name_font_family, cfg.preview_name_font_size,
                cfg.preview_name_font_weight, cfg.preview_name_font_path,
                cfg.preview_name_color, "center");
    }
    current_y += name_h;
  }

  if (cfg.preview_comment_enable && !selected.comment.empty()) {
    if (cfg.preview_name_enable ||
        (cfg.preview_image_enable &&
         (assets.has_preview_image || assets.use_fallback_icon))) {
      current_y += cfg.preview_gap_v;
    }
    draw_text(ctx, selected.comment, content_x, current_y, content_w,
              cfg.preview_comment_font_family, cfg.preview_comment_font_size,
              cfg.preview_comment_font_weight, cfg.preview_comment_font_path,
              cfg.preview_comment_color, "center");
  }
}

} // namespace

double Preview::get_height(const Wlawnch::Config::UiConfig &cfg,
                           const RenderState &state,
                           Wlawnch::ImageCache::ImageCache *image_cache) {
  if (!cfg.preview_enable || state.results.empty() ||
      state.selected_index < 0 ||
      state.selected_index >= static_cast<int>(state.results.size())) {
    return 0;
  }
  const auto &selected = state.results[state.selected_index];
  PreviewAssets assets = resolve_assets(cfg, selected, image_cache);
  return is_horizontal(cfg.preview_direction)
             ? calc_horizontal_height(cfg, assets, selected)
             : calc_vertical_height(cfg, assets, selected);
}

ComponentResult Preview::draw(ComponentContext &context) {
  auto &state = context.state;
  if (!context.cfg.preview_enable || state.results.empty() ||
      state.selected_index < 0 ||
      state.selected_index >= static_cast<int>(state.results.size())) {
    return {0, 0};
  }

  const auto &selected = state.results[state.selected_index];
  const auto &cfg = context.cfg;
  PreviewAssets assets = resolve_assets(cfg, selected, context.image_cache);

  double total_height = is_horizontal(cfg.preview_direction)
                            ? calc_horizontal_height(cfg, assets, selected)
                            : calc_vertical_height(cfg, assets, selected);

  if (cfg.preview_background.a > 0) {
    context.ctx.set_fill_style(Wlawnch::Gfx::toBLColor(cfg.preview_background));
    context.ctx.fill_rect(context.x, context.y, context.available_w,
                          total_height);
  }

  if (is_horizontal(cfg.preview_direction)) {
    draw_horizontal_layout(context.ctx, cfg, assets, selected, context.x,
                           context.y, context.available_w,
                           context.icon_renderer);
  } else {
    draw_vertical_layout(context.ctx, cfg, assets, selected, context.x,
                         context.y, context.available_w, context.icon_renderer);
  }

  return {context.available_w, total_height};
}

} // namespace Wlawnch::Core::Window::Render::Components
