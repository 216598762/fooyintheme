{ lib
, stdenv
}:

stdenv.mkDerivation {
  pname = "fooyin-classic-dark-theme";
  version = "1.0.0";

  src = ../theme;

  dontBuild = true;

  installPhase = ''
    runHook preInstall

    install -Dm644 classic-dark.fyt "$out/share/fooyin/themes/classic-dark.fyt"
    install -Dm644 classic-dark.qss "$out/share/fooyin/themes/classic-dark.qss"

    runHook postInstall
  '';

  meta = {
    description = "Classic Dark (Base16) theme for fooyin";
    platforms = lib.platforms.linux;
  };
}
