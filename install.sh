#!/bin/sh

set -eu

here=$(dirname "$(readlink -f "$0")")
export here

nix develop "$here" --command bash -euc '
    eval "$preConfigure"
    cmake -S "$here" -B "$here/build" $cmakeFlags "${cmakeFlagsArray[@]}" -DBUILD_TESTING=OFF -DLWE_DISABLE_EDITOR=ON
    cmake --build "$here/build" --parallel "$(nproc)"
    rm -rf "$here/build/stage"
    cmake --install "$here/build" --prefix "$here/build/stage"
'

out=$(nix build --impure --no-link --print-out-paths --print-build-logs --expr '
    let
      here = builtins.getEnv "here";
      package = (builtins.getFlake here).packages.${builtins.currentSystem}.default.override {
        withEditor = false;
      };
    in
    package.overrideAttrs (old: {
      src = builtins.path {
        path = "${here}/build/stage";
        name = "stage";
      };
      dontConfigure = true;
      dontBuild = true;
      installPhase =
        builtins.replaceStrings
          [ "cmake --install . --prefix $out/opt/linux-wallpaperengine-kde" ]
          [ "cp -r ./. $out/opt/linux-wallpaperengine-kde" ]
          old.installPhase;
    })
')

nix profile remove linux-wallpaperengine-kde
nix profile add "$out"

systemctl --user restart plasma-plasmashell.service
