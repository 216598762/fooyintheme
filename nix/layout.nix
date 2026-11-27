{ lib
, stdenv
}:

stdenv.mkDerivation {
  pname = "fooyin-classic-dark-layout";
  version = "1.0.0";

  src = ../layout;

  dontBuild = true;

  installPhase = ''
    runHook preInstall

    install -Dm644 classic-dark.fyl "$out/share/fooyin/layouts/classic-dark.fyl"

    runHook postInstall
  '';

  meta = {
    description = "Classic Dark layout for fooyin";
    platforms = lib.platforms.linux;
  };
}
