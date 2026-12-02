{
  lib,
  pkgs,
  wlawnch,
  defaultModules ? { },
  ...
}:

with lib;

let
  tomlFormat = pkgs.formats.toml { };

  moduleSubmodule = types.submodule {
    options = {
      enable = mkOption {
        type = types.bool;
        default = true;
        description = "Whether this module is enabled in wlawnch.";
      };

      package = mkOption {
        type = types.nullOr types.package;
        default = null;
        description = "Optional derivation providing lib/liblawnch-<id>.so.";
      };

      settings = mkOption {
        type = types.attrsOf types.anything;
        default = { };
        description = "Module-specific settings written under [module.<id>].";
      };
    };
  };
in
{
  options.programs.wlawnch = {
    enable = mkEnableOption "wlawnch Wayland application launcher";

    package = mkOption {
      type = types.package;
      default = wlawnch;
      description = "wlawnch package.";
    };

    theme = mkOption {
      type = types.nullOr types.str;
      default = null;
      description = "Theme name written under [appearance].theme in wlawnch/config.toml.";
    };

    preset = mkOption {
      type = types.nullOr types.str;
      default = null;
      description = "Preset name written under [appearance].preset in wlawnch/config.toml.";
    };

    themes = mkOption {
      type = types.attrsOf (
        types.oneOf [
          types.path
          types.package
          tomlFormat.type
        ]
      );
      default = { };
      description = "Custom theme definitions (path to .toml, derivation, or attribute set) exposed under share/wlawnch/themes/<name>.toml.";
    };

    presets = mkOption {
      type = types.attrsOf (
        types.oneOf [
          types.path
          types.package
          tomlFormat.type
        ]
      );
      default = { };
      description = "Custom preset definitions (path to .toml, derivation, or attribute set) exposed under share/wlawnch/presets/<name>.toml.";
    };

    verbose = mkOption {
      type = types.bool;
      default = false;
      description = "Enable verbose logging (--verbose).";
    };

    printLogs = mkOption {
      type = types.bool;
      default = false;
      description = "Mirror wlawnch logs to stdout instead of a log file (--print-logs).";
    };

    extraArgs = mkOption {
      type = types.listOf types.str;
      default = [ ];
      description = "Extra CLI arguments passed when launching wlawnch.";
    };

    moduleRepository = mkOption {
      type = types.attrsOf types.package;
      default = defaultModules;
      description = "Attribute set mapping module IDs to derivations providing lib/liblawnch-<id>.so (defaults to lawnch-modules.packages.<system>).";
    };

    modules = mkOption {
      type = types.attrsOf moduleSubmodule;
      default = { };
      description = "Per-module packages, enable flags, and TOML settings under [module.<id>].";
    };

    settings = mkOption {
      type = tomlFormat.type;
      default = { };
      description = "Core configuration written to wlawnch/config.toml.";
    };
  };
}
