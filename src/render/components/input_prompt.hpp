#pragma once

#include "component_base.hpp"

namespace Wlawnch::Core::Window::Render::Components {

class InputPrompt : public ComponentBase {
public:
  ComponentResult draw(ComponentContext &context) override;
  std::string name() const override { return "input_prompt"; }
  double calculate_width(const Wlawnch::Config::UiConfig &cfg);
};

} // namespace Wlawnch::Core::Window::Render::Components
