{ fooyin
, theme
, layout
, runCommand
, replaceVars
}:

# The theme package supplies the palette file and the stylesheet. The small
# patches only load them at startup, add the three widgets and build the title
# bar; the widget sources are copied in from widgets/ so they have one home.
let
  patched = fooyin.overrideAttrs (previous: {
    patches = (previous.patches or [ ])
      ++ [
        ./patches/default-theme.patch
        ./patches/classic-dark-widgets.patch
      ];

    postPatch = (previous.postPatch or "") + ''
      install -Dm644 ${../widgets/classicdarkwidgets.h} src/gui/classicdark/classicdarkwidgets.h
      install -Dm644 ${../widgets/classicdarkwidgets.cpp} src/gui/classicdark/classicdarkwidgets.cpp
    '';
  });

  # Changes whenever the player, the theme or the layout does, so the launcher
  # can tell a rebuilt package from the one whose state is on disk.
  buildId = builtins.substring 0 16 (
    builtins.hashString "sha256" "${patched}${theme}${layout}"
  );

  launcher = replaceVars ./launch.sh {
    fooyinBin = "${patched}/bin/fooyin";
    themeFile = "${theme}/share/fooyin/themes/classic-dark.fyt";
    qss = "${theme}/share/fooyin/themes/classic-dark.qss";
    layoutFile = "${layout}/share/fooyin/layouts/classic-dark.fyl";
    inherit buildId;
  };
in
runCommand "fooyin-classic-dark-${patched.version}"
  {
    passthru = {
      inherit theme layout;
      unwrapped = fooyin;
      patched = patched;
    };

    meta = patched.meta // {
      mainProgram = "fooyin";
      description = "${patched.meta.description} (Base16 Classic Dark theme, palette and layout)";
    };
  }
  ''
    mkdir -p "$out/bin"

    # Re-link the fooyin tree so Qt plugins, share/ and lib/ stay resolvable.
    for entry in ${patched}/*; do
      name="$(basename "$entry")"
      if [ "$name" != "bin" ]; then
        ln -s "$entry" "$out/$name"
      fi
    done

    for exe in ${patched}/bin/*; do
      name="$(basename "$exe")"
      if [ "$name" != "fooyin" ]; then
        ln -s "$exe" "$out/bin/$name"
      fi
    done

    install -Dm755 ${launcher} "$out/bin/fooyin"
  ''
