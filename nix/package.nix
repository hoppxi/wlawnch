{
  pkgs,
  liblawnch,
  ...
}:

pkgs.stdenv.mkDerivation {
  pname = "wlawnch";
  version = "0.1.0-alpha";

  src = ../.;

  nativeBuildInputs = with pkgs; [
    cmake
    pkg-config
    wayland-scanner
    makeWrapper
  ];

  buildInputs =
    (with pkgs; [
      wayland
      wayland-protocols
      wlr-protocols
      libxkbcommon
      tomlplusplus
      cli11
      fontconfig
      blend2d
      nanosvg
    ])
    ++ [
      liblawnch
    ];

  cmakeFlags = [
    "-DCMAKE_BUILD_TYPE=Release"
  ];

  doCheck = true;

  postInstall = ''
    wrapProgram "$out/bin/wlawnch" \
      --suffix XDG_DATA_DIRS : "$out/share"
  '';

  enableParallelBuilding = true;

  meta = with pkgs.lib; {
    description = "Wayland application launcher GUI (wlawnch) powered by liblawnch";
    homepage = "https://github.com/hoppxi/wlawnch";
    license = licenses.mit;
    platforms = platforms.linux;
    mainProgram = "wlawnch";
  };
}
