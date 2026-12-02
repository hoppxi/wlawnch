#pragma once

#include <string>
#include <utility>
#include <vector>

namespace Wlawnch::Config {

struct LaunchPolicy {
  std::string terminal = "auto";
  std::string terminal_flag = "-e";
  std::vector<std::string> wrapper;
};

struct RoutingPolicy {
  std::vector<std::string> default_modules;
  std::vector<std::string> forced_modules;
  // sorted longest-trigger-first at load time.
  std::vector<std::pair<std::string, std::string>> triggers;
};

struct ModifierRule {
  std::string trigger;
  std::string expanded;
  std::string type = "abbr"; // "abbr" or "alias"
  std::vector<std::string> scopes = {"*"};
};

struct ClientPolicy {
  LaunchPolicy launch;
  RoutingPolicy routing;
  std::vector<ModifierRule> modifiers;
};

} // namespace Wlawnch::Config
