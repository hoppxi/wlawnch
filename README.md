# wlawnch

`wlawnch` is a Wayland application launcher powered by [`liblawnch`](https://github.com/hoppxi/lawnch), rendered with Blend2D over `wlr-layer-shell`.

### building

```bash
cmake -B build -DBUILD_TESTING=ON
cmake --build build -j$(nproc)
# run testing
ctest --test-dir build --output-on-failure
```

### nix

```bash
nix build -L
nix flake check
nix develop
```

### running

```bash
wlawnch

# Manage modules and themes
wlawnch modules list
wlawnch themes switch gruvbox --theme
```

## installtion nix

```nix
# inputs.wlawnch.homeModules.wlawnch (or nixosModules.wlawnch)
imports = [ inputs.wlawnch.homeModules.wlawnch ];

programs.wlawnch = {
  enable = true;
  theme = "gruvbox";
  preset = "compact";
  # moduleRepository defaults to lawnch-modules.packages.${pkgs.system}
  settings = {
    launch.terminal = "foot";
    routing.default-modules = [ "app" ];
    window.width = 500;
  };
  modules.app.enable = true;
  modules.powermenu = {
    enable = true;
    settings.order = [ "lockscreen" "shutdown" "reboot" ];
  };
};
```
