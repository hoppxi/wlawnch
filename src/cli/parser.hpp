#pragma once

#include <optional>
#include <string>
#include <vector>

namespace Wlawnch::CLI {

enum class ParseStatus { Launch, ExitSuccess, ExitFailure };

struct Options {
  bool kill = false;
  bool verbose = false;
  bool print_logs = false;
  std::optional<std::string> config_path;
  std::optional<std::string> merge_config_path;
  bool validate_config = false;
  std::optional<std::string> validate_path;
};

class Parser {
public:
  static ParseStatus parse(int argc, char **argv, Options &out_options,
                           bool execute_subcommands = true);
  static ParseStatus parse(const std::vector<std::string> &args,
                           Options &out_options,
                           bool execute_subcommands = true);
  static std::string version_string();
};

} // namespace Wlawnch::CLI
