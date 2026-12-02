#pragma once

#include <blend2d.h>
#include <map>
#include <memory>
#include <string>
#include <vector>

#include "../config/ui.hpp"
#include "components/component_base.hpp"
#include "render_state.hpp"

namespace Wlawnch::Icons {
class IconRenderer;
}
namespace Wlawnch::ImageCache {
class ImageCache;
}

namespace Wlawnch::Core::Window::Render {

class Renderer {
public:
  Renderer();
  ~Renderer();

  void set_icon_renderer(Wlawnch::Icons::IconRenderer *renderer) {
    m_icon_renderer = renderer;
  }
  void set_image_cache(Wlawnch::ImageCache::ImageCache *cache) {
    m_image_cache = cache;
  }

  void render(BLContext &ctx, int width, int height,
              const Wlawnch::Config::UiConfig &cfg,
              const RenderState &state);
  int get_visible_count(int height, const Wlawnch::Config::UiConfig &cfg);

private:
  struct Metrics {
    double item_height = 0;
    bool valid = false;
  } cached_metrics;

  Wlawnch::Icons::IconRenderer *m_icon_renderer = nullptr;
  Wlawnch::ImageCache::ImageCache *m_image_cache = nullptr;

  std::map<std::string, std::unique_ptr<ComponentBase>> components;

  void init_components();
  void update_metrics(const Wlawnch::Config::UiConfig &cfg);
  void render_vertical(BLContext &ctx, int width, int height,
                       const Wlawnch::Config::UiConfig &cfg,
                       const RenderState &state);
  void render_horizontal(BLContext &ctx, int width, int height,
                         const Wlawnch::Config::UiConfig &cfg,
                         const RenderState &state);
  void render_with_side_preview(BLContext &ctx, int width, int height,
                                const Wlawnch::Config::UiConfig &cfg,
                                const RenderState &state, bool preview_on_left);
};

} // namespace Wlawnch::Core::Window::Render
