#pragma once

#include "../config/policy.hpp"

#include <string>
#include <vector>

namespace Wlawnch::Core::Window::Input {

class ModifierEngine {
public:
  void set_rules(std::vector<Wlawnch::Config::ModifierRule> rules);
  void clear();

  std::string expand_abbr(const std::string &word,
                          const std::string &scope) const;
  std::string expand_alias(const std::string &text,
                           const std::string &scope) const;

private:
  std::vector<Wlawnch::Config::ModifierRule> rules_;
};

} // namespace Wlawnch::Core::Window::Input
