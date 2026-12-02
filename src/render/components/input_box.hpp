#pragma once

#include "component_base.hpp"

namespace Wlawnch::Core::Window::Render::Components {

class InputBox : public ComponentBase {
public:
  ComponentResult draw(ComponentContext &context) override;
  std::string name() const override { return "input"; }
};

} // namespace Wlawnch::Core::Window::Render::Components
