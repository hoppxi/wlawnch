#pragma once

#include "component_base.hpp"

namespace Wlawnch::Core::Window::Render::Components {

class ResultsCount : public ComponentBase {
public:
  ComponentResult draw(ComponentContext &context) override;
  std::string name() const override { return "results_count"; }
};

} // namespace Wlawnch::Core::Window::Render::Components
