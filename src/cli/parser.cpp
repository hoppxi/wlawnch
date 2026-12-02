#include "parser.hpp"
#include "modules.hpp"
#include "themes.hpp"

#include <CLI/CLI.hpp>
#include <iostream>
#include <lawnch/lawnch.h>
#include <string>
#include <vector>

namespace Wlawnch::CLI {

#ifndef WLAWNCH_VERSION
#define WLAWNCH_VERSION "0.1.0-alpha"
#endif

std::string Parser::version_string() {
  return std::string("wlawnch v") + WLAWNCH_VERSION + " (liblawnch v" +
         lawnch_version_string() + ", module ABI v" +
         std::to_string(lawnch_module_api_version()) + ")";
}

ParseStatus Parser::parse(int argc, char **argv, Options &out_options,
                          bool execute_subcommands) {
  out_options = Options{};

  ::CLI::App app{"Wayland application launcher GUI powered by liblawnch",
                 "wlawnch"};
  app.set_version_flag("-v,--version", version_string(),
                       "Show version information");
  app.set_help_all_flag("--help-all", "Expand help for all subcommands");
  app.footer(
      "Environment Variables:\n"
      "  WLAWNCH_THEMES_DIR   Override directory to search for themes\n"
      "  WLAWNCH_PRESETS_DIR  Override directory to search for presets\n"
      "  LAWNCH_MODULE_PATH   Colon-separated module search directories\n\n"
      "Examples:\n"
      "  wlawnch --validate-config ./config/config.toml\n"
      "  wlawnch -c ~/.config/wlawnch/config.toml --verbose\n"
      "  wlawnch modules list --enabled\n"
      "  wlawnch themes switch gruvbox --theme\n");

  std::string config_path;
  auto *cfg_opt = app.add_option("-c,--config", config_path,
                                 "Custom configuration TOML file path")
                      ->type_name("PATH")
                      ->group("Configuration");

  std::string merge_path;
  auto *merge_opt =
      app.add_option("-m,--merge-config", merge_path,
                     "Additional TOML file merged over primary config")
          ->type_name("PATH")
          ->group("Configuration");

  std::string validate_target;
  auto *validate_opt =
      app.add_option("--validate-config", validate_target,
                     "Validate config TOML (defaults to -c/--config or XDG "
                     "config.toml)")
          ->expected(0, 1)
          ->default_str("")
          ->type_name("[PATH]")
          ->group("Configuration");

  app.add_flag("--kill", out_options.kill, "Stop the running wlawnch instance")
      ->group("Runtime");
  app.add_flag("--verbose", out_options.verbose,
               "Enable verbose debug and info logging")
      ->group("Logging");
  app.add_flag("-l,--print-logs", out_options.print_logs,
               "Print logs to stdout instead of log file")
      ->group("Logging");

  CommandOutcome outcome;
  register_modules_cli(app, outcome, execute_subcommands);
  register_themes_cli(app, outcome, execute_subcommands);

  std::string validate_sub_path;
  auto *validate_cmd =
      app.add_subcommand("validate", "Validate a configuration TOML file");
  validate_cmd->add_option("path", validate_sub_path,
                           "Path to config TOML (defaults to XDG config)");
  validate_cmd->callback([&]() {
    out_options.validate_config = true;
    if (!validate_sub_path.empty())
      out_options.validate_path = validate_sub_path;
  });

  auto *help_cmd = app.add_subcommand("help", "Show this help message");
  help_cmd->callback([&]() {
    std::cout << app.help() << std::endl;
    outcome.executed = true;
    outcome.exit_code = 0;
  });

  try {
    app.parse(argc, argv);
  } catch (const ::CLI::CallForHelp &e) {
    app.exit(e);
    return ParseStatus::ExitSuccess;
  } catch (const ::CLI::CallForAllHelp &e) {
    app.exit(e);
    return ParseStatus::ExitSuccess;
  } catch (const ::CLI::CallForVersion &e) {
    app.exit(e);
    return ParseStatus::ExitSuccess;
  } catch (const ::CLI::ParseError &e) {
    app.exit(e);
    return ParseStatus::ExitFailure;
  }

  if (outcome.executed) {
    return outcome.exit_code == 0 ? ParseStatus::ExitSuccess
                                  : ParseStatus::ExitFailure;
  }

  if (cfg_opt->count() > 0 && !config_path.empty())
    out_options.config_path = config_path;
  if (merge_opt->count() > 0 && !merge_path.empty())
    out_options.merge_config_path = merge_path;

  if (validate_opt->count() > 0) {
    out_options.validate_config = true;
    if (!validate_target.empty() && validate_target != "true") {
      out_options.validate_path = validate_target;
    }
  }

  return ParseStatus::Launch;
}

ParseStatus Parser::parse(const std::vector<std::string> &args,
                          Options &out_options, bool execute_subcommands) {
  std::vector<std::string> storage;
  storage.reserve(args.size() + 1);
  storage.emplace_back("wlawnch");
  storage.insert(storage.end(), args.begin(), args.end());

  std::vector<char *> argv;
  argv.reserve(storage.size());
  for (auto &s : storage)
    argv.push_back(s.data());

  return parse(static_cast<int>(argv.size()), argv.data(), out_options,
               execute_subcommands);
}

} // namespace Wlawnch::CLI
