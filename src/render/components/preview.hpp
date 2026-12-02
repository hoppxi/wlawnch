#pragma once

#include "component_base.hpp"
#include <string>

namespace Wlawnch::ImageCache {
class ImageCache;
}

namespace Wlawnch::Core::Window::Render::Components {

class Preview : public ComponentBase {
public:
  ComponentResult draw(ComponentContext &context) override;
  std::string name() const override { return "preview"; }

  static double get_height(const Wlawnch::Config::UiConfig &cfg,
                           const RenderState &state,
                           Wlawnch::ImageCache::ImageCache *image_cache = nullptr);
};

} // namespace Wlawnch::Core::Window::Render::Components
