{
  self,
  nixpkgs,
  lawnch,
  lawnch-modules,
  ...
}:

let
  systems = [
    "x86_64-linux"
    "aarch64-linux"
  ];

  forAllSystems = nixpkgs.lib.genAttrs systems;

  mkPackages =
    system:
    let
      pkgs = nixpkgs.legacyPackages.${system};
      liblawnch = lawnch.packages.${system}.liblawnch;
      wlawnch = import ./package.nix { inherit pkgs liblawnch; };
    in
    {
      inherit wlawnch;
      default = wlawnch;
    };

  mkModule =
    platform:
    {
      config,
      lib,
      pkgs,
      ...
    }:
    let
      system = pkgs.stdenv.hostPlatform.system;
    in
    import ./module.nix {
      inherit
        config
        lib
        pkgs
        platform
        ;
      wlawnch = self.packages.${system}.wlawnch;
      defaultModules = lawnch-modules.packages.${system};
    };
in
{
  packages = forAllSystems mkPackages;

  checks = forAllSystems (system: {
    default = self.packages.${system}.wlawnch;
  });

  devShells = forAllSystems (
    system:
    let
      pkgs = nixpkgs.legacyPackages.${system};
    in
    {
      default = import ./devshell.nix {
        inherit pkgs;
        inputsFrom = [ self.packages.${system}.wlawnch ];
        extraPackages = with pkgs; [
          cmake
          gcc
          gdb
        ];
      };
    }
  );

  homeModules = {
    default = mkModule "home-manager";
    wlawnch = mkModule "home-manager";
  };

  nixosModules = {
    default = mkModule "nixos";
    wlawnch = mkModule "nixos";
  };
}
