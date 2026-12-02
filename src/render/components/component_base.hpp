#pragma once

#include <blend2d.h>
#include <string>

#include "../../config/ui.hpp"

namespace Wlawnch::Icons {
class IconRenderer;
}
namespace Wlawnch::ImageCache {
class ImageCache;
}

namespace Wlawnch::Core::Window::Render {

struct RenderState;

struct ComponentContext {
  BLContext &ctx;
  int window_width;
  int window_height;
  const Wlawnch::Config::UiConfig &cfg;
  const RenderState &state;

  double x;
  double y;
  double available_w;
  double available_h;

  Wlawnch::Icons::IconRenderer *icon_renderer = nullptr;
  Wlawnch::ImageCache::ImageCache *image_cache = nullptr;
};

struct ComponentResult {
  double used_width = 0;
  double used_height = 0;
};

class ComponentBase {
public:
  virtual ~ComponentBase() = default;
  virtual ComponentResult draw(ComponentContext &context) = 0;
  virtual std::string name() const = 0;
};

} // namespace Wlawnch::Core::Window::Render
