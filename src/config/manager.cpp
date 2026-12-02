#include "manager.hpp"
#include "toml_helpers.hpp"
#include "validator.hpp"
#include <mutex>

namespace Wlawnch::Config {

namespace {

void log_validation(const std::string &title,
                    const Validator::ValidationResult &val_res) {
  if (val_res.success && val_res.warnings.empty())
    return;

  std::string msg = "\n[" + title + "]\n";
  if (!val_res.errors.empty()) {
    msg += "  Errors (" + std::to_string(val_res.errors.size()) + "):\n";
    for (const auto &err : val_res.errors)
      msg += "    - " + err + "\n";
  }
  if (!val_res.warnings.empty()) {
    msg += "  Warnings (" + std::to_string(val_res.warnings.size()) + "):\n";
    for (const auto &w : val_res.warnings)
      msg += "    - " + w + "\n";
  }

  Wlawnch::Logger::log("Config",
                       !val_res.success ? Wlawnch::Logger::LogLevel::ERROR
                                        : Wlawnch::Logger::LogLevel::WARNING,
                       msg);
}

void apply_ui_toml(const toml::table &root, UiConfig &config) {
  Detail::apply_window_and_input(root, config);
  Detail::apply_widgets(root, config);
}

} // namespace

ConfigManager::ConfigManager() { set_ui_defaults(config_); }

bool ConfigManager::load_theme_file(const std::string &name,
                                    const std::string &config_path) {
  auto file = TomlHelpers::findDataFile("themes", name, config_path);
  if (file.empty()) {
    Wlawnch::Logger::log("Config", Wlawnch::Logger::LogLevel::WARNING,
                         "Theme '" + name +
                             "' not found in any data directory");
    return false;
  }

  try {
    auto tbl = toml::parse_file(file.string());
    log_validation("Theme Validation: " + name, Validator::validateTheme(tbl));

    if (auto *colors = TomlHelpers::getTable(tbl, "colors")) {
      for (auto &[key, val] : *colors) {
        if (auto str = val.as_string()) {
          config_.theme_colors[std::string(key.str())] =
              Wlawnch::Config::parseHexColor(str->get());
        }
      }
    }

    Wlawnch::Logger::log("Config", Wlawnch::Logger::LogLevel::INFO,
                         "Loaded theme: " + name + " (" + file.string() + ")");
    return true;
  } catch (const toml::parse_error &e) {
    Wlawnch::Logger::log("Config", Wlawnch::Logger::LogLevel::WARNING,
                         "Failed to parse theme '" + name +
                             "': " + std::string(e.what()));
    return false;
  }
}

void ConfigManager::load_preset_file(const std::string &name,
                                     const std::string &config_path) {
  auto file = TomlHelpers::findDataFile("presets", name, config_path);
  if (file.empty()) {
    Wlawnch::Logger::log("Config", Wlawnch::Logger::LogLevel::WARNING,
                         "Preset '" + name +
                             "' not found in any data directory");
    return;
  }

  try {
    auto tbl = toml::parse_file(file.string());
    log_validation("Preset Validation: " + name,
                   Validator::validateConfig(tbl, true));
    apply_ui_toml(tbl, config_);
    Wlawnch::Logger::log("Config", Wlawnch::Logger::LogLevel::INFO,
                         "Loaded preset: " + name + " (" + file.string() + ")");
  } catch (const toml::parse_error &e) {
    Wlawnch::Logger::log("Config", Wlawnch::Logger::LogLevel::WARNING,
                         "Failed to parse preset '" + name +
                             "': " + std::string(e.what()));
  }
}

void ConfigManager::Load(const std::string &path) {
  std::unique_lock lock(mutex_);
  set_ui_defaults(config_);

  toml::table user_config;
  try {
    user_config = toml::parse_file(path);
    log_validation("Config Validation: " + path,
                   Validator::validateConfig(user_config, false));
  } catch (const toml::parse_error &e) {
    Wlawnch::Logger::log("Config", Wlawnch::Logger::LogLevel::WARNING,
                         "Unable to parse '" + path + "': " +
                             std::string(e.what()) + ". Using defaults.");
    return;
  }

  std::string theme_name, preset_name;
  if (auto *a = TomlHelpers::getTable(user_config, "appearance")) {
    theme_name = TomlHelpers::getStr(*a, "theme", "");
    preset_name = TomlHelpers::getStr(*a, "preset", "");
  }

  bool theme_ok = theme_name.empty() || load_theme_file(theme_name, path);
  if (!preset_name.empty()) {
    if (!theme_ok) {
      Wlawnch::Logger::log("Config", Wlawnch::Logger::LogLevel::WARNING,
                           "Skipping preset '" + preset_name + "' — theme '" +
                               theme_name + "' failed to load");
    } else {
      load_preset_file(preset_name, path);
    }
  }

  apply_ui_toml(user_config, config_);
  Wlawnch::Logger::log("Config", Wlawnch::Logger::LogLevel::INFO,
                       "Configuration loaded from '" + path + "'");
}

void ConfigManager::Merge(const std::string &path) {
  std::unique_lock lock(mutex_);
  try {
    auto tbl = toml::parse_file(path);
    log_validation("Merge Config Validation: " + path,
                   Validator::validateConfig(tbl, false));
    apply_ui_toml(tbl, config_);
    Wlawnch::Logger::log("Config", Wlawnch::Logger::LogLevel::INFO,
                         "Merged configuration from '" + path + "'");
  } catch (const toml::parse_error &e) {
    Wlawnch::Logger::log("Config", Wlawnch::Logger::LogLevel::WARNING,
                         "Unable to merge '" + path +
                             "': " + std::string(e.what()) + ". Skipping.");
  }
}

const UiConfig &ConfigManager::Get() const {
  std::shared_lock lock(mutex_);
  return config_;
}

} // namespace Wlawnch::Config
