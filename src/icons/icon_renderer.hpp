#pragma once

#include <atomic>
#include <blend2d.h>
#include <condition_variable>
#include <deque>
#include <functional>
#include <lawnch/lawnch.h>
#include <mutex>
#include <string>
#include <thread>
#include <unordered_map>
#include <unordered_set>

struct NSVGimage;

namespace Wlawnch::Icons {

class IconRenderer {
public:
  explicit IconRenderer(LawnchContext *ctx);
  ~IconRenderer();

  IconRenderer(const IconRenderer &) = delete;
  IconRenderer &operator=(const IconRenderer &) = delete;

  void render_icon(BLContext &ctx, const std::string &icon_name, double x,
                   double y, double size,
                   const std::string &icon_path_hint = "");

  void set_render_callback(std::function<void()> cb);

private:
  bool load_icon_image(const std::string &path, const std::string &cache_key,
                       double size);
  void worker_loop();

  LawnchContext *lawnch_ctx_;

  std::mutex icon_cache_mutex_;
  std::unordered_map<std::string, NSVGimage *> svg_cache_;
  std::unordered_map<std::string, BLImage> icon_cache_;

  std::function<void()> render_callback_;

  std::thread worker_;
  std::atomic<bool> running_{true};
  std::mutex queue_mutex_;
  std::condition_variable queue_cv_;

  struct Job {
    std::string icon_name;
    std::string icon_path_hint;
    double size;
  };

  std::deque<Job> job_queue_;
  std::unordered_set<std::string> pending_keys_;
  std::unordered_set<std::string> failed_keys_;
};

} // namespace Wlawnch::Icons
