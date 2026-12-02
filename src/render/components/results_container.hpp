#pragma once

#include "component_base.hpp"
#include "../render_state.hpp"
#include <string>

namespace Wlawnch::Core::Window::Render::Components {

class ResultsContainer : public ComponentBase {
public:
  ComponentResult draw(ComponentContext &context) override;
  std::string name() const override { return "results"; }

  double get_item_height(const Wlawnch::Config::UiConfig &cfg) const;

private:
  mutable double cached_item_height = 0;
  mutable bool metrics_valid = false;

  void update_metrics(const Wlawnch::Config::UiConfig &cfg) const;
  void draw_result_item(BLContext &ctx, const Wlawnch::Config::UiConfig &cfg,
                        const GuiResult &result, double item_x, double item_y,
                        double item_w, double item_h, bool is_selected,
                        const std::string &search_text,
                        Wlawnch::Icons::IconRenderer *icon_renderer) const;
};

} // namespace Wlawnch::Core::Window::Render::Components
