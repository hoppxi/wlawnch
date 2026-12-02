#pragma once

#include "component_base.hpp"

namespace Wlawnch::Core::Window::Render::Components {

class Breadcrumbs : public ComponentBase {
public:
  ComponentResult draw(ComponentContext &context) override;
  std::string name() const override { return std::string("breadcrumbs"); }
};

} // namespace Wlawnch::Core::Window::Render::Components
