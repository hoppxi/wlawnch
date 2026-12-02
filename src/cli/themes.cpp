#include "themes.hpp"
#include "../config/validator.hpp"
#include "../helpers/fs.hpp"
#include "modules.hpp"

#include <CLI/CLI.hpp>
#include <filesystem>
#include <fstream>
#include <functional>
#include <iostream>
#include <memory>
#include <sstream>
#include <stdexcept>
#include <string>
#include <toml++/toml.hpp>

namespace Wlawnch::CLI {

namespace {

void list_toml_files(const std::string &subdir, const std::string &label) {
  std::cout << label << ":\n";
  bool found = false;

  std::filesystem::path user_dir =
      Wlawnch::Fs::get_data_home() / "wlawnch" / subdir;
  if (std::filesystem::exists(user_dir)) {
    for (const auto &entry : std::filesystem::directory_iterator(user_dir)) {
      if (entry.is_regular_file() && entry.path().extension() == ".toml") {
        std::string name = entry.path().stem().string();
        try {
          auto tbl = toml::parse_file(entry.path().string());
          if (auto *meta = tbl["meta"].as_table()) {
            if (auto n = (*meta)["name"].as_string()) {
              std::cout << "  - " << name << " (" << n->get() << ") [user]\n";
              found = true;
              continue;
            }
          }
        } catch (...) {
        }
        std::cout << "  - " << name << " [user]\n";
        found = true;
      }
    }
  }

  for (const auto &data_dir : Wlawnch::Fs::get_data_dirs()) {
    std::filesystem::path sys_dir =
        std::filesystem::path(data_dir) / "wlawnch" / subdir;
    if (std::filesystem::exists(sys_dir)) {
      for (const auto &entry : std::filesystem::directory_iterator(sys_dir)) {
        if (entry.is_regular_file() && entry.path().extension() == ".toml") {
          std::string name = entry.path().stem().string();
          try {
            auto tbl = toml::parse_file(entry.path().string());
            if (auto *meta = tbl["meta"].as_table()) {
              if (auto n = (*meta)["name"].as_string()) {
                std::cout << "  - " << name << " (" << n->get() << ")\n";
                found = true;
                continue;
              }
            }
          } catch (...) {
          }
          std::cout << "  - " << name << "\n";
          found = true;
        }
      }
    }
  }

  if (!found) {
    std::cout << "  (none found)\n";
  }
}

bool find_toml_file(const std::string &name, const std::string &subdir) {
  std::filesystem::path user_file =
      Wlawnch::Fs::get_data_home() / "wlawnch" / subdir / (name + ".toml");
  if (std::filesystem::exists(user_file))
    return true;

  for (const auto &dir : Wlawnch::Fs::get_data_dirs()) {
    std::filesystem::path p =
        std::filesystem::path(dir) / "wlawnch" / subdir / (name + ".toml");
    if (std::filesystem::exists(p))
      return true;
  }
  return false;
}

void update_toml_key(const std::string &table_path, const std::string &key,
                     const std::string &value) {
  std::filesystem::path config_path =
      Wlawnch::Fs::get_config_home() / "wlawnch" / "config.toml";

  if (!std::filesystem::exists(config_path)) {
    std::filesystem::create_directories(config_path.parent_path());
    std::ofstream out(config_path);
    out << "[" << table_path << "]\n" << key << " = \"" << value << "\"\n";
    return;
  }

  try {
    auto tbl = toml::parse_file(config_path.string());

    toml::table *target = &tbl;
    std::istringstream ss(table_path);
    std::string segment;
    while (std::getline(ss, segment, '.')) {
      if (!target->contains(segment)) {
        target->insert_or_assign(segment, toml::table{});
      }
      target = (*target)[segment].as_table();
    }

    target->insert_or_assign(key, value);

    std::ofstream out(config_path);
    out << tbl;
  } catch (const toml::parse_error &e) {
    throw std::runtime_error("Failed to parse config: " +
                             std::string(e.what()));
  }
}

void install_theme(const std::string &path_str) {
  std::filesystem::path src(path_str);
  if (!std::filesystem::exists(src))
    throw std::runtime_error("File not found: " + path_str);
  if (src.extension() != ".toml")
    throw std::runtime_error("Theme file must be .toml");

  try {
    auto tbl = toml::parse_file(src.string());
    if (!tbl.contains("colors"))
      throw std::runtime_error("Theme file missing [colors] table");
  } catch (const toml::parse_error &e) {
    throw std::runtime_error("Invalid TOML: " + std::string(e.what()));
  }

  std::filesystem::path dest_dir =
      Wlawnch::Fs::get_data_home() / "wlawnch" / "themes";
  std::filesystem::create_directories(dest_dir);
  std::filesystem::copy_file(src, dest_dir / src.filename(),
                             std::filesystem::copy_options::overwrite_existing);
  std::cout << "Installed theme: " << src.stem().string() << "\n";
}

void uninstall_theme(const std::string &name) {
  std::filesystem::path file =
      Wlawnch::Fs::get_data_home() / "wlawnch" / "themes" / (name + ".toml");
  if (std::filesystem::exists(file)) {
    std::filesystem::remove(file);
    std::cout << "Uninstalled theme: " << name << "\n";
  } else {
    std::cerr << "Theme '" << name
              << "' not found in user directory. System themes cannot be "
                 "uninstalled.\n";
  }
}

void switch_theme(const std::string &name) {
  if (!find_toml_file(name, "themes"))
    throw std::runtime_error("Theme '" + name + "' not found.");
  update_toml_key("appearance", "theme", name);
  std::cout << "Switched theme to: " << name << "\n";
}

void install_preset(const std::string &path_str) {
  std::filesystem::path src(path_str);
  if (!std::filesystem::exists(src))
    throw std::runtime_error("File not found: " + path_str);
  if (src.extension() != ".toml")
    throw std::runtime_error("Preset file must be .toml");

  try {
    auto _ = toml::parse_file(src.string());
  } catch (const toml::parse_error &e) {
    throw std::runtime_error("Invalid TOML: " + std::string(e.what()));
  }

  std::filesystem::path dest_dir =
      Wlawnch::Fs::get_data_home() / "wlawnch" / "presets";
  std::filesystem::create_directories(dest_dir);
  std::filesystem::copy_file(src, dest_dir / src.filename(),
                             std::filesystem::copy_options::overwrite_existing);
  std::cout << "Installed preset: " << src.stem().string() << "\n";
}

void uninstall_preset(const std::string &name) {
  std::filesystem::path file =
      Wlawnch::Fs::get_data_home() / "wlawnch" / "presets" / (name + ".toml");
  if (std::filesystem::exists(file)) {
    std::filesystem::remove(file);
    std::cout << "Uninstalled preset: " << name << "\n";
  } else {
    std::cerr << "Preset '" << name
              << "' not found in user directory. System presets cannot be "
                 "uninstalled.\n";
  }
}

void switch_preset(const std::string &name) {
  if (!find_toml_file(name, "presets"))
    throw std::runtime_error("Preset '" + name + "' not found.");
  update_toml_key("appearance", "preset", name);
  std::cout << "Switched preset to: " << name << "\n";
}

int current(bool is_theme, bool is_preset) {
  std::filesystem::path config_path =
      Wlawnch::Fs::get_config_home() / "wlawnch" / "config.toml";
  if (!std::filesystem::exists(config_path)) {
    std::cout << "Config file not found (" << config_path.string() << ").\n";
    return 1;
  }

  std::string theme = "gruvbox";
  std::string preset = "compact";

  try {
    auto tbl = toml::parse_file(config_path.string());
    if (auto *app = tbl["appearance"].as_table()) {
      if (auto t = (*app)["theme"].as_string())
        theme = t->get();
      if (auto p = (*app)["preset"].as_string())
        preset = p->get();
    }
  } catch (const toml::parse_error &e) {
    std::cerr << "Failed to parse config: " << e.what() << "\n";
    return 1;
  }

  if (!is_theme && !is_preset) {
    std::cout << "Theme:  " << theme << "\n"
              << "Preset: " << preset << "\n";
  } else {
    if (is_theme)
      std::cout << theme << "\n";
    if (is_preset)
      std::cout << preset << "\n";
  }
  return 0;
}

int validate_file(const std::string &path_str, bool is_theme) {
  std::filesystem::path src(path_str);
  if (!std::filesystem::exists(src))
    throw std::runtime_error("File not found: " + path_str);
  if (src.extension() != ".toml")
    throw std::runtime_error("File must be .toml");

  try {
    auto tbl = toml::parse_file(src.string());

    Wlawnch::Config::Validator::ValidationResult val_res;
    if (is_theme) {
      val_res = Wlawnch::Config::Validator::validateTheme(tbl);
      std::cout << "[Theme Validation: " << path_str << "]\n";
    } else {
      val_res = Wlawnch::Config::Validator::validateConfig(tbl, true);
      std::cout << "[Preset Validation: " << path_str << "]\n";
    }

    if (val_res.success && val_res.warnings.empty()) {
      std::cout << "  \033[32m\u2705 " << (is_theme ? "Theme" : "Preset")
                << " is valid!\033[0m\n";
      return 0;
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
    return val_res.success ? 0 : 1;
  } catch (const toml::parse_error &e) {
    throw std::runtime_error("Invalid TOML: " + std::string(e.what()));
  }
}

struct TargetFlags {
  bool is_theme = false;
  bool is_preset = false;
  std::string target;
};

void add_target_flags(::CLI::App *sub, TargetFlags &flags) {
  sub->add_flag("--theme", flags.is_theme, "Apply command to themes");
  sub->add_flag("--preset", flags.is_preset, "Apply command to presets");
}

int run_theme_action(CommandOutcome &outcome, bool execute_callbacks,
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

void register_themes_cli(::CLI::App &app, CommandOutcome &outcome,
                         bool execute_callbacks) {
  auto *themes_app =
      app.add_subcommand("themes", "Manage themes and layout presets");
  themes_app->require_subcommand(1);

  // current
  auto cur_flags = std::make_shared<TargetFlags>();
  auto *cur_cmd =
      themes_app->add_subcommand("current", "Show active theme and preset");
  add_target_flags(cur_cmd, *cur_flags);
  cur_cmd->callback([&outcome, execute_callbacks, cur_flags]() {
    run_theme_action(outcome, execute_callbacks, [&]() {
      return current(cur_flags->is_theme, cur_flags->is_preset);
    });
  });

  // list
  auto list_flags = std::make_shared<TargetFlags>();
  auto *list_cmd =
      themes_app->add_subcommand("list", "List installed themes and presets");
  add_target_flags(list_cmd, *list_flags);
  list_cmd->callback([&outcome, execute_callbacks, list_flags]() {
    run_theme_action(outcome, execute_callbacks, [&]() {
      if (!list_flags->is_theme && !list_flags->is_preset) {
        list_toml_files("themes", "Themes");
        list_toml_files("presets", "Presets");
      } else {
        if (list_flags->is_theme)
          list_toml_files("themes", "Themes");
        if (list_flags->is_preset)
          list_toml_files("presets", "Presets");
      }
      return 0;
    });
  });

  // install
  auto inst_flags = std::make_shared<TargetFlags>();
  auto *inst_cmd =
      themes_app->add_subcommand("install", "Install a theme or preset file");
  inst_cmd->add_option("path", inst_flags->target, "Path to .toml file")
      ->required();
  add_target_flags(inst_cmd, *inst_flags);
  inst_cmd->callback([&outcome, execute_callbacks, inst_flags]() {
    run_theme_action(outcome, execute_callbacks, [&]() {
      if (!inst_flags->is_theme && !inst_flags->is_preset)
        throw std::runtime_error("Must specify --theme or --preset");
      if (inst_flags->is_theme)
        install_theme(inst_flags->target);
      if (inst_flags->is_preset)
        install_preset(inst_flags->target);
      return 0;
    });
  });

  // uninstall
  auto uninst_flags = std::make_shared<TargetFlags>();
  auto *uninst_cmd =
      themes_app->add_subcommand("uninstall", "Uninstall a theme or preset");
  uninst_cmd->add_option("name", uninst_flags->target, "Theme or preset name")
      ->required();
  add_target_flags(uninst_cmd, *uninst_flags);
  uninst_cmd->callback([&outcome, execute_callbacks, uninst_flags]() {
    run_theme_action(outcome, execute_callbacks, [&]() {
      if (!uninst_flags->is_theme && !uninst_flags->is_preset)
        throw std::runtime_error("Must specify --theme or --preset");
      if (uninst_flags->is_theme)
        uninstall_theme(uninst_flags->target);
      if (uninst_flags->is_preset)
        uninstall_preset(uninst_flags->target);
      return 0;
    });
  });

  // switch
  auto sw_flags = std::make_shared<TargetFlags>();
  auto *sw_cmd =
      themes_app->add_subcommand("switch", "Switch active theme or preset");
  sw_cmd->add_option("name", sw_flags->target, "Theme or preset name")
      ->required();
  add_target_flags(sw_cmd, *sw_flags);
  sw_cmd->callback([&outcome, execute_callbacks, sw_flags]() {
    run_theme_action(outcome, execute_callbacks, [&]() {
      if (!sw_flags->is_theme && !sw_flags->is_preset)
        throw std::runtime_error("Must specify --theme or --preset");
      if (sw_flags->is_theme)
        switch_theme(sw_flags->target);
      if (sw_flags->is_preset)
        switch_preset(sw_flags->target);
      return 0;
    });
  });

  // validate
  auto val_flags = std::make_shared<TargetFlags>();
  auto *val_cmd =
      themes_app->add_subcommand("validate", "Validate a theme or preset file");
  val_cmd->add_option("path", val_flags->target, "Path to .toml file")
      ->required();
  add_target_flags(val_cmd, *val_flags);
  val_cmd->callback([&outcome, execute_callbacks, val_flags]() {
    run_theme_action(outcome, execute_callbacks, [&]() {
      if (!val_flags->is_theme && !val_flags->is_preset)
        throw std::runtime_error("Must specify --theme or --preset");
      int rc = 0;
      if (val_flags->is_theme)
        rc |= validate_file(val_flags->target, true);
      if (val_flags->is_preset)
        rc |= validate_file(val_flags->target, false);
      return rc ? 1 : 0;
    });
  });

  auto *help_cmd = themes_app->add_subcommand("help", "Show help for themes");
  help_cmd->callback([themes_app, &outcome]() {
    std::cout << themes_app->help() << std::endl;
    outcome.executed = true;
    outcome.exit_code = 0;
  });
}

} // namespace Wlawnch::CLI
