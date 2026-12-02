#pragma once

#include "../ipc/server.hpp"
#include "parser.hpp"
#include <memory>

namespace Wlawnch::CLI {

enum class HandleResult { Continue, ExitSuccess, ExitFailure };

class Handler {
public:
  static HandleResult handle_cli(int argc, char **argv, Options &out_options,
                                 std::unique_ptr<IPC::Server> &out_server);
};

} // namespace Wlawnch::CLI
