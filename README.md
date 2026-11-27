# fooyin-theme — Classic Dark (Base16)

A **Base16 Classic Dark** theme, palette and pre-built layout for
[fooyin](https://fooyin.org), packaged as a Nix flake that applies all three
automatically — no theme import, no layout picking, no manual styling.

![The Classic Dark layout running in fooyin](docs/layout.png)

## What's here

| Piece | File | What it does |
| --- | --- | --- |
| Palette | `theme/classic-dark.fyt` | All 25 `QPalette` roles mapped onto the scheme's 16 slots, plus a `default` font entry. Valid `fooyin-theme` v1 file, importable by hand too. |
| Stylesheet | `theme/classic-dark.qss` | 58 rules of modern chrome — rounded inputs and buttons, pill badge tool buttons, thin scrollbars, 1 px accent splitters, rounded item-view rows, header sections, tabs, sliders. Applied through Qt's own `-stylesheet`. |
| Layout | `layout/classic-dark.fyl` | Your exported layout: library tree, search bar, playlist, selection info, lyrics, artwork panel and the whole transport strip. |
| Patch | `nix/patches/default-theme.patch` | Makes the theme the **default** `Theme/CustomTheme`, so a fresh profile starts on it. |
| Flake | `flake.nix`, `nix/*.nix` | Builds fooyin with the patch, ships both theme files and the layout, and seeds the layout on first launch. |

## Palette

Every colour is one of the scheme's own slots; three greys are mixes and are
marked as such in `css/theme.css`.

| Role | Slot | Value |
| --- | --- | --- |
| Page background | `base00` | `#151515` |
| Panels / window | `base01` | `#202020` |
| Raised surfaces, selection | `base02` | `#303030` |
| Borders, disabled text | `base03` | `#505050` |
| Muted text | `base04` | `#B0B0B0` |
| Body text | `base05` | `#D0D0D0` |
| Strong text | `base06` | `#E0E0E0` |
| Brightest text | `base07` | `#F5F5F5` |
| Error / bright text | `base08` | `#AC4142` |
| Orange | `base09` | `#D28445` |
| Rating stars | `base0A` | `#F4BF75` |
| Playing / success | `base0B` | `#90A959` |
| Secondary accent, links | `base0C` | `#75B5AA` |
| **Primary accent, highlight** | `base0D` | `#6A9FB5` |
| Purple, visited links | `base0E` | `#AA759F` |
| Brown | `base0F` | `#8F5536` |

## Install

```sh
nix run github:<you>/fooyin-theme          # run it
nix build github:<you>/fooyin-theme#theme  # just the .fyt + .qss
```

### NixOS

```nix
{
  inputs.fooyin-theme.url = "github:<you>/fooyin-theme";

  # in configuration.nix
  imports = [ inputs.fooyin-theme.nixosModules.default ];
}
```

### Home Manager

```nix
{
  inputs.fooyin-theme.url = "github:<you>/fooyin-theme";

  # in home.nix
  imports = [ inputs.fooyin-theme.homeManagerModules.default ];
}
```

The flake has no committed `flake.lock`; the first build resolves
`nixos-unstable` and writes one.

## How it applies itself

1. **Palette** — `nix/patches/default-theme.patch` adds a `classicDarkTheme()`
   helper to `src/gui/internalguisettings.cpp` that parses the embedded `.fyt`
   and uses it as the default value of `Theme/CustomTheme`, the setting
   `GuiApplication::applyTheme()` reads. Fresh profiles get the palette with no
   import step. Choosing another theme in Preferences stores a value that wins,
   so this is a default, not a lock.
2. **Chrome** — the launcher runs `fooyin -stylesheet …/classic-dark.qss` with
   `QT_STYLE_OVERRIDE=fusion`. Qt's `QApplication` handles `-stylesheet`
   itself, so no fooyin change is needed for it, and Fusion is the style that
   honours custom palettes.
3. **Layout** — `nix/launch.sh` copies `classic-dark.fyl` into
   `~/.config/fooyin/layouts/` (fooyin scans that directory) and writes
   `Interface/ActiveLayout=Classic Dark` into `fooyin.state`, but only when no
   layout has been chosen yet. Switching layouts afterwards sticks.

The shipped layout has `ApplyTheme` set to `false` and its embedded `Theme`
blob removed — otherwise loading the export would overwrite the Base16 palette,
which is how fooyin's layout/theme coupling behaves.

## The layout

The coded layout (`index.html`) follows the mockup board rather than the raw
splitter tree: a 296 px library, a flexible centre, and a 320 px rail that
stacks selection info, lyrics and artwork.

```
status bar 44   fooyin · File Edit View Playback Layout · search / layout / settings
┌────────────────┬───────────────────────────────┬──────────────────┐
│ Library   296  │ SearchBar          meta       │ SelectionInfo    │
│  All Music     │                               │  art · title     │
│  Artists       │ Playlist                      │  Format, Plays   │
│  Albums        │  #  Title  Artist             │ ──────────────── │
│  Genres        │     Album  Time               │ Lyrics           │
│  Recently      │                               │  centred lines   │
│                │                               │ ──────────────── │
│                │                               │ Artwork   320    │
└────────────────┴───────────────────────────────┴──────────────────┘
player bar 84   now playing · shuffle prev play next repeat + seek · love / volume
```

## `layout.fyl` vs `classic-dark.fyl`

`layout.fyl` is the untouched export, kept for reference. `layout/classic-dark.fyl`
is the same tree with three changes: `Name` → `Classic Dark`, `ApplyTheme` →
`false`, and the `Theme` blob dropped. Every widget node and splitter/header
state blob is identical.

## Notes

- The patch targets **fooyin 0.15.1**, the version nixpkgs ships today
  (`pkgs/by-name/fo/fooyin/package.nix`). If nixpkgs bumps fooyin, the patch may
  need a refresh — it touches one statement and adds one helper.
- Importing `theme/classic-dark.fyt` manually still works if you use a
  distro package instead of the flake.
- `index.html`, `css/` and `js/` are the coded mockup this theme was designed
  against — open `index.html` to see the intended look without building fooyin.

## Credits

- Base16 "Classic Dark" scheme — Jason Heeris.
- fooyin — Luke Taylor, GPL-3.0.
- The patch modifies GPL-3.0 code, so this repository is GPL-3.0 as well — see [LICENSE](LICENSE).
