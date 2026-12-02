#include "renderer.hpp"
#include "components/background.hpp"
#include "components/breadcrumbs.hpp"
#include "components/clock.hpp"
#include "components/input_box.hpp"
#include "components/input_prompt.hpp"
#include "components/preview.hpp"
#include "components/results_container.hpp"
#include "components/results_count.hpp"
#include <algorithm>
#include <set>

namespace Wlawnch::Core::Window::Render {

double estimate_component_height(
    const std::string &name, const Wlawnch::Config::UiConfig &cfg,
    const RenderState &state, Wlawnch::ImageCache::ImageCache *image_cache);
double estimate_component_width(const std::string &name,
                                const Wlawnch::Config::UiConfig &cfg,
                                const RenderState &state);

namespace {

bool is_horizontal(const std::string &dir) {
  return dir == "h" || dir == "horizontal";
}

std::vector<std::string>
get_unique_order(const std::vector<std::string> &order) {
  std::vector<std::string> unique_order;
  std::set<std::string> seen;
  for (const auto &name : order) {
    if (seen.find(name) == seen.end()) {
      unique_order.push_back(name);
      seen.insert(name);
    }
  }
  return unique_order;
}

void get_component_margins(const std::string &comp_name,
                           const Wlawnch::Config::UiConfig &cfg, double &top,
                           double &bottom, double &left, double &right) {
  top = bottom = left = right = 0;
  if (comp_name == "input") {
    top = cfg.input_margin.top;
    bottom = cfg.input_margin.bottom;
    left = cfg.input_margin.left;
    right = cfg.input_margin.right;
  } else if (comp_name == "clock") {
    top = cfg.clock_margin.top;
    bottom = cfg.clock_margin.bottom;
    left = cfg.clock_margin.left;
    right = cfg.clock_margin.right;
  } else if (comp_name == "results_count") {
    top = cfg.results_count_margin.top;
    bottom = cfg.results_count_margin.bottom;
    left = cfg.results_count_margin.left;
    right = cfg.results_count_margin.right;
  } else if (comp_name == "preview") {
    top = cfg.preview_margin.top;
    bottom = cfg.preview_margin.bottom;
    left = cfg.preview_margin.left;
    right = cfg.preview_margin.right;
  } else if (comp_name == "breadcrumbs") {
    top = cfg.breadcrumbs_margin.top;
    bottom = cfg.breadcrumbs_margin.bottom;
    left = cfg.breadcrumbs_margin.left;
    right = cfg.breadcrumbs_margin.right;
  }
}

} // namespace

Renderer::Renderer() { init_components(); }
Renderer::~Renderer() = default;

void Renderer::init_components() {
  components["background"] = std::make_unique<Components::Background>();
  components["input"] = std::make_unique<Components::InputBox>();
  components["input_prompt"] = std::make_unique<Components::InputPrompt>();
  components["results_count"] = std::make_unique<Components::ResultsCount>();
  components["results"] = std::make_unique<Components::ResultsContainer>();
  components["preview"] = std::make_unique<Components::Preview>();
  components["clock"] = std::make_unique<Components::Clock>();
  components["breadcrumbs"] = std::make_unique<Components::Breadcrumbs>();
}

void Renderer::render(BLContext &ctx, int width, int height,
                      const Wlawnch::Config::UiConfig &cfg,
                      const RenderState &state) {
  if (!cached_metrics.valid)
    update_metrics(cfg);

  if (components.count("background")) {
    ComponentContext bg_ctx{ctx,
                            width,
                            height,
                            cfg,
                            state,
                            0,
                            0,
                            static_cast<double>(width),
                            static_cast<double>(height),
                            m_icon_renderer,
                            m_image_cache};
    components["background"]->draw(bg_ctx);
  }

  if (is_horizontal(cfg.layout_direction)) {
    render_horizontal(ctx, width, height, cfg, state);
    return;
  }

  bool use_side_preview =
      cfg.preview_enable &&
      (cfg.layout_preview_side == "left" || cfg.layout_preview_side == "right");

  if (use_side_preview) {
    render_with_side_preview(ctx, width, height, cfg, state,
                             cfg.layout_preview_side == "left");
  } else {
    render_vertical(ctx, width, height, cfg, state);
  }
}

void Renderer::render_vertical(BLContext &ctx, int width, int height,
                               const Wlawnch::Config::UiConfig &cfg,
                               const RenderState &state) {
  double available_w = width - (cfg.window_border_width * 2) -
                       cfg.window_padding.left - cfg.window_padding.right;
  double x = cfg.window_border_width + cfg.window_padding.left;
  double total_available_h = height - (cfg.window_border_width * 2) -
                             cfg.window_padding.top - cfg.window_padding.bottom;

  auto unique_order = get_unique_order(cfg.layout_order);

  double fixed_heights = 0;
  for (const auto &comp_name : unique_order) {
    if (comp_name == "background" || comp_name == "results")
      continue;
    fixed_heights +=
        estimate_component_height(comp_name, cfg, state, m_image_cache);
  }

  double results_h = std::max(0.0, total_available_h - fixed_heights);
  double current_y = cfg.window_border_width + cfg.window_padding.top;

  for (const auto &comp_name : unique_order) {
    if (comp_name == "background")
      continue;

    auto it = components.find(comp_name);
    if (it == components.end())
      continue;

    double comp_h =
        (comp_name == "results")
            ? results_h
            : estimate_component_height(comp_name, cfg, state, m_image_cache);
    if (comp_h <= 0)
      continue;

    double m_top, m_bottom, m_left, m_right;
    get_component_margins(comp_name, cfg, m_top, m_bottom, m_left, m_right);

    current_y += m_top;
    double draw_h = comp_h - (m_top + m_bottom);
    double draw_x = x + m_left;
    double draw_w = available_w - (m_left + m_right);

    if (comp_name == "input") {
      if (!cfg.input_visible)
        continue;
      auto prompt_comp = dynamic_cast<Components::InputPrompt *>(
          components["input_prompt"].get());

      if (prompt_comp && cfg.input_prompt_enable) {
        double pm_l = cfg.input_prompt_margin.left;
        double pm_r = cfg.input_prompt_margin.right;
        double pm_t = cfg.input_prompt_margin.top;
        double pm_b = cfg.input_prompt_margin.bottom;

        double prompt_width = prompt_comp->calculate_width(cfg) + pm_l + pm_r;
        double prompt_comp_h = estimate_component_height("input_prompt", cfg,
                                                         state, m_image_cache);
        double input_width = draw_w - prompt_width;
        bool prompt_on_left = cfg.input_prompt_side != "right";

        double prompt_draw_x =
            prompt_on_left ? draw_x + pm_l : draw_x + input_width + pm_l;
        double prompt_draw_y = (current_y - m_top) + pm_t;
        double input_draw_x = prompt_on_left ? draw_x + prompt_width : draw_x;

        ComponentContext prompt_ctx{ctx,
                                    width,
                                    height,
                                    cfg,
                                    state,
                                    prompt_draw_x,
                                    prompt_draw_y,
                                    prompt_width - (pm_l + pm_r),
                                    prompt_comp_h - (pm_t + pm_b),
                                    m_icon_renderer,
                                    m_image_cache};
        prompt_comp->draw(prompt_ctx);

        ComponentContext input_ctx{
            ctx,    width,           height,       cfg,
            state,  input_draw_x,    current_y,    input_width,
            draw_h, m_icon_renderer, m_image_cache};
        it->second->draw(input_ctx);
        current_y += draw_h + m_bottom;
        continue;
      }
    }

    ComponentContext comp_ctx{ctx,    width,           height,       cfg,
                              state,  draw_x,          current_y,    draw_w,
                              draw_h, m_icon_renderer, m_image_cache};
    auto result = it->second->draw(comp_ctx);
    current_y += result.used_height + m_bottom;
  }
}

void Renderer::render_horizontal(BLContext &ctx, int width, int height,
                                 const Wlawnch::Config::UiConfig &cfg,
                                 const RenderState &state) {
  double total_available_w = width - (cfg.window_border_width * 2) -
                             cfg.window_padding.left - cfg.window_padding.right;
  double available_h = height - (cfg.window_border_width * 2) -
                       cfg.window_padding.top - cfg.window_padding.bottom;
  double y = cfg.window_border_width + cfg.window_padding.top;

  auto unique_order = get_unique_order(cfg.layout_order);

  double fixed_widths = 0;
  for (const auto &comp_name : unique_order) {
    if (comp_name == "background" || comp_name == "results")
      continue;
    fixed_widths += estimate_component_width(comp_name, cfg, state);
  }

  double results_w = std::max(0.0, total_available_w - fixed_widths);
  double current_x = cfg.window_border_width + cfg.window_padding.left;

  for (const auto &comp_name : unique_order) {
    if (comp_name == "background")
      continue;

    auto it = components.find(comp_name);
    if (it == components.end())
      continue;

    double comp_w = (comp_name == "results")
                        ? results_w
                        : estimate_component_width(comp_name, cfg, state);
    if (comp_w <= 0)
      continue;

    double m_top, m_bottom, m_left, m_right;
    get_component_margins(comp_name, cfg, m_top, m_bottom, m_left, m_right);

    current_x += m_left;
    double draw_w = comp_w - (m_left + m_right);
    double draw_y = y + m_top;
    double draw_h = available_h - (m_top + m_bottom);

    if (comp_name == "input") {
      if (!cfg.input_visible)
        continue;
      auto prompt_comp = dynamic_cast<Components::InputPrompt *>(
          components["input_prompt"].get());

      if (prompt_comp && cfg.input_prompt_enable) {
        double pm_l = cfg.input_prompt_margin.left;
        double pm_r = cfg.input_prompt_margin.right;
        double pm_t = cfg.input_prompt_margin.top;
        double pm_b = cfg.input_prompt_margin.bottom;

        double prompt_width = prompt_comp->calculate_width(cfg) + pm_l + pm_r;
        double input_width = draw_w - prompt_width;
        bool prompt_on_left = cfg.input_prompt_side != "right";

        double prompt_draw_x =
            prompt_on_left ? current_x + pm_l : current_x + input_width + pm_l;
        double input_draw_x =
            prompt_on_left ? current_x + prompt_width : current_x;

        ComponentContext prompt_ctx{ctx,
                                    width,
                                    height,
                                    cfg,
                                    state,
                                    prompt_draw_x,
                                    draw_y + pm_t,
                                    prompt_width - (pm_l + pm_r),
                                    draw_h - (pm_t + pm_b),
                                    m_icon_renderer,
                                    m_image_cache};
        prompt_comp->draw(prompt_ctx);

        ComponentContext input_ctx{
            ctx,    width,           height,       cfg,
            state,  input_draw_x,    draw_y,       input_width,
            draw_h, m_icon_renderer, m_image_cache};
        it->second->draw(input_ctx);
        current_x += draw_w + m_right;
        continue;
      }
    }

    ComponentContext comp_ctx{ctx,    width,           height,       cfg,
                              state,  current_x,       draw_y,       draw_w,
                              draw_h, m_icon_renderer, m_image_cache};
    it->second->draw(comp_ctx);
    current_x += draw_w + m_right;
  }
}

void Renderer::render_with_side_preview(BLContext &ctx, int width, int height,
                                        const Wlawnch::Config::UiConfig &cfg,
                                        const RenderState &state,
                                        bool preview_on_left) {
  double available_w = width - (cfg.window_border_width * 2) -
                       cfg.window_padding.left - cfg.window_padding.right;
  double preview_w = (available_w * cfg.layout_preview_ratio) / 100.0;
  double content_w = available_w - preview_w;

  double preview_x =
      preview_on_left
          ? cfg.window_border_width + cfg.window_padding.left
          : cfg.window_border_width + cfg.window_padding.left + content_w;
  double content_x =
      preview_on_left
          ? cfg.window_border_width + cfg.window_padding.left + preview_w
          : cfg.window_border_width + cfg.window_padding.left;

  double total_available_h = height - (cfg.window_border_width * 2) -
                             cfg.window_padding.top - cfg.window_padding.bottom;

  if (cfg.preview_enable && !state.results.empty()) {
    auto it = components.find("preview");
    if (it != components.end()) {
      double p_l = cfg.preview_margin.left;
      double p_r = cfg.preview_margin.right;
      double p_t = cfg.preview_margin.top;
      double p_b = cfg.preview_margin.bottom;

      ComponentContext preview_ctx{ctx,
                                   width,
                                   height,
                                   cfg,
                                   state,
                                   preview_x + p_l,
                                   cfg.window_border_width +
                                       cfg.window_padding.top + p_t,
                                   preview_w - (p_l + p_r),
                                   total_available_h - (p_t + p_b),
                                   m_icon_renderer,
                                   m_image_cache};
      it->second->draw(preview_ctx);
    }
  }

  auto unique_order = get_unique_order(cfg.layout_order);
  double fixed_heights = 0;
  for (const auto &comp_name : unique_order) {
    if (comp_name == "background" || comp_name == "preview" ||
        comp_name == "results")
      continue;
    fixed_heights +=
        estimate_component_height(comp_name, cfg, state, m_image_cache);
  }

  double results_h = std::max(0.0, total_available_h - fixed_heights);
  double current_y = cfg.window_border_width + cfg.window_padding.top;

  for (const auto &comp_name : unique_order) {
    if (comp_name == "background" || comp_name == "preview")
      continue;

    auto it = components.find(comp_name);
    if (it == components.end())
      continue;

    double comp_h =
        (comp_name == "results")
            ? results_h
            : estimate_component_height(comp_name, cfg, state, m_image_cache);
    if (comp_h <= 0)
      continue;

    double m_top, m_bottom, m_left, m_right;
    get_component_margins(comp_name, cfg, m_top, m_bottom, m_left, m_right);

    current_y += m_top;
    double draw_h = comp_h - (m_top + m_bottom);
    double draw_x = content_x + m_left;
    double draw_w = content_w - (m_left + m_right);

    if (comp_name == "input") {
      auto prompt_comp = dynamic_cast<Components::InputPrompt *>(
          components["input_prompt"].get());

      if (prompt_comp && cfg.input_prompt_enable) {
        double pm_l = cfg.input_prompt_margin.left;
        double pm_r = cfg.input_prompt_margin.right;
        double pm_t = cfg.input_prompt_margin.top;
        double pm_b = cfg.input_prompt_margin.bottom;

        double prompt_width = prompt_comp->calculate_width(cfg) + pm_l + pm_r;
        double prompt_comp_h = estimate_component_height("input_prompt", cfg,
                                                         state, m_image_cache);
        double input_width = draw_w - prompt_width;
        bool prompt_on_left = cfg.input_prompt_side != "right";

        double prompt_draw_x =
            prompt_on_left ? draw_x + pm_l : draw_x + input_width + pm_l;
        double prompt_draw_y = (current_y - m_top) + pm_t;
        double input_draw_x = prompt_on_left ? draw_x + prompt_width : draw_x;

        ComponentContext prompt_ctx{ctx,
                                    width,
                                    height,
                                    cfg,
                                    state,
                                    prompt_draw_x,
                                    prompt_draw_y,
                                    prompt_width - (pm_l + pm_r),
                                    prompt_comp_h - (pm_t + pm_b),
                                    m_icon_renderer,
                                    m_image_cache};
        prompt_comp->draw(prompt_ctx);

        ComponentContext input_ctx{
            ctx,    width,           height,       cfg,
            state,  input_draw_x,    current_y,    input_width,
            draw_h, m_icon_renderer, m_image_cache};
        it->second->draw(input_ctx);
        current_y += draw_h + m_bottom;
        continue;
      }
    }

    ComponentContext comp_ctx{ctx,    width,           height,       cfg,
                              state,  draw_x,          current_y,    draw_w,
                              draw_h, m_icon_renderer, m_image_cache};
    auto result = it->second->draw(comp_ctx);
    current_y += result.used_height + m_bottom;
  }
}

} // namespace Wlawnch::Core::Window::Render
