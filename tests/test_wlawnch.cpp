#include "app/router.hpp"
#include "cli/parser.hpp"
#include "config/validator.hpp"
#include "input/modifiers.hpp"

#include <cassert>
#include <iostream>
#include <toml++/toml.hpp>

int main() {
  // modifier (abbr & alias scoping)
  {
    Wlawnch::Core::Window::Input::ModifierEngine engine;
    engine.set_rules({
        {"gh", "github", "abbr", {"*"}},
        {"h", "home", "alias", {"files-nav"}},
    });

    assert(engine.expand_abbr("gh", "app") == "github");
    assert(engine.expand_abbr("other", "app") == "other");
    assert(engine.expand_alias("open h", "files-nav") == "open home");
    assert(engine.expand_alias("open h", "app") == "open h");
  }

  // client routing policy
  {
    Wlawnch::Config::RoutingPolicy policy;
    policy.default_modules = {"app"};
    policy.triggers = {{":calc", "calculator"}, {"=", "calculator"}};

    auto r1 = Wlawnch::App::resolve_query_route("*", ":calc 2 + 2", policy);
    assert(r1.modules.size() == 1 && r1.modules[0] == "calculator");
    assert(r1.effective_term == "2 + 2");
    assert(r1.active_scope == "calculator");

    auto r2 = Wlawnch::App::resolve_query_route("files-nav", "docs", policy);
    assert(r2.modules.size() == 1 && r2.modules[0] == "files-nav");
    assert(r2.effective_term == "docs");

    auto r3 = Wlawnch::App::resolve_query_route("*", "firefox", policy);
    assert(r3.modules.size() == 1 && r3.modules[0] == "app");
    assert(r3.effective_term == "firefox");
  }

  // config validator
  {
    const char *toml_str = R"(
      [general]
      resolve-icons = true

      [general.pins]
      enable = true

      [launch]
      terminal = "kitty"
      terminal-flag = "-e"
      wrapper = ""

      [routing]
      default-modules = ["app"]

      [routing.triggers]
      ":app" = "app"
      "=" = "calculator"

      [[modifier]]
      trigger = "gh"
      expanded = "github"
      type = "abbr"
      scope = ["*"]

      [module.powermenu]
      enable = true
      order = ["lockscreen", "shutdown"]
    )";

    auto tbl = toml::parse(toml_str);
    auto res = Wlawnch::Config::Validator::validateConfig(tbl, false);
    for (const auto &err : res.errors) {
      std::cerr << "Validation error: " << err << "\n";
    }
    assert(res.success);
    assert(res.errors.empty());
  }

  // CLI11 argument parsing & --validate-config [PATH]
  {
    Wlawnch::CLI::Options opts;
    auto st1 = Wlawnch::CLI::Parser::parse(
        {"--validate-config", "./config/config.toml"}, opts, false);
    assert(st1 == Wlawnch::CLI::ParseStatus::Launch);
    assert(opts.validate_config);
    assert(opts.validate_path.has_value() &&
           *opts.validate_path == "./config/config.toml");

    auto st2 = Wlawnch::CLI::Parser::parse(
        {"-c", "custom.toml", "--validate-config", "--verbose"}, opts, false);
    assert(st2 == Wlawnch::CLI::ParseStatus::Launch);
    assert(opts.validate_config);
    assert(opts.verbose);
    assert(opts.config_path.has_value() && *opts.config_path == "custom.toml");
    assert(!opts.validate_path.has_value());

    auto st3 = Wlawnch::CLI::Parser::parse({"validate", "./config/config.toml"},
                                           opts, false);
    assert(st3 == Wlawnch::CLI::ParseStatus::Launch);
    assert(opts.validate_config);
    assert(opts.validate_path.has_value() &&
           *opts.validate_path == "./config/config.toml");

    auto st4 = Wlawnch::CLI::Parser::parse(
        {"modules", "list", "--enabled", "app"}, opts, false);
    assert(st4 == Wlawnch::CLI::ParseStatus::ExitSuccess);

    auto st5 = Wlawnch::CLI::Parser::parse(
        {"themes", "switch", "gruvbox", "--theme"}, opts, false);
    assert(st5 == Wlawnch::CLI::ParseStatus::ExitSuccess);
  }

  std::cout << "All wlawnch unit tests passed!\n";
  return 0;
}
