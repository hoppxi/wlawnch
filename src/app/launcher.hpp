#pragma once

#include "../config/policy.hpp"

#include <functional>
#include <lawnch/lawnch.h>
#include <string>

namespace Wlawnch::App {

enum class CustomOutcome { Done, KeepOpen, Unhandled };

struct CustomCallbacks {
  std::function<void(const std::string &query)> on_requery;
  std::function<void(const std::string &module_id)> on_switch_module;
};

class Launcher {
public:
  static std::string detect_terminal();

  static bool spawn_exec(const LawnchAction &action,
                         const Wlawnch::Config::LaunchPolicy &policy,
                         std::string &out_error);

  [[noreturn]] static void
  run_replace(const LawnchAction &action,
              const Wlawnch::Config::LaunchPolicy &policy);

  static bool copy_to_clipboard(const std::string &text);

  static CustomOutcome dispatch_custom(const std::string &kind,
                                       const std::string &payload,
                                       const CustomCallbacks &callbacks);
};

} // namespace Wlawnch::App
