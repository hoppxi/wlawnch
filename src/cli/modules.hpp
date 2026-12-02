#pragma once

namespace CLI {
class App;
}

namespace Wlawnch::CLI {

struct CommandOutcome {
  bool executed = false;
  int exit_code = 0;
};

void register_modules_cli(::CLI::App &app, CommandOutcome &outcome,
                          bool execute_callbacks = true);

} // namespace Wlawnch::CLI
