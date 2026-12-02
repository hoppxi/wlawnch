#pragma once

#include "color.hpp"
#include "parse.hpp"
#include "../helpers/fs.hpp"
#include "../helpers/logger.hpp"
#include "ui.hpp"

#include <algorithm>
#include <cstdlib>
#include <filesystem>
#include <map>
#include <string>
#include <string_view>
#include <toml++/toml.hpp>
#include <vector>

namespace Wlawnch::Config::TomlHelpers {

using Wlawnch::Config::Color;
using Wlawnch::Config::Padding;

inline std::string
resolveVar(const std::string &val,
           const std::map<std::string, Color> &theme_colors) {
  if (val.empty())
    return val;

  if (Wlawnch::Config::isColorFunction(val)) {
    return Wlawnch::Config::processColorFunction(val, theme_colors);
  }

  if (val[0] == '$') {
    std::string var_name = val.substr(1);
    auto it = theme_colors.find(var_name);
    if (it != theme_colors.end()) {
      auto toHex = [](double v) -> int {
        return static_cast<int>(std::clamp(v, 0.0, 1.0) * 255.0 + 0.5);
      };
      char buf[10];
      std::snprintf(buf, sizeof(buf), "#%02X%02X%02X%02X", toHex(it->second.r),
                    toHex(it->second.g), toHex(it->second.b),
                    toHex(it->second.a));
      return std::string(buf);
    }

    Wlawnch::Logger::log("Config", Wlawnch::Logger::LogLevel::WARNING,
                           "Unknown theme variable: " + val);
    return val;
  }

  return val;
}

inline Color readColor(const toml::node &node,
                       const std::map<std::string, Color> &theme_colors) {
  if (auto str = node.as_string()) {
    std::string val = resolveVar(str->get(), theme_colors);
    return Wlawnch::Config::parseColor(val);
  }
  return {0, 0, 0, 1};
}

inline Color getColor(const toml::table &tbl, std::string_view key,
                      const std::map<std::string, Color> &theme_colors,
                      const Color &def) {
  if (auto node = tbl[key]; node)
    return readColor(*node.node(), theme_colors);
  return def;
}

inline Color getFontColor(const toml::table &tbl,
                          const std::map<std::string, Color> &theme_colors,
                          const Color &def) {
  if (auto node = tbl["color"]; node)
    return readColor(*node.node(), theme_colors);
  if (auto node = tbl["foreground"]; node)
    return readColor(*node.node(), theme_colors);
  return def;
}

inline Padding getPadding(const toml::table &tbl, std::string_view key,
                          const Padding &def) {
  auto node = tbl[key];
  if (!node)
    return def;
  if (auto arr = node.as_array()) {
    std::vector<int64_t> vals;
    for (auto &el : *arr)
      if (auto v = el.as_integer())
        vals.push_back(v->get());
    return Wlawnch::Config::parsePaddingFromArray(vals);
  }
  if (auto val = node.as_integer())
    return Padding(static_cast<int>(val->get()));
  if (auto str = node.as_string())
    return Wlawnch::Config::parsePadding(str->get());
  return def;
}

inline std::string getStr(const toml::table &tbl, std::string_view key,
                          const std::string &def) {
  if (auto v = tbl[key].as_string())
    return v->get();
  return def;
}

inline int getInt(const toml::table &tbl, std::string_view key, int def) {
  if (auto v = tbl[key].as_integer())
    return static_cast<int>(v->get());
  return def;
}

inline double getDouble(const toml::table &tbl, std::string_view key,
                        double def) {
  if (auto v = tbl[key].as_floating_point())
    return v->get();
  if (auto v = tbl[key].as_integer())
    return static_cast<double>(v->get());
  return def;
}

inline bool getBool(const toml::table &tbl, std::string_view key, bool def) {
  if (auto v = tbl[key].as_boolean())
    return v->get();
  return def;
}

inline std::vector<std::string>
getStrArray(const toml::table &tbl, std::string_view key,
            const std::vector<std::string> &def) {
  auto node = tbl[key];
  if (!node)
    return def;
  if (auto arr = node.as_array()) {
    std::vector<std::string> result;
    for (auto &el : *arr)
      if (auto s = el.as_string())
        result.push_back(s->get());
    return result;
  }
  return def;
}

inline const toml::table *getTable(const toml::table &root,
                                   std::string_view path) {
  auto node = root.at_path(path);
  if (node && node.is_table())
    return node.as_table();
  return nullptr;
}

inline std::filesystem::path findDataFile(const std::string &subdir,
                                          const std::string &name,
                                          const std::string &config_path) {
  if (name.empty())
    return {};

  std::string filename = name + ".toml";
  const char *env_dir = nullptr;
  if (subdir == "themes")
    env_dir = std::getenv("WLAWNCH_THEMES_DIR");
  else if (subdir == "presets")
    env_dir = std::getenv("WLAWNCH_PRESETS_DIR");

  if (env_dir) {
    auto candidate = std::filesystem::path(env_dir) / filename;
    if (std::filesystem::exists(candidate))
      return candidate;
    Wlawnch::Logger::log(
        "Config", Wlawnch::Logger::LogLevel::WARNING,
        "File '" + filename + "' not found in env dir (" + env_dir +
            "). Falling back to default paths.");
  }

  for (const auto &dir : Wlawnch::Fs::get_data_dirs()) {
    auto candidate = std::filesystem::path(dir) / "wlawnch" / subdir / filename;
    if (std::filesystem::exists(candidate))
      return candidate;
  }

  auto candidate =
      std::filesystem::path(config_path).parent_path() / subdir / filename;
  if (std::filesystem::exists(candidate))
    return candidate;

  return {};
}

} // namespace Wlawnch::Config::TomlHelpers

namespace Wlawnch::Config::Detail {
void apply_window_and_input(const toml::table &root, UiConfig &config);
void apply_widgets(const toml::table &root, UiConfig &config);
} // namespace Wlawnch::Config::Detail
