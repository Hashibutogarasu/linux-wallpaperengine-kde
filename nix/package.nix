{
  lib,
  stdenv,
  fetchurl,
  cmake,
  pkg-config,
  python3,
  autoPatchelfHook,
  wayland-scanner,
  binutils,
  glm,
  glslang,
  spirv-cross,
  argparse,
  glfw,
  glew,
  freeglut,
  libGLU,
  libGL,
  libglvnd,
  SDL2,
  lz4,
  zlib,
  ffmpeg,
  mpv-unwrapped,
  libpulseaudio,
  freetype,
  harfbuzz,
  dbus,
  wayland,
  wayland-protocols,
  libxkbcommon,
  xorg,
  gmp,
  dpkg,
  openssl,
  libuv,
  zstd,
  brotli,
  c-ares,
  nghttp2,
  sqlite,
  icu,
  llhttp,
  hdrhistogram_c,
  libdrm,
  mesa,
  libgbm,
  systemdLibs,
  alsa-lib,
  glib,
  expat,
  libva,
  pipewire,
  qt6,
  src,
  version,
  disableKdeFeatures ? false,
  withEditor ? true,
}:

let
  debianSnapshot = "https://snapshot.debian.org/archive/debian/20261220T000000Z/pool/main";
  fetchDeb =
    { name, path, sha256 }:
    fetchurl {
      name = "${name}.deb";
      url = "${debianSnapshot}/${path}";
      inherit sha256;
    };
  libnodeDebs = map fetchDeb [
    {
      name = "libnode137";
      path = "n/nodejs/libnode137_24.24.0+dfsg+~cs24.19.4-2_amd64.deb";
      sha256 = "6d6fecd002855ca3d49c99367a8454314fcc37041b64e6091890baa60abdad3a";
    }
    {
      name = "libnode-dev";
      path = "n/nodejs/libnode-dev_24.24.0+dfsg+~cs24.19.4-2_amd64.deb";
      sha256 = "90ccbfc0cc91b8753519c8ed872df74699c8dbdad8e8e30551385b5baf8ad0d4";
    }
    {
      name = "libada-url0-4";
      path = "a/ada-url/libada-url0-4_4.1.1+~0.8.0-2+b1_amd64.deb";
      sha256 = "0ddf3a40d99c9d46847610b3cfe0fe7269b0da0585348359f9feefd186ff724c";
    }
    {
      name = "libsimdjson36";
      path = "s/simdjson/libsimdjson36_5.1.1-3_amd64.deb";
      sha256 = "961f278fd5906d5d1292e5246900b3afff5bda4269fc77b0283576c098ca3f34";
    }
    {
      name = "libsimdutf39";
      path = "s/simdutf/libsimdutf39_9.5.0-2_amd64.deb";
      sha256 = "2ca61cc373ed7433b8e81415bad928712d5c923a6f0bfe9321b11dfe8e449a44";
    }
  ];
  libnode = stdenv.mkDerivation {
    pname = "libnode";
    version = "24.24.0";

    dontUnpack = true;
    nativeBuildInputs = [
      dpkg
      autoPatchelfHook
    ];
    buildInputs = [
      stdenv.cc.cc.lib
      openssl
      libuv
      zlib
      zstd
      brotli
      c-ares
      nghttp2
      sqlite
      icu
      llhttp
      hdrhistogram_c
    ];

    installPhase = ''
      runHook preInstall
      for deb in ${lib.concatStringsSep " " libnodeDebs}; do
        dpkg-deb -x $deb .
      done
      mkdir -p $out/include
      cp -r usr/include/node $out/include/node
      cp -r usr/lib/x86_64-linux-gnu $out/lib
      runHook postInstall
    '';
  };

in
stdenv.mkDerivation {
  pname = "linux-wallpaperengine-kde";
  inherit version src;

  nativeBuildInputs = [
    cmake
    pkg-config
    python3
    autoPatchelfHook
    wayland-scanner
    binutils
  ]
  ++ lib.optional withEditor qt6.wrapQtAppsHook;

  buildInputs = [
    glm
    glslang
    spirv-cross
    argparse
    glfw
    glew
    freeglut
    libGLU
    libGL
    SDL2
    lz4
    zlib
    ffmpeg
    mpv-unwrapped
    libpulseaudio
    freetype
    harfbuzz
    dbus
    wayland
    wayland-protocols
    libxkbcommon
    gmp
    libnode
    libdrm
    mesa
    libgbm
    systemdLibs
    alsa-lib
    glib
    expat
  ]
  ++ (with xorg; [
    libX11
    libXrandr
    libXinerama
    libXcursor
    libXi
    libXxf86vm
    libXcomposite
    libXdamage
    libXext
    libXfixes
    libxshmfence
    libxcb
  ])
  ++ lib.optionals withEditor [
    qt6.qtbase
    qt6.qtwayland
  ];

  runtimeDependencies = map lib.getLib [
    libglvnd
    libva
    libpulseaudio
    pipewire
    alsa-lib
    wayland
    libxkbcommon
  ];

  cmakeFlags = [
    (lib.cmakeBool "DISABLE_KDE_FEATURES" disableKdeFeatures)
    (lib.cmakeBool "LWE_DISABLE_EDITOR" (!withEditor))
    (lib.cmakeBool "LWE_DISABLE_WEB" true)
    (lib.cmakeFeature "CMAKE_BUILD_TYPE" "Release")
    (lib.cmakeFeature "V8_INCLUDE_DIR" "${libnode}/include/node")
    (lib.cmakeFeature "CMAKE_INSTALL_LIBDIR" "lib")
    (lib.cmakeFeature "CMAKE_EXE_LINKER_FLAGS" "-fuse-ld=gold")
    (lib.cmakeFeature "CMAKE_SHARED_LINKER_FLAGS" "-fuse-ld=gold")
    (lib.cmakeFeature "CMAKE_MODULE_LINKER_FLAGS" "-fuse-ld=gold")
  ];

  preConfigure = ''
    # node installs only the versioned libnode.so.<abi>
    cmakeFlagsArray+=("-DV8_LIBRARY=$(echo ${libnode}/lib/libnode.so.*)")
  '';

  installPhase = ''
    runHook preInstall
    mkdir -p $out/opt/linux-wallpaperengine-kde $out/bin
    cmake --install . --prefix $out/opt/linux-wallpaperengine-kde
    ln -s $out/opt/linux-wallpaperengine-kde/linux-wallpaperengine $out/bin/linux-wallpaperengine
    cp -r $out/opt/linux-wallpaperengine-kde/share $out/share
    ${lib.optionalString withEditor ''
      ln -s $out/opt/linux-wallpaperengine-kde/lwe-editor $out/bin/lwe-editor
    ''}
    ${lib.optionalString (!disableKdeFeatures) ''
      ln -s $out/opt/linux-wallpaperengine-kde/linux-wallpaperengine-plasma $out/bin/linux-wallpaperengine-plasma
      for qml in main config; do
        substituteInPlace $out/share/plasma/wallpapers/org.linuxwallpaperengine.kde/contents/ui/$qml.qml \
          --replace-fail '"linux-wallpaperengine-plasma"' '"'$out'/bin/linux-wallpaperengine-plasma"'
      done
      substituteInPlace $out/opt/linux-wallpaperengine-kde/linux-wallpaperengine-plasma \
        --replace-fail 'ffmpeg_bin=ffmpeg' 'ffmpeg_bin=${lib.getBin ffmpeg}/bin/ffmpeg'
    ''}
    runHook postInstall
  '';

  # the editor sits next to the engine in opt/, the wrapper puts Qt's plugin path in front of it (the engine itself
  # takes no part of Qt)
  dontWrapQtApps = true;
  # the preview's engine gets a private session bus: the editor starts dbus-daemon from its PATH
  postFixup = lib.optionalString withEditor ''
    wrapQtApp $out/opt/linux-wallpaperengine-kde/lwe-editor --prefix PATH : ${lib.makeBinPath [ dbus ]}
  '';

  dontStrip = true;

  meta = {
    description = "Wallpaper Engine live wallpapers on Linux, fork of linux-wallpaperengine (started with KDE, now supports most desktops)";
    homepage = "https://github.com/WallpaperEngineLover/linux-wallpaperengine-kde";
    license = lib.licenses.gpl3Only;
    platforms = [ "x86_64-linux" ];
    mainProgram = "linux-wallpaperengine";
  };
}
