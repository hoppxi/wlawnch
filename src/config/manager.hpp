#pragma once

#include "ui.hpp"
#include <shared_mutex>
#include <string>

namespace Wlawnch::Config {

class ConfigManager {
public:
  ConfigManager();
  ~ConfigManager() = default;

  ConfigManager(const ConfigManager &) = delete;
  ConfigManager &operator=(const ConfigManager &) = delete;

  void Load(const std::string &path);
  void Merge(const std::string &path);

  [[nodiscard]] const UiConfig &Get() const;

private:
  bool load_theme_file(const std::string &name, const std::string &config_path);
  void load_preset_file(const std::string &name,
                        const std::string &config_path);

  UiConfig config_;
  mutable std::shared_mutex mutex_;
};

} // namespace Wlawnch::Config
