{
  description = "Wayland launcher (wlawnch) powered by liblawnch and Blend2d";

  inputs = {
    nixpkgs.url = "github:nixos/nixpkgs/nixos-unstable";

    lawnch = {
      url = "github:hoppxi/lawnch";
      inputs.nixpkgs.follows = "nixpkgs";
    };

    lawnch-modules = {
      url = "github:hoppxi/lawnch-modules";
      inputs.nixpkgs.follows = "nixpkgs";
    };
  };

  outputs = inputs: import ./nix inputs;
}
