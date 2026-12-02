#pragma once

#include <string>
#include <toml++/toml.hpp>
#include <vector>

namespace Wlawnch::Config::Validator {

struct ValidationResult {
  bool success = true;
  std::vector<std::string> errors;
  std::vector<std::string> warnings;
};

ValidationResult validateConfig(const toml::table &root,
                                bool is_preset = false);
ValidationResult validateTheme(const toml::table &root);

} // namespace Wlawnch::Config::Validator
