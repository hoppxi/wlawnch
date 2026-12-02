#include "handler.hpp"
#include "../config/validator.hpp"
#include "../helpers/fs.hpp"
#include "../ipc/client.hpp"
#include "../ipc/server.hpp"
#include "parser.hpp"

#include <filesystem>
#include <iostream>
#include <toml++/toml.hpp>

namespace Wlawnch::CLI {

HandleResult Handler::handle_cli(int argc, char **argv, Options &options,
                                 std::unique_ptr<IPC::Server> &out_server) {
  ParseStatus status = Parser::parse(argc, argv, options, true);
  if (status == ParseStatus::ExitSuccess)
    return HandleResult::ExitSuccess;
  if (status == ParseStatus::ExitFailure)
    return HandleResult::ExitFailure;

  if (options.validate_config) {
    std::string path_to_validate;
    if (options.validate_path.has_value() && !options.validate_path->empty()) {
      path_to_validate = *options.validate_path;
    } else if (options.config_path.has_value()) {
      path_to_validate = *options.config_path;
    } else {
      path_to_validate =
          (Wlawnch::Fs::get_config_home() / "wlawnch" / "config.toml").string();
    }

    std::cout << "[Config Validation: " << path_to_validate << "]\n";

    std::error_code ec;
    if (!std::filesystem::exists(path_to_validate, ec) ||
        !std::filesystem::is_regular_file(path_to_validate, ec)) {
      std::cerr << "  \033[31m\u274C Error:\033[0m Config file not found or "
                   "not readable: "
                << path_to_validate << "\n";
      return HandleResult::ExitFailure;
    }

    try {
      auto tbl = toml::parse_file(path_to_validate);
      auto val_res = Wlawnch::Config::Validator::validateConfig(tbl, false);

      if (val_res.success && val_res.warnings.empty()) {
        std::cout << "  \033[32m\u2705 Config is valid!\033[0m\n";
        return HandleResult::ExitSuccess;
      }

      if (!val_res.errors.empty()) {
        std::cerr << "  \033[31m\u274C Found " << val_res.errors.size()
                  << " error(s):\033[0m\n";
        for (const auto &err : val_res.errors) {
          std::cerr << "    - " << err << "\n";
        }
      }
      if (!val_res.warnings.empty()) {
        std::cerr << "  \033[33m\u26A0\uFE0F Found " << val_res.warnings.size()
                  << " warning(s):\033[0m\n";
        for (const auto &warn : val_res.warnings) {
          std::cerr << "    - " << warn << "\n";
        }
      }
      return val_res.success ? HandleResult::ExitSuccess
                             : HandleResult::ExitFailure;
    } catch (const toml::parse_error &e) {
      std::cerr << "  \033[31m\u274C Parse Error:\033[0m " << e.what() << "\n";
      return HandleResult::ExitFailure;
    }
  }

  out_server = std::make_unique<IPC::Server>();
  bool input_lock = out_server->try_lock();

  if (!input_lock) {
    if (options.kill) {
      IPC::Client ipc_client;
      if (ipc_client.send_kill()) {
        std::cout << "Wlawnch instance killed." << std::endl;
        return HandleResult::ExitSuccess;
      }
      std::cerr << "Failed to kill Wlawnch instance." << std::endl;
      return HandleResult::ExitFailure;
    }

    std::cerr << "Wlawnch is already running." << std::endl;
    return HandleResult::ExitSuccess;
  }

  if (options.kill) {
    std::cout << "No Wlawnch instance found running." << std::endl;
    return HandleResult::ExitSuccess;
  }

  return HandleResult::Continue;
}

} // namespace Wlawnch::CLI
