# fooyin-theme — Classic Dark (Base16)

A **Base16 Classic Dark** theme, palette and pre-built layout for
[fooyin](https://fooyin.org), packaged as a Nix flake that applies all of it
automatically — no theme import, no layout picking, no manual styling.

![The Classic Dark design mockup, rendered from index.html](docs/layout.png)

That image is the **mockup**, not a screenshot of fooyin — see
[Mockup vs. fooyin](#mockup-vs-fooyin) below for what carries over and what
cannot.

## What's here

| Piece | File | What it does |
| --- | --- | --- |
| Palette | `theme/classic-dark.fyt` | All 25 `QPalette` roles mapped onto the scheme's 16 slots, plus a `default` font entry. Valid `fooyin-theme` v1 file, importable by hand too. |
| Stylesheet | `theme/classic-dark.qss` | The chrome — rounded inputs and buttons, pill badge tool buttons, thin scrollbars, 1 px accent splitters, rounded item-view rows, header sections, tabs, sliders and the title bar. Applied at startup from `FOOYIN_STYLESHEET`. |
| Layout | `layout/classic-dark.fyl` | Your exported layout, with the playlist columns reordered to the mockup's Track, Title, Artist, Album, Duration and its status bar removed: library sidebar, playlist card over the lyrics, now-playing card and the transport strip. |
| Patch | `nix/patches/default-theme.patch` | Makes the theme the **default** `Theme/CustomTheme`, so a fresh profile starts on it. |
| Widgets | `widgets/classicdarkwidgets.{h,cpp}` | Three real `FyWidget` subclasses the theme adds to fooyin — `ClassicLibrarySidebar`, `ClassicPlaylist` and `ClassicNowPlayingCard` — plus the title bar it builds around fooyin's own menu bar. Compiled in by `nix/patches/classic-dark-widgets.patch`. |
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

`flake.lock` pins the `nixos-unstable` revision the theme was built against;
run `nix flake update` to move it.

## How it applies itself

1. **Palette** — `nix/patches/default-theme.patch` adds a `classicDarkTheme()`
   helper to `src/gui/internalguisettings.cpp` that parses the embedded `.fyt`
   and uses it as the default value of `Theme/CustomTheme`, the setting
   `GuiApplication::applyTheme()` reads. Fresh profiles get the palette with no
   import step. Choosing another theme in Preferences stores a value that wins,
   so this is a default, not a lock.
2. **Chrome** — the launcher exports `FOOYIN_STYLESHEET=…/classic-dark.qss`
   and `QT_STYLE_OVERRIDE=fusion`, then execs `fooyin`. A few added lines in
   `src/app/main.cpp` read that variable and call
   `QApplication::setStyleSheet()` before the first widget exists. It cannot be
   passed as `-stylesheet <file>`: fooyin parses argv with `getopt_long`
   before `QApplication` is constructed, so that argument is read as the short
   option bundle `-s -t …` and the launch aborts with *Only one player option
   can be used at a time.* Fusion is the widget style that honours custom
   palettes.
3. **Widgets and title bar** — `nix/patches/classic-dark-widgets.patch`
   compiles the three custom widgets into the player and registers them, which
   is what lets the layout name them, and rebuilds the window's menu strip as
   the mockup's title bar. See [Custom widgets](#custom-widgets) and
   [Title bar](#title-bar).
4. **Layout** — `nix/launch.sh` copies `classic-dark.fyl` into
   `~/.config/fooyin/layouts/` (fooyin scans that directory) and names it in
   `FOOYIN_ACTIVE_LAYOUT`. The patched player reads that variable only while
   `Interface/ActiveLayout` is unset, so it seeds a fresh profile without
   overriding a layout you pick afterwards, and nothing is written into
   `fooyin.state`.

   The installed file is refreshed when a build ships a different
   `classic-dark.fyl`. A `.classic-dark.fyl.sha256` stamp next to it records
   what the launcher wrote, so a file that still matches the stamp — or that
   came from an older launcher without one — is replaced, while a layout you
   edited in fooyin no longer matches and is kept.
5. **State reset** — the first launch of a **new build** deletes
   `~/.local/state/fooyin` once, so a profile created before the theme existed
   still picks up its layout and palette. A
   `~/.local/state/fooyin-classic-dark.build` stamp records which build the
   state belongs to, so later launches keep your settings. Only fooyin's
   settings are reset: the library, playlists and cache live in the data
   directory and are untouched.

The shipped layout has `ApplyTheme` set to `false` and its embedded `Theme`
blob removed — otherwise loading the export would overwrite the Base16 palette,
which is how fooyin's layout/theme coupling behaves.

## The layout

The coded layout (`index.html`) follows the mockup board rather than the raw
splitter tree: a library sidebar, a flexible centre with the playlist over the
lyrics, and a now-playing rail down the right-hand side.

```
title bar 44    fooyin · File Edit View Layout Playback Library Help · search / layout / settings
┌────────────────┬───────────────────────────────┬──────────────────┐
│ LIBRARY        │ ⌕ Search…                     │ Now Playing      │
│  All Music 1284│                               │  square cover    │
│  Artists   214 │  #  Title  Artist  Album Time │  title · album   │
│  Albums    396 │                               │ ──────────────── │
│  Genres     42 │  (search + playlist: one card)│ METADATA         │
│                │                               │ LOCATION         │
│                │───────────────────────────────│ GENERAL          │
│                │ Lyrics                        │                  │
└────────────────┴───────────────────────────────┴──────────────────┘
player bar 84   shuffle prev play next repeat + seek · love / volume
```

The top strip is window chrome, not part of the layout file: the title bar is
built around fooyin's own menu bar, so it stays put whatever layout is active.
The mockup has no status line, so the shipped `.fyl` no longer places a
`StatusBar` panel either.

The shipped `.fyl` keeps that shape: `ClassicLibrarySidebar` on the left, a
vertical splitter holding `ClassicPlaylist` (search field and playlist in one
rounded card) above `Lyrics`, and `ClassicNowPlayingCard` filling the right-hand
column top to bottom. The
transport strip is fooyin's own `PlayerControls`, `SeekBar`, `LoveControl`,
`PlaylistControls` and `VolumeControls`.

## Mockup vs. fooyin

`index.html` (and `docs/layout.png`) is the design target. A fooyin layout file
only says *which widget goes where*; the widgets themselves come from the
player. Three of the mockup's panels have no built-in equivalent, so the theme
adds them as real widgets — see [Custom widgets](#custom-widgets). What is left
is styling:

| In the mockup | How the theme provides it |
| --- | --- |
| Sidebar of library categories with counts (`All Music 1,284`) | `ClassicLibrarySidebar` — fooyin's `LibraryTree` in the theme's card |
| Rounded search field over a plain, unbanded playlist | `ClassicPlaylist` — the search field and fooyin's own playlist view in one card |
| Card-style now-playing block with format and play count | `ClassicNowPlayingCard`, filling the right-hand rail |
| Album art panel beside the lyrics | not in the layout — the now-playing card carries the cover instead |
| Heart / “love” button | fooyin's own `LoveControl`, placed in the transport strip |
| Brand on the left, menus in the middle, three action buttons on the right | a toolbar built around fooyin's own `QMenuBar` — see [Title bar](#title-bar) |
| Five menus (`File Edit View Playback Layout`) | `Library` and `Help` stay in the bar so their actions remain reachable, in fooyin's order |
| Uppercase `#  TITLE  ARTIST  ALBUM  TIME` headers | not reproducible — `QHeaderView` takes colour, weight and padding from the stylesheet, not the text or its case |
| Exact panel widths (296 / 320 px) | splitter sizes are whatever the layout's splitter state records |

Everything else is `classic-dark.qss`: the Base16 palette in every widget, plus
menus, inputs, scrollbars, headers, tabs, sliders, item rows and the title bar.

## Custom widgets

The mockup's panels are added as real widgets rather than faked with styling:

| Widget | Layout name | Shows |
| --- | --- | --- |
| Playlist | `ClassicPlaylist` | Rounded card with a search field on top and fooyin's playlist view below it: plain rows on the card's black, no banding, a rounded selection chip in the same blue fooyin tints the playing row with, and a scrollbar that only appears while the list is scrolled |
| Library Sidebar | `ClassicLibrarySidebar` | The playlist's rounded card with a `LIBRARY` heading, then fooyin's own library tree as a plain list: header and grouping selector off, so rows, branch arrows, cover thumbnails and double-click playback behave exactly as in the full library tree |
| Now Playing Card | `ClassicNowPlayingCard` | A square rounded cover that fills the panel width, inset by the card's margin, then title, artist · album and the playing track's metadata / location / general values under small muted headings |

They are in `widgets/classicdarkwidgets.{h,cpp}` as ordinary `FyWidget`
subclasses. `nix/patches/classic-dark-widgets.patch` copies them into
`src/gui/classicdark/`, adds the source to `src/gui/CMakeLists.txt`, and
registers them next to the built-in widgets in `Widgets::registerWidgets()`:

```cpp
provider->registerWidget(u"ClassicNowPlayingCard"_s, …, tr("Now Playing"));
provider->registerWidget(u"ClassicPlaylist"_s, …, tr("Playlist Card"));
provider->registerWidget(u"ClassicLibrarySidebar"_s, …, tr("Library Sidebar"));
```

That registration is what makes the layout able to call them: the widget
provider creates widgets by layout name, they appear under **Layout → Add
widget**, and a `.fyl` refers to them by that name. `layout/classic-dark.fyl`
does exactly that:

- `ClassicLibrarySidebar` is the left column: fooyin's `LibraryTree` inside the
  theme's card, so the column browses the library itself.
- `ClassicPlaylist` replaces the layout's separate `SearchBar` + `Playlist` pair:
  the search field and the playlist share one card, and the field filters the
  playlist through the widget's own search handling.
- `ClassicNowPlayingCard` is the third child of the main splitter, so it runs
  the full height of the window on the right — the place the old
  `SelectionInfo` and then `ArtworkPanel` occupied. `ArtworkPanel` is gone, and
  with it the separate album cover; the card carries the cover.
- The centre is a vertical splitter: the playlist (with its `SearchBar`) on
  top, `Lyrics` underneath.
- The transport strip keeps fooyin's controls and `LoveControl`, without the
  now-playing block that used to sit next to them.

Both read fooyin's models rather than copies: the card follows
`PlayerController::currentTrack()` and `currentTrackUpdated()`, artwork comes
from `CoverProvider` (including the `coverAdded` signal, so late-loading covers
appear), and the sidebar *is* `LibraryTree`, so it reads the library model
directly.
Everything visual is in `theme/classic-dark.qss` under their object names
(`#classicNowPlayingCard`, `#cdArtwork`, `#cdCardTitle`, `#cdCardValue`,
`#cdLibraryTree`, …), so a colour or font change there restyles them.

### The sidebar's list

The sidebar lists no categories of its own. It hosts fooyin's `LibraryTree` with
the header row and the grouping selector switched off, so the rows, branch
arrows, cover thumbnails, context menu and double-click playback are the library
tree's own. The card paints the panel, and the tree's viewport is given the
card's black so the list does not sit on a differently coloured rectangle;
fooyin pushes the resolved style's palette onto the view when it loads, so the
widget re-applies that colour after it.

The playlist gets the same treatment: its view paints its viewport and its rows
from the palette, so the card's black is re-applied there too, and a small style
proxy rounds the highlight of the selected and playing rows into a chip.

That chip is the selection colour in both lists. The sidebar takes the same
`PlaylistPlayingRowColour` blue, and its own proxy style draws the chip from the
text outwards, so a selected branch row no longer highlights the indent and
branch arrow to the left of its name; the chip starts where fooyin's delegate
starts the text, focus margin included. Rows keep one shared text grey whether
or not they are highlighted, in both lists, instead of the playlist brightening
its selected track: both palettes are built from `ListTextColour` in
`widgets/classicdarkwidgets.cpp`, so the two lists cannot drift apart.

`Recently Added` is deliberately not one of the rows: fooyin's query language
has date comparisons, but there is no track accessor for an added timestamp that
would let the row show an honest count.

Adding a widget of your own is the same three steps: a unique `layoutName()`, a
`provider->registerWidget()` call, and the name in a `.fyl`.

### Title bar

The mockup's top strip is not a layout widget: it is the window's menu bar,
rebuilt as a toolbar so the brand and the quick actions can share its row with
the menus. `nix/patches/classic-dark-widgets.patch` calls
`applyClassicTitleBar()` from `ToolbarManager` once the menu bar has been placed
in its toolbar. The function adds, around the menu bar's own toolbar item:

- the gradient note-mark brand and the `fooyin` wordmark on the left;
- an expanding spacer either side of the menu bar: the two share the spare
width, which keeps the menu group centred between the brand and the buttons as
the window resizes;
- the search, layout-editing and settings buttons on the right, bound to
fooyin's own `Edit.SearchPlaylist`, `Layout.LayoutEditing` and `Edit.Settings`
commands, so they enable, disable and check exactly like their menu entries.

The menu bar keeps its own toolbar item instead of being moved into a container
of ours. The item is a `QWidgetAction`, and that action owns the bar: moving the
bar into another layout and then removing the action hides it, detaches it from
every parent, and leaves the action deleting it at shutdown. The bar is pinned
to the top toolbar area, cannot float or be moved, is at least 44 px tall, and
takes its padding from `classic-dark.qss`.

The bar keeps fooyin's seven menus rather than the five the mockup draws, so
`Library` and `Help` stay reachable; they sit between the centred group and the
buttons in fooyin's own order.

The menu bar stays in the toolbar — the stock *Place menu bar in a toolbar*
toggle cannot move it back out — and fooyin's Alt/F10 menu handling reads the bar
through `MainMenuBar` rather than `QMainWindow::menuBar()`, because the menu bar
is no longer the window's own. The look (the `#1A1A1A` strip, its `#292929`
hairline, muted 12 px menu items with a rounded hover chip and transparent 16 px
icon buttons) lives in `classic-dark.qss` under `QToolBar#MenuToolbar`,
`#classicBrandName` and the toolbar's tool buttons.

## `layout.fyl` vs `classic-dark.fyl`

`layout.fyl` is the untouched export, kept for reference. `layout/classic-dark.fyl`
is the same tree with six changes: `Name` → `Classic Dark`, `ApplyTheme` →
`false`, the `Theme` blob dropped, the playlist `Columns` reordered from
`Playing, Artist/Album, Track, Title, Duration` to the mockup's
`Track, Title, Artist, Album, Duration`, the `StatusBar` panel removed (the
mockup has no status line), and the root splitter's `Locked` and `State` blobs
adjusted to its two remaining children. Every other widget node and
splitter/header state blob is identical.

## Notes

- The patch targets **fooyin 0.15.1**, the version nixpkgs ships today
  (`pkgs/by-name/fo/fooyin/package.nix`). If nixpkgs bumps fooyin, the patch may
  need a refresh — it adds one helper and one default-value change in
  `src/gui/internalguisettings.cpp`, plus an environment-variable stylesheet
  block in `src/app/main.cpp`. `classic-dark-widgets.patch` is the smaller risk
  of the two: it adds `src/gui/classicdark/` wholesale, touches one include line
  and one CMake source line, registers three widgets, hooks the title bar into
  `ToolbarManager` and `MainWindow`, and adds the `FOOYIN_ACTIVE_LAYOUT`
  fallback in `layoutprovider.cpp`.
- If launching fails with *Only one player option can be used at a time.*, the
  build predates the `FOOYIN_STYLESHEET` change (or `-stylesheet` was passed by
  hand) — rebuild the flake.
- Importing `theme/classic-dark.fyt` manually still works if you use a
  distro package instead of the flake.
- `index.html`, `css/` and `js/` are the coded mockup this theme was designed
  against — open `index.html` to see the intended look without building fooyin.

## Troubleshooting

The launcher reports what it resolved. Run it with the debug switch on:

```sh
FOOYIN_CLASSIC_DARK_DEBUG=1 nix run github:216598762/fooyintheme
```

It prints the config and state directories, whether the layout file is present
(`~/.config/fooyin/layouts/classic-dark.fyl`), whether the state was kept or
reset for this build, the layout name handed to the player, and the stylesheet
path. Every problem it can hit is also printed as a `fooyin-classic-dark:`
warning on stderr, and the launch continues rather than being aborted.

**The window opens in fooyin's stock layout.** fooyin silently ignores an
`Interface/ActiveLayout` value that does not match a `.fyl` it managed to load,
and falls back to its built-in layout. Check both halves:

```sh
ls -l ~/.config/fooyin/layouts/
grep -A5 '^\[Interface\]' ~/.local/state/fooyin/fooyin.state
```

If the file is there but the state names something else, Classic Dark is not
the active layout: pick it in **Layout**, or remove `~/.local/state/fooyin` and
`~/.local/state/fooyin-classic-dark.build` to start from a fresh state.
`FOOYIN_ACTIVE_LAYOUT="Classic Dark" fooyin` seeds it again only while the
state has no layout of its own.

**The layout is the older export** (for example it still has the status bar).
The launcher only replaces the installed layout while it is still the copy it
wrote; once you have edited it in fooyin, it is yours and is left alone. Remove
`~/.config/fooyin/layouts/classic-dark.fyl` and
`~/.config/fooyin/layouts/.classic-dark.fyl.sha256` to take the shipped one
again.

**Settings were reset after an update.** That is the state reset above: a new
build deletes `~/.local/state/fooyin` on its first launch, once. Further
launches of that build keep the state. To drop the behaviour, delete the
`reset_state_for_build` call from `nix/launch.sh`, or run
`…/bin/fooyin` from the store path directly, which bypasses the wrapper.

**`fy.layoutprovider: Couldn't open layout file` in the terminal.** Note the
missing full stop: fooyin 0.15.1 prints `Couldn't open layout file` when it
fails to *save* a layout and `Couldn't open layout file.` when it fails to *read*
one. A save failure means `~/.config/fooyin/layouts/` is not writable by you,
which also stops the layout being installed — look for a `fooyin-classic-dark:`
warning from the launcher, and check the directory is not owned by root or a
read-only symlink into the Nix store:

```sh
ls -ld ~/.config/fooyin ~/.config/fooyin/layouts
```

**Still the stock look.** Confirm you are running the wrapper rather than an
unwrapped binary, since only the wrapper sets the environment:

```sh
type -a fooyin
tr '\0' '\n' < /proc/$(pgrep -n fooyin)/environ | grep FOOYIN_STYLESHEET
```

The wrapped `fooyin` is a shell script in the Nix store; a direct
`…/bin/fooyin` is the raw binary. Add `QT_LOGGING_RULES='fy.*=true'` to a launch
to see fooyin's own layout, theme and path messages.

## Credits

- Base16 "Classic Dark" scheme — Jason Heeris.
- fooyin — Luke Taylor, GPL-3.0.
- The patch modifies GPL-3.0 code, so this repository is GPL-3.0 as well — see [LICENSE](LICENSE).
