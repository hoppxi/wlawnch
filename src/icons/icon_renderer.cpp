#include "icon_renderer.hpp"
#include "../helpers/logger.hpp"
#include <algorithm>
#include <cmath>
#include <vector>

#define NANOSVG_IMPLEMENTATION
#include <nanosvg.h>
#define NANOSVGRAST_IMPLEMENTATION
#include <nanosvgrast.h>

namespace Wlawnch::Icons {

IconRenderer::IconRenderer(LawnchContext *ctx) : lawnch_ctx_(ctx) {
  worker_ = std::thread(&IconRenderer::worker_loop, this);
}

IconRenderer::~IconRenderer() {
  {
    std::lock_guard<std::mutex> lock(queue_mutex_);
    running_ = false;
  }
  queue_cv_.notify_all();

  if (worker_.joinable()) {
    worker_.join();
  }

  std::lock_guard<std::mutex> lock(icon_cache_mutex_);
  for (auto &pair : svg_cache_) {
    if (pair.second)
      nsvgDelete(pair.second);
  }
}

void IconRenderer::set_render_callback(std::function<void()> cb) {
  std::lock_guard<std::mutex> lock(queue_mutex_);
  render_callback_ = std::move(cb);
}

bool IconRenderer::load_icon_image(const std::string &path,
                                   const std::string &cache_key, double size) {
  if (path.find(".png") != std::string::npos ||
      path.find(".jpg") != std::string::npos ||
      path.find(".jpeg") != std::string::npos) {
    BLImage img;
    BLResult err = img.read_from_file(path.c_str());
    if (err == BL_SUCCESS) {
      int w = static_cast<int>(size);
      int h = static_cast<int>(size);

      if (img.width() != w || img.height() != h) {
        BLImage scaled(w, h, BL_FORMAT_PRGB32);
        BLContext scaledCtx(scaled);
        scaledCtx.set_comp_op(BL_COMP_OP_SRC_COPY);

        double scaleX = static_cast<double>(w) / img.width();
        double scaleY = static_cast<double>(h) / img.height();
        double scale = std::min(scaleX, scaleY);
        double sw = img.width() * scale;
        double sh = img.height() * scale;
        double tx = (w - sw) * 0.5;
        double ty = (h - sh) * 0.5;

        scaledCtx.blit_image(BLRect(tx, ty, sw, sh), img);
        scaledCtx.end();

        std::lock_guard<std::mutex> lock(icon_cache_mutex_);
        icon_cache_[cache_key] = scaled;
      } else {
        std::lock_guard<std::mutex> lock(icon_cache_mutex_);
        icon_cache_[cache_key] = img;
      }
      return true;
    }
    Logger::log("IconRenderer", Logger::LogLevel::ERROR,
                "Blend2D failed to load: " + path);
    return false;
  }

  if (path.find(".svg") != std::string::npos) {
    NSVGimage *image = nullptr;
    {
      std::lock_guard<std::mutex> lock(icon_cache_mutex_);
      auto it = svg_cache_.find(path);
      if (it != svg_cache_.end()) {
        image = it->second;
      }
    }

    if (!image) {
      image = nsvgParseFromFile(path.c_str(), "px", 96.0f);
      if (image) {
        std::lock_guard<std::mutex> lock(icon_cache_mutex_);
        svg_cache_[path] = image;
      }
    }

    if (!image)
      return false;

    NSVGrasterizer *rast = nsvgCreateRasterizer();
    if (!rast)
      return false;

    int w = static_cast<int>(size);
    int h = static_cast<int>(size);

    float scaleX = static_cast<float>(size) / image->width;
    float scaleY = static_cast<float>(size) / image->height;
    float scale = (scaleX < scaleY) ? scaleX : scaleY;

    float tx =
        std::round((static_cast<float>(size) - (image->width * scale)) * 0.5f);
    float ty =
        std::round((static_cast<float>(size) - (image->height * scale)) * 0.5f);

    int stride = w * 4;
    std::vector<unsigned char> temp_buffer(stride * h, 0);

    nsvgRasterize(rast, image, tx, ty, scale, temp_buffer.data(), w, h, stride);
    nsvgDeleteRasterizer(rast);

    BLImage img(w, h, BL_FORMAT_PRGB32);
    BLImageData imgData;
    img.make_mutable(&imgData);

    unsigned char *blData = static_cast<unsigned char *>(imgData.pixel_data);
    int blStride = imgData.stride;
    const unsigned char *srcData = temp_buffer.data();

    for (int iy = 0; iy < h; ++iy) {
      const unsigned char *srcRow = srcData + iy * stride;
      unsigned char *dstRow = blData + iy * blStride;
      for (int ix = 0; ix < w; ++ix) {
        unsigned int r = srcRow[ix * 4 + 0];
        unsigned int g = srcRow[ix * 4 + 1];
        unsigned int b = srcRow[ix * 4 + 2];
        unsigned int a = srcRow[ix * 4 + 3];

        if (a > 0) {
          r = (r * a + 127) / 255;
          g = (g * a + 127) / 255;
          b = (b * a + 127) / 255;
          dstRow[ix * 4 + 0] = static_cast<unsigned char>(b);
          dstRow[ix * 4 + 1] = static_cast<unsigned char>(g);
          dstRow[ix * 4 + 2] = static_cast<unsigned char>(r);
          dstRow[ix * 4 + 3] = static_cast<unsigned char>(a);
        } else {
          *reinterpret_cast<uint32_t *>(&dstRow[ix * 4]) = 0;
        }
      }
    }

    std::lock_guard<std::mutex> lock(icon_cache_mutex_);
    icon_cache_[cache_key] = img;
    return true;
  }

  return false;
}

void IconRenderer::render_icon(BLContext &ctx, const std::string &icon_name,
                               double x, double y, double size,
                               const std::string &icon_path_hint) {
  if (icon_name.empty() && icon_path_hint.empty())
    return;

  std::string key_base = icon_name.empty() ? icon_path_hint : icon_name;
  std::string cache_key =
      key_base + "_" + std::to_string(static_cast<int>(size));

  {
    std::lock_guard<std::mutex> lock(icon_cache_mutex_);
    auto it = icon_cache_.find(cache_key);
    if (it != icon_cache_.end()) {
      ctx.blit_image(BLPoint(std::floor(x), std::floor(y)), it->second);
      return;
    }
  }

  {
    std::lock_guard<std::mutex> lock(queue_mutex_);
    if (failed_keys_.count(cache_key))
      return;

    if (pending_keys_.find(cache_key) == pending_keys_.end()) {
      pending_keys_.insert(cache_key);
      job_queue_.push_back({key_base, icon_path_hint, size});
      queue_cv_.notify_one();
    }
  }
}

void IconRenderer::worker_loop() {
  while (running_) {
    Job current_job;
    {
      std::unique_lock<std::mutex> lock(queue_mutex_);
      queue_cv_.wait(lock, [this] { return !job_queue_.empty() || !running_; });
      if (!running_)
        return;

      current_job = std::move(job_queue_.front());
      job_queue_.pop_front();
    }

    std::string cache_key = current_job.icon_name + "_" +
                            std::to_string(static_cast<int>(current_job.size));

    std::string path = current_job.icon_path_hint;
    if (path.empty() && lawnch_ctx_) {
      char *resolved =
          lawnch_resolve_icon(lawnch_ctx_, current_job.icon_name.c_str());
      if (resolved) {
        path = resolved;
        lawnch_free_string(resolved);
      }
    }

    bool success = false;
    if (!path.empty()) {
      success = load_icon_image(path, cache_key, current_job.size);
    }

    {
      std::lock_guard<std::mutex> lock(queue_mutex_);
      pending_keys_.erase(cache_key);
      if (!success) {
        failed_keys_.insert(cache_key);
      } else if (render_callback_) {
        render_callback_();
      }
    }
  }
}

} // namespace Wlawnch::Icons
