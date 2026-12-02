#include "validator.hpp"
#include "color.hpp"
#include "validator_keys.hpp"
#include <regex>

namespace Wlawnch::Config::Validator {

namespace {

bool isValidHexColor(const std::string &value) {
  if (value.empty() || value[0] != '#')
    return false;
  if (value.length() != 4 && value.length() != 5 && value.length() != 7 &&
      value.length() != 9)
    return false;

  for (size_t i = 1; i < value.length(); i++) {
    char c = value[i];
    if (!((c >= '0' && c <= '9') || (c >= 'a' && c <= 'f') ||
          (c >= 'A' && c <= 'F')))
      return false;
  }
  return true;
}

bool isValidThemeVar(const std::string &value) {
  if (value.length() < 2 || value[0] != '$')
    return false;
  for (size_t i = 1; i < value.length(); i++) {
    char c = value[i];
    if (!((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
          (c >= '0' && c <= '9') || c == '-' || c == '_'))
      return false;
  }
  return true;
}

bool isValidRgbaFormat(const std::string &value) {
  static const std::regex rgba_regex(
      R"(^rgba\(\s*\d+\s*,\s*\d+\s*,\s*\d+\s*,\s*[0-9]*\.?[0-9]+\s*\)$)");
  return std::regex_match(value, rgba_regex);
}

bool isValidRgbFormat(const std::string &value) {
  static const std::regex rgb_regex(
      R"(^rgb\(\s*\d+\s*,\s*\d+\s*,\s*\d+\s*\)$)");
  return std::regex_match(value, rgb_regex);
}

bool isValidColorFunction(const std::string &value) {
  if (!Wlawnch::Config::isColorFunction(value))
    return false;

  int depth = 0;
  for (char c : value) {
    if (c == '(')
      depth++;
    else if (c == ')')
      depth--;
    if (depth < 0)
      return false;
  }
  return depth == 0;
}

bool isValidColorFormat(const std::string &value) {
  if (value.empty())
    return false;
  if (value[0] == '$')
    return isValidThemeVar(value);
  if (value[0] == '#')
    return isValidHexColor(value);
  if (value.rfind("rgba(", 0) == 0)
    return isValidRgbaFormat(value);
  if (value.rfind("rgb(", 0) == 0)
    return isValidRgbFormat(value);
  return isValidColorFunction(value);
}

bool isValidPaddingFormat(const std::string &value) {
  static const std::regex pad_regex(R"(^\s*\d+(?:\s+\d+){0,3}\s*$)");
  return std::regex_match(value, pad_regex);
}

bool isValidAlignValue(const std::string &value) {
  return value == "left" || value == "center" || value == "right" ||
         value == "fill";
}

bool isValidScrollValue(const std::string &value) {
  return value == "follow" || value == "fixed";
}

bool isValidKeyboardValue(const std::string &value) {
  return value == "exclusive" || value == "on-demand" || value == "none";
}

bool isValidFontWeight(const std::string &value) {
  if (value == "thin" || value == "light" || value == "normal" ||
      value == "medium" || value == "bold" || value == "black")
    return true;

  try {
    int w = std::stoi(value);
    return w >= 1 && w <= 999;
  } catch (...) {
    return false;
  }
}

bool isValidPromptSide(const std::string &value) {
  return value == "left" || value == "right";
}

void validateNode(const toml::node &node, const std::string &current_path,
                  ValidationResult &res) {
  if (current_path == "modifier") {
    if (!node.is_array()) {
      res.errors.push_back("Property 'modifier' must be an array of tables "
                           "(e.g., [[modifier]])");
    } else {
      for (const auto &el : *node.as_array()) {
        if (!el.is_table()) {
          res.errors.push_back("Elements of 'modifier' array must be tables");
        } else {
          for (auto &[k, v] : *el.as_table()) {
            validateNode(v, current_path + "." + std::string(k.str()), res);
          }
        }
      }
    }
    return;
  }

  if (node.is_table()) {
    for (auto &[k, v] : *node.as_table()) {
      std::string next_path = current_path.empty()
                                  ? std::string(k.str())
                                  : current_path + "." + std::string(k.str());

      if (next_path.rfind("keybindings.", 0) == 0) {
        if (!v.is_string()) {
          res.errors.push_back("Keybinding '" + next_path +
                               "' must be a string");
        }
        continue;
      }

      if (next_path == "routing.triggers") {
        if (!v.is_table()) {
          res.errors.push_back("Property 'routing.triggers' must be a table");
        } else {
          validateNode(v, next_path, res);
        }
        continue;
      }

      if (next_path.rfind("routing.triggers.", 0) == 0) {
        if (!v.is_string()) {
          res.errors.push_back("Routing trigger '" + next_path +
                               "' must map to a module ID string");
        }
        continue;
      }

      if (next_path == "module" || next_path.rfind("module.", 0) == 0) {
        continue;
      }

      if (VALID_CONFIG_KEYS.find(next_path) == VALID_CONFIG_KEYS.end()) {
        bool has_valid_children = false;
        std::string prefix = next_path + ".";
        for (const auto &valid_key : VALID_CONFIG_KEYS) {
          if (valid_key.rfind(prefix, 0) == 0) {
            has_valid_children = true;
            break;
          }
        }
        if (!has_valid_children) {
          res.errors.push_back("Unknown configuration key: " + next_path);
        }
      }

      validateNode(v, next_path, res);
    }
    return;
  }

  if (current_path == "window.anchor") {
    if (!node.is_array()) {
      res.errors.push_back("'" + current_path +
                           "' must be an array of strings");
    } else {
      std::set<std::string> seen;
      for (const auto &el : *node.as_array()) {
        if (!el.is_string()) {
          res.errors.push_back("'" + current_path +
                               "' elements must be strings");
        } else {
          std::string val = el.as_string()->get();
          if (val != "top" && val != "bottom" && val != "left" &&
              val != "right" && val != "center") {
            res.errors.push_back(
                "Invalid anchor value '" + val + "' in '" + current_path +
                "'. Valid anchors: top, bottom, left, right, center");
          }
          if (seen.count(val)) {
            res.errors.push_back("Duplicate anchor value '" + val + "' in '" +
                                 current_path + "'");
          }
          seen.insert(val);
        }
      }
    }
    return;
  }

  if (current_path.ends_with(".color") ||
      current_path.ends_with(".foreground") ||
      current_path.ends_with("background") ||
      current_path.ends_with(".thumb") || current_path.ends_with(".track")) {
    if (!node.is_string()) {
      res.errors.push_back("Color property '" + current_path +
                           "' must be a string");
    } else if (!isValidColorFormat(node.as_string()->get())) {
      res.errors.push_back(
          "Invalid color format for '" + current_path +
          "': " + node.as_string()->get() +
          ". Expected: #hex, $theme-var, rgb(), rgba(), or color function");
    }
    return;
  }

  if (current_path.ends_with(".padding") || current_path.ends_with(".margin")) {
    if (node.is_string()) {
      if (!isValidPaddingFormat(node.as_string()->get())) {
        res.errors.push_back("Invalid padding format for '" + current_path +
                             "': " + node.as_string()->get());
      }
    } else if (node.is_array()) {
      auto arr = node.as_array();
      if (arr->size() > 4) {
        res.errors.push_back("Padding array '" + current_path +
                             "' cannot have more than 4 elements");
      }
      if (arr->empty()) {
        res.errors.push_back("Padding array '" + current_path +
                             "' must have at least 1 element");
      }
      for (const auto &el : *arr) {
        if (!el.is_integer()) {
          res.errors.push_back("Padding array elements for '" + current_path +
                               "' must be integers");
        } else if (el.as_integer()->get() < 0) {
          res.warnings.push_back("Negative padding value in '" + current_path +
                                 "'");
        }
      }
    } else if (node.is_integer()) {
      if (node.as_integer()->get() < 0) {
        res.warnings.push_back("Negative padding value for '" + current_path +
                               "'");
      }
    } else {
      res.errors.push_back("Padding '" + current_path +
                           "' must be an integer, string, or array");
    }
    return;
  }

  if (current_path.ends_with(".enable") || current_path.ends_with("reverse") ||
      current_path.ends_with("show-help") ||
      current_path.ends_with("exclusive") ||
      current_path.ends_with("ignore-exclusive") ||
      current_path.ends_with("visible") || current_path.ends_with("uwsm") ||
      current_path.ends_with("history") ||
      current_path.ends_with("terminal-exec") ||
      current_path.ends_with("fallback") || current_path.ends_with("comment") ||
      current_path.ends_with("highlight")) {
    if (!node.is_boolean()) {
      res.errors.push_back("Property '" + current_path + "' must be a boolean");
    }
    return;
  }

  if (current_path.ends_with(".size") || current_path.ends_with(".width") ||
      current_path.ends_with(".height") || current_path.ends_with(".radius") ||
      current_path.ends_with(".limit") || current_path.ends_with(".gap") ||
      current_path.ends_with("preview-image-size") ||
      current_path.ends_with("max-size") ||
      current_path.ends_with("preview-ratio") ||
      current_path.ends_with(".column") || current_path.ends_with(".v") ||
      current_path.ends_with(".h")) {
    if (current_path.ends_with(".gap") && node.is_table())
      return;
    if (!node.is_integer() && !node.is_floating_point()) {
      res.errors.push_back("Property '" + current_path + "' must be a number");
    } else {
      double val = node.is_integer()
                       ? static_cast<double>(node.as_integer()->get())
                       : node.as_floating_point()->get();
      if ((current_path.ends_with(".size") ||
           current_path.ends_with(".radius") ||
           current_path.ends_with("preview-image-size")) &&
          val < 0) {
        res.errors.push_back("Property '" + current_path +
                             "' must be non-negative");
      }
      if (current_path.ends_with("preview-ratio") && (val < 0 || val > 100)) {
        res.errors.push_back("Property '" + current_path +
                             "' must be between 0 and 100");
      }
    }
    return;
  }

  if (current_path.ends_with(".align")) {
    if (!node.is_string())
      res.errors.push_back("Property '" + current_path + "' must be a string");
    else if (!isValidAlignValue(node.as_string()->get()))
      res.errors.push_back("Invalid align value '" + node.as_string()->get() +
                           "' for '" + current_path + "'");
    return;
  }

  if (current_path == "widget.results.scroll") {
    if (!node.is_string())
      res.errors.push_back("Property '" + current_path + "' must be a string");
    else if (!isValidScrollValue(node.as_string()->get()))
      res.errors.push_back("Invalid scroll value '" + node.as_string()->get() +
                           "' for '" + current_path +
                           "'. Valid: follow, fixed");
    return;
  }

  if (current_path == "modifier.scope") {
    if (!node.is_array()) {
      res.errors.push_back("Property '" + current_path +
                           "' must be an array of strings");
    } else {
      for (const auto &el : *node.as_array()) {
        if (!el.is_string())
          res.errors.push_back("Array elements in '" + current_path +
                               "' must be strings");
      }
    }
    return;
  }

  if (current_path == "modifier.type") {
    if (!node.is_string()) {
      res.errors.push_back("Property '" + current_path + "' must be a string");
    } else {
      std::string val = node.as_string()->get();
      if (val != "abbr" && val != "alias")
        res.errors.push_back("Invalid modifier type '" + val +
                             "'. Valid: abbr, alias");
    }
    return;
  }

  if (current_path == "window.keyboard") {
    if (!node.is_string())
      res.errors.push_back("Property '" + current_path + "' must be a string");
    else if (!isValidKeyboardValue(node.as_string()->get()))
      res.errors.push_back("Invalid keyboard value '" +
                           node.as_string()->get() + "' for '" + current_path +
                           "'. Valid: exclusive, on-demand, none");
    return;
  }

  if (current_path.ends_with(".font.weight") ||
      current_path == "window.font.weight") {
    if (!node.is_string())
      res.errors.push_back("Property '" + current_path + "' must be a string");
    else if (!isValidFontWeight(node.as_string()->get()))
      res.errors.push_back("Invalid font weight '" + node.as_string()->get() +
                           "' for '" + current_path + "'");
    return;
  }

  if (current_path == "widget.input.prompt.side") {
    if (!node.is_string())
      res.errors.push_back("Property '" + current_path + "' must be a string");
    else if (!isValidPromptSide(node.as_string()->get()))
      res.errors.push_back("Invalid prompt side '" + node.as_string()->get() +
                           "' for '" + current_path + "'. Valid: left, right");
    return;
  }

  if (current_path.ends_with(".text") || current_path.ends_with(".family") ||
      current_path.ends_with(".format") ||
      current_path.ends_with(".separator") ||
      current_path.ends_with(".terminal") ||
      current_path.ends_with(".terminal-flag") ||
      current_path.ends_with(".locale") || current_path.ends_with(".theme") ||
      current_path.ends_with(".preset") || current_path == "modifier.trigger" ||
      current_path == "modifier.expanded" ||
      current_path.ends_with(".wrapper") ||
      current_path.ends_with(".inherit") ||
      current_path.ends_with("preview-side") ||
      current_path.ends_with(".direction") || current_path.ends_with(".side") ||
      current_path.ends_with("icon-theme") || current_path.ends_with(".path")) {
    if (!node.is_string())
      res.errors.push_back("Property '" + current_path + "' must be a string");
    return;
  }

  if (current_path.ends_with(".order") || current_path.ends_with(".dirs") ||
      current_path == "routing.default-modules" ||
      current_path == "routing.forced-modules") {
    if (!node.is_array()) {
      res.errors.push_back("Property '" + current_path + "' must be an array");
    } else {
      for (const auto &el : *node.as_array()) {
        if (!el.is_string())
          res.errors.push_back("Array elements in '" + current_path +
                               "' must be strings");
      }
    }
    return;
  }
}

} // namespace

ValidationResult validateConfig(const toml::table &root, bool is_preset) {
  (void)is_preset;
  ValidationResult res{true, {}, {}};
  validateNode(root, "", res);
  res.success = res.errors.empty();
  return res;
}

ValidationResult validateTheme(const toml::table &root) {
  ValidationResult res{true, {}, {}};

  for (auto &[k, v] : root) {
    if (k.str() != "meta" && k.str() != "colors") {
      res.errors.push_back("Unknown root key in theme: " +
                           std::string(k.str()));
    }
  }

  if (!root.contains("colors") || !root["colors"].is_table()) {
    res.errors.push_back("Theme is missing the [colors] table");
    res.success = false;
    return res;
  }

  const auto &colors = *root["colors"].as_table();

  for (const auto &req_key : REQUIRED_THEME_KEYS) {
    if (!colors.contains(req_key)) {
      res.warnings.push_back("Theme lacks recommended color key: " + req_key);
    }
  }

  for (auto &[k, v] : colors) {
    std::string key_str = std::string(k.str());
    if (REQUIRED_THEME_KEYS.find(key_str) == REQUIRED_THEME_KEYS.end()) {
      res.warnings.push_back("Theme has unknown color key: " + key_str);
    }

    if (!v.is_string()) {
      res.errors.push_back("Color '" + key_str + "' must be a string");
    } else if (!isValidColorFormat(v.as_string()->get())) {
      res.errors.push_back("Invalid color format for '" + key_str +
                           "': " + v.as_string()->get());
    }
  }

  res.success = res.errors.empty();
  return res;
}

} // namespace Wlawnch::Config::Validator
