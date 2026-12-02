{
  config,
  lib,
  pkgs,
  wlawnch,
  defaultModules ? { },
  platform ? "home-manager",
  ...
}:

with lib;

let
  cfg = config.programs.wlawnch;
  isHm = platform == "home-manager";
  tomlFormat = pkgs.formats.toml { };

  optsDecl = import ./options.nix {
    inherit
      lib
      pkgs
      wlawnch
      defaultModules
      ;
  };

  appearanceOverrides =
    optionalAttrs (cfg.theme != null) { theme = cfg.theme; }
    // optionalAttrs (cfg.preset != null) { preset = cfg.preset; };

  moduleToml = mapAttrs (_name: mCfg: { enable = mCfg.enable; } // mCfg.settings) cfg.modules;

  mergedSettings = recursiveUpdate (recursiveUpdate cfg.settings (
    optionalAttrs (appearanceOverrides != { }) { appearance = appearanceOverrides; }
  )) (optionalAttrs (moduleToml != { }) { module = moduleToml; });

  hasTomlConfig = mergedSettings != { };
  configFile = tomlFormat.generate "wlawnch-config.toml" mergedSettings;

  resolveModulePkg =
    name: mCfg:
    if !mCfg.enable then
      null
    else if mCfg.package != null then
      mCfg.package
    else if cfg.moduleRepository ? ${name} then
      cfg.moduleRepository.${name}
    else
      null;

  enabledModulePkgs = filter (pkg: pkg != null) (mapAttrsToList resolveModulePkg cfg.modules);

  modulesBundle =
    if enabledModulePkgs != [ ] then
      pkgs.symlinkJoin {
        name = "wlawnch-modules";
        paths = enabledModulePkgs;
      }
    else
      null;

  mkTomlSrc =
    prefix: name: value:
    if lib.isAttrs value && !(lib.isDerivation value) then
      tomlFormat.generate "wlawnch-${prefix}-${name}.toml" value
    else
      value;

  customThemeFiles = mapAttrs (name: v: mkTomlSrc "theme" name v) cfg.themes;
  customPresetFiles = mapAttrs (name: v: mkTomlSrc "preset" name v) cfg.presets;

  customDataPkg =
    let
      entries =
        (mapAttrsToList (name: path: {
          name = "share/wlawnch/themes/${name}.toml";
          inherit path;
        }) customThemeFiles)
        ++ (mapAttrsToList (name: path: {
          name = "share/wlawnch/presets/${name}.toml";
          inherit path;
        }) customPresetFiles);
    in
    if entries != [ ] then pkgs.linkFarm "wlawnch-data" entries else null;

  launchFlags =
    optionals (!isHm && hasTomlConfig) [
      "--config"
      (toString configFile)
    ]
    ++ optionals cfg.verbose [ "--verbose" ]
    ++ optionals cfg.printLogs [ "--print-logs" ]
    ++ cfg.extraArgs;

  envFlags =
    optionals (customDataPkg != null) [
      "--prefix"
      "XDG_DATA_DIRS"
      ":"
      "${customDataPkg}/share"
    ]
    ++ optionals (modulesBundle != null) [
      "--prefix"
      "LAWNCH_MODULE_PATH"
      ":"
      "${modulesBundle}/lib"
    ];

  needsWrapper = envFlags != [ ] || launchFlags != [ ];
  quotedLaunchFlags = escapeShellArgs launchFlags;

  wrappedPackage =
    if needsWrapper then
      pkgs.symlinkJoin {
        name = "${cfg.package.pname or "wlawnch"}-wrapped";
        paths = [ cfg.package ];
        nativeBuildInputs = [ pkgs.makeWrapper ];
        postBuild = ''
          rm -f "$out/bin/wlawnch"
          ${
            if launchFlags == [ ] then
              ''
                makeWrapper "${cfg.package}/bin/wlawnch" "$out/bin/wlawnch" \
                  ${escapeShellArgs envFlags}
              ''
            else
              ''
                makeWrapper "${cfg.package}/bin/wlawnch" "$out/bin/.wlawnch-wrapped" \
                  ${escapeShellArgs envFlags}
                cat > "$out/bin/wlawnch" <<'WRAPPER_HEAD'
                #!${pkgs.runtimeShell}
                case "''${1:-}" in
                  modules|themes|help|-h|--help|-v|--version|--kill)
                WRAPPER_HEAD
                printf '    exec %q "$@"\n' "$out/bin/.wlawnch-wrapped" >> "$out/bin/wlawnch"
                cat >> "$out/bin/wlawnch" <<'WRAPPER_MID'
                    ;;
                  *)
                WRAPPER_MID
                printf '    exec %q %s "$@"\n' "$out/bin/.wlawnch-wrapped" ${escapeShellArg quotedLaunchFlags} >> "$out/bin/wlawnch"
                cat >> "$out/bin/wlawnch" <<'WRAPPER_TAIL'
                    ;;
                esac
                WRAPPER_TAIL
                chmod +x "$out/bin/wlawnch"
              ''
          }
        '';
        meta = cfg.package.meta or { mainProgram = "wlawnch"; };
      }
    else
      cfg.package;

  hmThemeData = mapAttrs' (
    name: path: nameValuePair "wlawnch/themes/${name}.toml" { source = path; }
  ) customThemeFiles;

  hmPresetData = mapAttrs' (
    name: path: nameValuePair "wlawnch/presets/${name}.toml" { source = path; }
  ) customPresetFiles;

  allHmData = hmThemeData // hmPresetData;

  hmConfig = mkMerge [
    {
      home.packages = [ wrappedPackage ];
    }
    (mkIf hasTomlConfig {
      xdg.configFile."wlawnch/config.toml".source = configFile;
    })
    (mkIf (allHmData != { }) {
      xdg.dataFile = allHmData;
    })
  ];

  nixosConfig = mkMerge [
    {
      environment.systemPackages = [ wrappedPackage ];
    }
    (mkIf hasTomlConfig {
      environment.etc."xdg/wlawnch/config.toml".source = configFile;
    })
  ];
in
{
  inherit (optsDecl) options;
  config = mkIf cfg.enable (if isHm then hmConfig else nixosConfig);
}
