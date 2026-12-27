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
  nss,
  nspr,
  cups,
  at-spi2-atk,
  at-spi2-core,
  atk,
  libdrm,
  mesa,
  libgbm,
  systemdLibs,
  alsa-lib,
  pango,
  cairo,
  glib,
  expat,
  libva,
  vulkan-loader,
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

  # the web helper links nothing but libcef.so, and ld finds the libraries libcef.so needs only through -rpath-link
  cefLibraries = lib.makeLibraryPath (
    [
      glib
      nss
      nspr
      dbus
      atk
      at-spi2-atk
      at-spi2-core
      cups
      libgbm
      expat
      libxkbcommon
      pango
      cairo
      alsa-lib
      systemdLibs
    ]
    ++ (with xorg; [
      libX11
      libXcomposite
      libXdamage
      libXext
      libXfixes
      libXrandr
      libxcb
    ])
  );

  # the version CMakeLists.txt pins, CMake's DownloadCEF finds the archive already in its folder
  cefVersion = "156.0.14+g4fa4ab5+chromium-156.0.8078.48";
  cefArchive = "cef_binary_${cefVersion}_linux64_minimal.tar.bz2";
  cef = fetchurl {
    url = "https://cef-builds.spotifycdn.com/${lib.replaceStrings [ "+" ] [ "%2B" ] cefArchive}";
    hash = "sha256-QZGskgqRoFLroEr7btgw1HrtRqPiRsQ0ovBiwjWI3Io=";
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
    nss
    nspr
    cups
    at-spi2-atk
    at-spi2-core
    atk
    libdrm
    mesa
    libgbm
    systemdLibs
    alsa-lib
    pango
    cairo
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

  # loaded at runtime with dlopen (GL dispatch, Vulkan for CEF, VA-API, the audio backends SDL picks)
  runtimeDependencies = map lib.getLib [
    libglvnd
    vulkan-loader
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
    (lib.cmakeFeature "CMAKE_BUILD_TYPE" "Release")
    (lib.cmakeFeature "V8_INCLUDE_DIR" "${libnode}/include/node")
    # relative, package_release.sh installs into a prefix of its own
    (lib.cmakeFeature "CMAKE_INSTALL_LIBDIR" "lib")
    (lib.cmakeFeature "CMAKE_EXE_LINKER_FLAGS" "-Wl,-rpath-link,${cefLibraries}")
  ];

  # the CEF wrapper library builds with -Werror and defines its own _FORTIFY_SOURCE
  hardeningDisable = [ "fortify" "fortify3" ];

  preConfigure = ''
    # node installs only the versioned libnode.so.<abi>
    cmakeFlagsArray+=("-DV8_LIBRARY=$(echo ${libnode}/lib/libnode.so.*)")
    mkdir -p build/cef
    ln -s ${cef} build/cef/${cefArchive}
  '';

  # the same file set as the release tarballs, the install tree also carries the vendored libraries' tools
  installPhase = ''
    runHook preInstall
    bash ../tools/package_release.sh . linux-wallpaperengine-kde "$TMPDIR/dist"
    mkdir -p $out/opt $out/bin
    tar -xzf "$TMPDIR/dist/linux-wallpaperengine-kde.tar.gz" -C $out/opt
    ln -s $out/opt/linux-wallpaperengine-kde/linux-wallpaperengine $out/bin/linux-wallpaperengine
    cp -r $out/opt/linux-wallpaperengine-kde/share $out/share
    ${lib.optionalString withEditor ''
      ln -s $out/opt/linux-wallpaperengine-kde/lwe-editor $out/bin/lwe-editor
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
