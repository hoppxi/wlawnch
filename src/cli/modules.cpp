#include "modules.hpp"
#include "../helpers/fs.hpp"

#include <CLI/CLI.hpp>
#include <filesystem>
#include <functional>
#include <iostream>
#include <lawnch/lawnch.hpp>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace fs = std::filesystem;

namespace Wlawnch::CLI {

namespace {

lawnch::Context create_context(bool verbose) {
  std::string log_path;
  if (!verbose) {
    std::string cache_home = lawnch::cache_home();
    fs::path base =
        cache_home.empty() ? fs::path("/tmp") : fs::path(cache_home);
    fs::path log_dir = base / "wlawnch";
    std::error_code ec;
    fs::create_directories(log_dir, ec);
    log_path = (log_dir / "wlawnch-modules.log").string();
  }
  lawnch::set_logging(log_path, verbose, verbose);

  lawnch::Config cfg;
  cfg.client_id = "wlawnch";
  cfg.resolve_icons = false;
  cfg.enable_history = false;
  cfg.enable_pins = false;
  return lawnch::Context(cfg);
}

std::optional<LawnchModuleInfo> find_module(const lawnch::ModuleInfoSet &set,
                                            const std::string &id) {
  for (const auto &m : set) {
    if (m.id && id == m.id)
      return m;
  }
  return std::nullopt;
}

const char *install_outcome_str(LawnchInstallOutcome outcome) {
  switch (outcome) {
  case LAWNCH_INSTALL_NONE:
    return "Unchanged";
  case LAWNCH_INSTALL_INSTALLED:
    return "Installed";
  case LAWNCH_INSTALL_UPDATED:
    return "Updated";
  case LAWNCH_INSTALL_DOWNGRADED:
    return "Downgraded";
  }
  return "Installed";
}

struct InstallOpts {
  std::string so_path;
  std::string install_dir;
  bool overwrite = false;
  bool no_link_verify = false;
  bool load_after = false;
  bool rollback_on_fail = false;
  bool strict_metadata = false;
};

struct UninstallOpts {
  std::string id;
  std::string install_dir;
  bool purge_state = false;
};

struct ListOpts {
  bool only_enabled = false;
  bool only_disabled = false;
  bool only_loaded = false;
  std::string filter;
};

struct SetConfigOpts {
  std::string id;
  std::string key;
  std::vector<std::string> values;
};

struct GetConfigOpts {
  std::string id;
  std::string key;
};

int run_action(CommandOutcome &outcome, bool execute_callbacks,
               const std::function<int()> &fn) {
  outcome.executed = true;
  if (!execute_callbacks) {
    outcome.exit_code = 0;
    return 0;
  }
  try {
    outcome.exit_code = fn();
  } catch (const std::exception &e) {
    std::cerr << "Error: " << e.what() << "\n";
    outcome.exit_code = 1;
  }
  return outcome.exit_code;
}

} // namespace

void register_modules_cli(::CLI::App &app, CommandOutcome &outcome,
                          bool execute_callbacks) {
  auto verbose = std::make_shared<bool>(false);

  auto *mod_app =
      app.add_subcommand("modules", "Manage liblawnch modules for wlawnch");
  mod_app->require_subcommand(1);
  mod_app->add_flag("--verbose", *verbose,
                    "Print debug and info logs to stderr");

  // list
  auto list_opts = std::make_shared<ListOpts>();
  auto *list_cmd = mod_app->add_subcommand("list", "List discovered modules");
  list_cmd->add_flag("--enabled", list_opts->only_enabled,
                     "Show only enabled modules");
  list_cmd->add_flag("--disabled", list_opts->only_disabled,
                     "Show only disabled modules");
  list_cmd->add_flag("--loaded", list_opts->only_loaded,
                     "Show only currently loaded modules");
  list_cmd->add_option("filter", list_opts->filter,
                       "Optional substring filter on module ID");
  list_cmd->callback([&outcome, execute_callbacks, verbose, list_opts]() {
    run_action(outcome, execute_callbacks, [&]() {
      lawnch::Context ctx = create_context(*verbose);
      auto modules = ctx.get_modules();
      std::vector<const LawnchModuleInfo *> matching;
      for (const auto &m : modules) {
        if (list_opts->only_enabled && !m.enabled)
          continue;
        if (list_opts->only_disabled && m.enabled)
          continue;
        if (list_opts->only_loaded && !m.loaded)
          continue;
        if (!list_opts->filter.empty()) {
          std::string id_str = m.id ? m.id : "";
          if (id_str.find(list_opts->filter) == std::string::npos)
            continue;
        }
        matching.push_back(&m);
      }

      if (matching.empty()) {
        std::cout << "No modules found.\n";
        return 0;
      }

      std::cout << "Modules (" << matching.size() << "):\n";
      for (const auto *m : matching) {
        std::cout << "  " << (m->enabled ? "[enabled] " : "[disabled]") << " "
                  << (m->id ? m->id : "");
        if (m->version && *m->version)
          std::cout << " v" << m->version;
        if (!m->abi_compatible)
          std::cout << " (ABI mismatch)";
        if (m->description && *m->description)
          std::cout << " — " << m->description;
        std::cout << "\n";
      }
      return 0;
    });
  });

  // info
  auto info_id = std::make_shared<std::string>();
  auto *info_cmd =
      mod_app->add_subcommand("info", "Show detailed metadata for a module");
  info_cmd->add_option("id", *info_id, "Module ID")->required();
  info_cmd->callback([&outcome, execute_callbacks, verbose, info_id]() {
    run_action(outcome, execute_callbacks, [&]() {
      lawnch::Context ctx = create_context(*verbose);
      auto set = ctx.get_modules();
      auto rec = find_module(set, *info_id);
      if (!rec) {
        std::cerr << "Error: Module '" << *info_id << "' not found.\n";
        return 1;
      }
      auto field = [](const char *s) -> std::string {
        return (s && *s) ? std::string(s) : "-";
      };
      std::cout << "ID:          " << field(rec->id) << "\n"
                << "Name:        " << field(rec->name) << "\n"
                << "Status:      " << (rec->enabled ? "enabled" : "disabled")
                << (rec->loaded ? ", loaded" : "") << "\n"
                << "Version:     " << field(rec->version) << "\n"
                << "Author:      " << field(rec->author) << "\n"
                << "Description: " << field(rec->description) << "\n"
                << "URL:         " << field(rec->url) << "\n"
                << "API Version: " << rec->api_version
                << (rec->abi_compatible ? " (compatible)" : " (incompatible)")
                << "\n"
                << "Library:     " << field(rec->so_path) << "\n";
      return 0;
    });
  });

  // install
  auto inst_opts = std::make_shared<InstallOpts>();
  auto *install_cmd = mod_app->add_subcommand(
      "install", "Verify and install a precompiled .so module");
  install_cmd
      ->add_option("file", inst_opts->so_path, "Path to module .so library")
      ->required();
  install_cmd->add_option("--install-dir", inst_opts->install_dir,
                          "Target module installation directory");
  install_cmd->add_flag("--overwrite", inst_opts->overwrite,
                        "Overwrite if the same version already exists");
  install_cmd->add_flag("--load-after", inst_opts->load_after,
                        "Verify module initialization after installation");
  install_cmd->add_flag("--rollback-on-fail", inst_opts->rollback_on_fail,
                        "Revert installed file if --load-after fails");
  install_cmd->add_flag("--strict-metadata", inst_opts->strict_metadata,
                        "Reject non-version metadata changes on update");
  install_cmd->add_flag("--no-link-verify", inst_opts->no_link_verify,
                        "Skip isolated dlopen verification");
  install_cmd->callback([&outcome, execute_callbacks, verbose, inst_opts]() {
    run_action(outcome, execute_callbacks, [&]() {
      lawnch::Context ctx = create_context(*verbose);
      uint32_t flags = LAWNCH_INSTALL_DEFAULT;
      if (inst_opts->overwrite)
        flags |= LAWNCH_INSTALL_OVERWRITE;
      if (inst_opts->no_link_verify)
        flags |= LAWNCH_INSTALL_NO_LINK_VERIFY;
      if (inst_opts->load_after)
        flags |= LAWNCH_INSTALL_LOAD_AFTER;
      if (inst_opts->rollback_on_fail)
        flags |= LAWNCH_INSTALL_ROLLBACK_ON_FAIL;
      if (inst_opts->strict_metadata)
        flags |= LAWNCH_INSTALL_STRICT_METADATA;

      auto rep =
          ctx.module_install(inst_opts->so_path, inst_opts->install_dir, flags);
      std::cout << install_outcome_str(rep.outcome()) << " module '"
                << rep.module_id() << "' v" << rep.new_version() << " -> "
                << rep.installed_path() << "\n";
      if (!rep.previous_version().empty()) {
        std::cout << "Previous version: " << rep.previous_version() << "\n";
      }
      if (!rep.warning().empty()) {
        std::cout << "Warning: " << rep.warning() << "\n";
      }
      return 0;
    });
  });

  // uninstall
  auto uninst_opts = std::make_shared<UninstallOpts>();
  auto *uninstall_cmd =
      mod_app->add_subcommand("uninstall", "Uninstall a module");
  uninstall_cmd->add_option("id", uninst_opts->id, "Module ID")->required();
  uninstall_cmd->add_option("--install-dir", uninst_opts->install_dir,
                            "Directory to remove the module from");
  uninstall_cmd->add_flag(
      "--purge-state", uninst_opts->purge_state,
      "Also remove persisted state entries for this module");
  uninstall_cmd->callback(
      [&outcome, execute_callbacks, verbose, uninst_opts]() {
        run_action(outcome, execute_callbacks, [&]() {
          lawnch::Context ctx = create_context(*verbose);
          ctx.module_uninstall(uninst_opts->id, uninst_opts->install_dir,
                               uninst_opts->purge_state);
          std::cout << "Module '" << uninst_opts->id << "' uninstalled.\n";
          return 0;
        });
      });

  // enable
  auto enable_id = std::make_shared<std::string>();
  auto *enable_cmd =
      mod_app->add_subcommand("enable", "Enable a module for wlawnch");
  enable_cmd->add_option("id", *enable_id, "Module ID")->required();
  enable_cmd->callback([&outcome, execute_callbacks, verbose, enable_id]() {
    run_action(outcome, execute_callbacks, [&]() {
      lawnch::Context ctx = create_context(*verbose);
      ctx.module_enable(*enable_id);
      std::cout << "Module '" << *enable_id << "' enabled.\n";
      return 0;
    });
  });

  // disable
  auto disable_id = std::make_shared<std::string>();
  auto *disable_cmd =
      mod_app->add_subcommand("disable", "Disable a module for wlawnch");
  disable_cmd->add_option("id", *disable_id, "Module ID")->required();
  disable_cmd->callback([&outcome, execute_callbacks, verbose, disable_id]() {
    run_action(outcome, execute_callbacks, [&]() {
      lawnch::Context ctx = create_context(*verbose);
      ctx.module_disable(*disable_id);
      std::cout << "Module '" << *disable_id << "' disabled.\n";
      return 0;
    });
  });

  // set-config
  auto set_opts = std::make_shared<SetConfigOpts>();
  auto *set_cmd =
      mod_app->add_subcommand("set-config", "Set a module configuration value");
  set_cmd->add_option("id", set_opts->id, "Module ID")->required();
  set_cmd->add_option("key", set_opts->key, "Configuration key")->required();
  set_cmd->add_option("value", set_opts->values, "Configuration value")
      ->required()
      ->expected(-1);
  set_cmd->callback([&outcome, execute_callbacks, verbose, set_opts]() {
    run_action(outcome, execute_callbacks, [&]() {
      lawnch::Context ctx = create_context(*verbose);
      std::string joined;
      for (size_t i = 0; i < set_opts->values.size(); ++i) {
        if (i > 0)
          joined += ' ';
        joined += set_opts->values[i];
      }
      ctx.module_set_config(set_opts->id, set_opts->key, joined);
      return 0;
    });
  });

  // get-config
  auto get_opts = std::make_shared<GetConfigOpts>();
  auto *get_cmd = mod_app->add_subcommand("get-config",
                                          "Read a module configuration value");
  get_cmd->add_option("id", get_opts->id, "Module ID")->required();
  get_cmd->add_option("key", get_opts->key, "Configuration key")->required();
  get_cmd->callback([&outcome, execute_callbacks, verbose, get_opts]() {
    run_action(outcome, execute_callbacks, [&]() {
      lawnch::Context ctx = create_context(*verbose);
      auto v = ctx.module_get_config(get_opts->id, get_opts->key);
      if (v)
        std::cout << *v << "\n";
      return 0;
    });
  });

  // help subcommand for convenience
  auto *help_cmd = mod_app->add_subcommand("help", "Show help for modules");
  help_cmd->callback([mod_app, &outcome]() {
    std::cout << mod_app->help() << std::endl;
    outcome.executed = true;
    outcome.exit_code = 0;
  });
}

} // namespace Wlawnch::CLI
