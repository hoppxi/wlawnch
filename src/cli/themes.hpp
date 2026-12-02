#pragma once

namespace CLI {
class App;
}

namespace Wlawnch::CLI {

struct CommandOutcome;

void register_themes_cli(::CLI::App &app, CommandOutcome &outcome,
                         bool execute_callbacks = true);

} // namespace Wlawnch::CLI
