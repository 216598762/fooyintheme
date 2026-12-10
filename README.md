# fooyin-theme — Classic Dark (Base16)

A **Base16 Classic Dark** theme, palette, title bar and pre-built layout for
[fooyin](https://fooyin.org), packaged as a Nix flake that applies all of it
automatically — no theme import, no layout picking, no manual styling. The flake
builds fooyin 0.15.1 with three small widgets (a playlist card, a library
sidebar and a now-playing card), installs the layout, and paints the chrome with
a Qt stylesheet.

![The Classic Dark layout, rendered from index.html](docs/layout.png)

That image is the **mockup** rendered from `index.html`, not a fooyin
screenshot: the title bar, cards, rail and transport follow the current build,
while the tracks, covers and library rows are sample content. See
[Mockup vs. fooyin](#mockup-vs-fooyin) below for what carries over and what
cannot.

## What's here

| Piece | File | What it does |
| --- | --- | --- |
| Palette | `theme/classic-dark.fyt` | Twenty active `QPalette` roles built from 10 Base16 slots and six derived greys, plus five disabled overrides and a `default` font entry. Valid `fooyin-theme` v1 file, importable by hand too. Loaded at startup from `FOOYIN_THEME_FILE`. |
| Stylesheet | `theme/classic-dark.qss` | The chrome — rounded inputs and buttons, hairline splitters, rounded item rows, thin scrollbars, tabs, sliders, menus and the title bar. Applied at startup from `FOOYIN_STYLESHEET`. |
| Layout | `layout/classic-dark.fyl` | A layout built for the custom widgets: library sidebar, playlist card over the lyrics, now-playing card and the transport strip. No status bar and no album-art panel. |
| Patch | `nix/patches/default-theme.patch` | Makes the theme the **default** `Theme/CustomTheme`, so a fresh profile starts on it. |
| Widgets | `widgets/classicdarkwidgets.{h,cpp}` | Three real `FyWidget` subclasses the theme adds to fooyin — `ClassicLibrarySidebar`, `ClassicPlaylist` and `ClassicNowPlayingCard` — plus the title bar it builds around fooyin's own menu bar. Copied into the build by `nix/fooyin.nix`; registered by `nix/patches/classic-dark-widgets.patch`. |
| Flake | `flake.nix`, `nix/*.nix` | Builds fooyin with both patches, ships the theme files and the layout, seeds the layout, and resets fooyin's settings once per build. |

## Palette

The `.fyt` uses 10 of the 16 Base16 slots. Its 25 colour entries are 20 active
`QPalette` roles — built from those slots and six derived greys — plus five
disabled overrides. Seven of the active roles use the derived greys: `#1B1B1B`
(AlternateBase), `#7D7D7D` (PlaceholderText), `#101010` (HighlightedText and
Dark), `#2A2A2A` (Midlight), `#242424` (Mid) and `#0A0A0A` (Shadow).

The table below is the full scheme reference. Two rows live **outside the
`.fyt`** (`base04`, `base07`): the `.fyt` leaves those values out, while
`classic-dark.qss` uses them, and `base07` also paints the title bar's brand
mark. Four more are **scheme only** (`base09`, `base0A`, `base0B`, `base0F`):
they are not applied by the `.fyt`, the shipped stylesheet rules or the widgets
(the QSS comment lists them for reference). The stylesheet and the widgets add
a few more surfaces on top:
`#171717` for the two cards, `#1A1A1A` for the title bar, `#292929` for
hairlines and `#2B2B2B` for slider grooves; the mockup's `css/theme.css` marks
those surfaces.

| Role | Slot | Value |
| --- | --- | --- |
| Page background | `base00` | `#151515` |
| Panels / window | `base01` | `#202020` |
| Raised surfaces, buttons, hover fills | `base02` | `#303030` |
| Muted labels, disabled text | `base03` | `#505050` |
| Secondary text, detail values (stylesheet only) | `base04` | `#B0B0B0` |
| Body text, list rows | `base05` | `#D0D0D0` |
| Strong text | `base06` | `#E0E0E0` |
| Brightest text, titles (stylesheet and brand mark) | `base07` | `#F5F5F5` |
| Error / bright text | `base08` | `#AC4142` |
| Orange (scheme only) | `base09` | `#D28445` |
| Yellow / rating stars (scheme only) | `base0A` | `#F4BF75` |
| Green (scheme only) | `base0B` | `#90A959` |
| Secondary accent, links | `base0C` | `#75B5AA` |
| **Primary accent, highlight** | `base0D` | `#6A9FB5` |
| Purple, visited links | `base0E` | `#AA759F` |
| Brown (scheme only) | `base0F` | `#8F5536` |

Selection is not a fixed base16 slot. fooyin derives its playing-row colour from
`QApplication::palette()`'s inactive highlight, lightens it in dark mode and sets
its alpha to 110. Both lists read the `PlaylistPlayingRowColour` setting for that
value; if it is empty they call `Gui::defaultPlayingRowColour()`, which produces
the same palette-derived colour rather than a hard-coded theme accent. The
`.fyt` carries no `inactive.*` entries, so inactive palette roles fall back to
the system palette; the widgets set the row colours explicitly.

## Install

```sh
nix run github:216598762/fooyintheme          # run it
nix build github:216598762/fooyintheme#theme  # just the .fyt + .qss
```

### NixOS

```nix
{
  inputs.fooyin-theme.url = "github:216598762/fooyintheme";

  # in configuration.nix
  imports = [ inputs.fooyin-theme.nixosModules.default ];
}
```

### Home Manager

```nix
{
  inputs.fooyin-theme.url = "github:216598762/fooyintheme";

  # in home.nix
  imports = [ inputs.fooyin-theme.homeManagerModules.default ];
}
```

`flake.lock` pins the `nixos-unstable` revision the theme was built against;
run `nix flake update` to move it.

## How it applies itself

1. **Palette** — the launcher exports `FOOYIN_THEME_FILE=…/classic-dark.fyt`.
   `nix/patches/default-theme.patch` adds a `classicDarkTheme()` helper to
   `src/gui/internalguisettings.cpp` that reads that file and uses it as the
   default value of `Theme/CustomTheme`, the setting
   `GuiApplication::applyTheme()` reads. Fresh profiles get the palette with no
   import step, and a colour edit in the `.fyt` needs no rebuild of the player.
   If the variable is unset, there is no default theme, so the stock palette is
   used. Choosing another theme in Preferences stores a value that wins, so this
   is a default, not a lock.
2. **Chrome** — the launcher exports `FOOYIN_STYLESHEET=…/classic-dark.qss`
   and `QT_STYLE_OVERRIDE=fusion`, then execs `fooyin`. A few added lines in
   `src/app/main.cpp` read that variable and call
   `QApplication::setStyleSheet()` before the first widget exists. It cannot be
   passed as `-stylesheet <file>`: fooyin parses argv with `getopt_long`
   before `QApplication` is constructed, so that argument is read as the short
   option bundle `-s -t …` and the launch aborts with *Only one player option
   can be used at a time.* Fusion is the widget style that honours custom
   palettes.
3. **Widgets and title bar** — `nix/fooyin.nix` copies
   `widgets/classicdarkwidgets.{h,cpp}` into `src/gui/classicdark/` while the
   player builds. `nix/patches/classic-dark-widgets.patch` adds the source to
   CMake and registers the three widgets, which is what lets the layout name
   them, and rebuilds the window's menu strip as the mockup's title bar. See
   [Custom widgets](#custom-widgets) and [Title bar](#title-bar).
4. **Layout** — `nix/launch.sh` copies `classic-dark.fyl` into
   `~/.config/fooyin/layouts/` (fooyin scans that directory) and names it in
   `FOOYIN_ACTIVE_LAYOUT`. The launcher itself writes nothing into
   `fooyin.state`. The patched player reads that variable only while
   `Interface/ActiveLayout` is unset, so it seeds a fresh profile without
   overriding a layout you pick afterwards; when it resolves the layout it
   saves the active name like any other choice, and later launches use that
   stored name.

   The installed file is refreshed when a build ships a different
   `classic-dark.fyl`. A `.classic-dark.fyl.sha256` stamp next to it records
   what the launcher wrote, so a file that still matches the stamp — or that
   came from an older launcher without one — is replaced, while a layout you
   edited in fooyin no longer matches and is kept.
5. **State reset** — the first launch of a **new build** deletes
   `~/.local/state/fooyin` once, so a profile created before the theme existed
   still picks up its layout and palette. A
   `~/.local/state/fooyin-classic-dark.build` stamp records which build the
   state belongs to, so later launches keep your settings. This is a blunt reset
   by design: preferences and layout choice go with the state. The library,
   playlists and cache live in the data directory and are untouched.

The shipped layout has `ApplyTheme` set to `false` and its embedded `Theme`
blob removed — otherwise loading the export would overwrite the Base16 palette,
which is how fooyin's layout/theme coupling behaves.

## The layout

The coded layout (`index.html`) mirrors the shipped arrangement rather than the
old export: a library sidebar card, a flexible centre with the playlist card
over the lyrics, and a now-playing rail down the right-hand side.

```
title bar 44    fooyin · File Edit View Layout Playback Library Help · search / layout / settings
┌───────────────┬──────────────────────────────────┬─────────────────┐
│ LIBRARY       │ ⌕ Search library…                │ Now Playing     │
│               │ ───────────────────────────────  │ square cover    │
│ All Music 1284│ Playing Artist/Album Track Title…│ title · album   │
│  Tame Impala  │  …                               │ ─────────────── │
│   [cover] …   ├──────────────────────────────────┤ METADATA        │
│               │ Lyrics                           │ LOCATION        │
│               │                                  │ GENERAL         │
└───────────────┴──────────────────────────────────┴─────────────────┘
transport 41    stop prev play next · seek · love playlist shuffle volume
```

The top strip is window chrome, not part of the layout file: the title bar is
built around fooyin's own menu bar, so it stays put whatever layout is active.
The mockup has no status line, so the shipped `.fyl` no longer places a
`StatusBar` panel either.

The shipped `.fyl`'s main row is a horizontal splitter with three children:
`ClassicLibrarySidebar` on the left, a vertical splitter with `ClassicPlaylist`
above `Lyrics` in the centre, and `ClassicNowPlayingCard` filling the right-hand
column top to bottom. At 1440×900 the recorded splitter sizes (552 / 1850 / 630)
make that 257 px / 863 px / 294 px, with 7 px splitter gaps and 6 px window
gutters; the sidebar and the playlist are 12 px rounded cards. The rail is the
now-playing widget, not a painted card: its cover and listing sit directly on
the window.
The transport strip is fooyin's own `PlayerControls`, `SeekBar`, `LoveControl`,
`PlaylistControls` and `VolumeControls`.

The embedded playlist's columns and header state are deliberately not in
`ClassicPlaylist` in `classic-dark.fyl`. The card starts from fooyin's playlist
defaults — the settings a new playlist starts with; stock values are Playing,
Artist/Album, Track, Title, Duration. `ClassicPlaylist::saveLayoutData()` forwards whatever the
embedded playlist has when you save a layout.

## Mockup vs. fooyin

`index.html` (and `docs/layout.png`) is the design target, updated to mirror the
current build. A fooyin layout file only says *which widget goes where*; the
widgets themselves come from the player. Three of the mockup's panels have no
built-in equivalent, so the theme adds them as real widgets — see
[Custom widgets](#custom-widgets). The tracks, covers and library rows in the
image are sample content from `js/data.js`, not a library export.

| In the mockup | How the theme provides it |
| --- | --- |
| Library sidebar with a `LIBRARY` heading and a tree of artists and albums | `ClassicLibrarySidebar` — fooyin's `LibraryTreeWidget` in the theme's card |
| Rounded search field over a plain, unbanded playlist | `ClassicPlaylist` — the search field and fooyin's own playlist view in one card. The field filters the current playlist, although its placeholder still says “Search library…”. |
| Card-style now-playing rail with cover, title and metadata / location / general values | `ClassicNowPlayingCard`, filling the right-hand rail |
| Album art panel beside the lyrics | not in the layout — the now-playing rail carries the cover instead |
| Heart / “love” button | fooyin's own `LoveControl`, placed in the transport strip |
| Brand on the left, seven menus in the middle, three action buttons on the right | a toolbar built around fooyin's own `QMenuBar` — see [Title bar](#title-bar) |
| Playlist column headers | not pinned by the layout — the card shows fooyin's current columns (the defaults are `Playing`, `Artist/Album`, `Track`, `Title`, `Duration`). `QHeaderView` cannot change their case from a stylesheet. |
| Exact panel widths (257 / 863 / 294 px at 1440) | the splitter state records a 552 / 1850 / 630 ratio |
| Tracks, covers, album counts and library rows | sample content; the real sidebar is your own library tree |

The mockup's menu bar, title bar action buttons and disabled playlist-controls
button are visual only; it does not open menus or dialogs.

Everything the widgets do not paint themselves is `classic-dark.qss`: the Base16
palette in every widget, plus menus, inputs, scrollbars, headers, tabs, sliders,
item rows and the title bar.

## Custom widgets

The mockup's panels are added as real widgets rather than faked with styling:

| Widget | Layout name | Shows |
| --- | --- | --- |
| Playlist | `ClassicPlaylist` | Rounded card with a search field on top and fooyin's playlist view below it: plain rows on the card's black, no banding, a rounded selection chip in the colour fooyin gives the playing row, and a scrollbar that only appears while the list is scrolled. The field filters the current playlist; its placeholder currently says “Search library…”. |
| Library Sidebar | `ClassicLibrarySidebar` | The playlist's rounded card with a `LIBRARY` heading, then fooyin's own library tree as a plain list: header and grouping controls off, so rows, branch arrows, cover thumbnails and double-click playback behave as in the full library tree. It adds no categories, search field or counts of its own; the summary row's track count comes from the tree. |
| Now Playing Card | `ClassicNowPlayingCard` | A square rounded cover that fills the panel width, then title, artist · album and the playing track's metadata / location / general values under small muted headings. It is not a painted card: the cover and listing sit directly on the window and scroll when the rail is short. |

They are in `widgets/classicdarkwidgets.{h,cpp}` as ordinary `FyWidget`
subclasses. `nix/fooyin.nix` copies them into `src/gui/classicdark/` in its
`postPatch`, `nix/patches/classic-dark-widgets.patch` adds the source to
`src/gui/CMakeLists.txt`, and registers them next to the built-in widgets in
`Widgets::registerWidgets()`:

```cpp
provider->registerWidget(u"ClassicPlaylist"_s, …, tr("Playlist Card"));
provider->registerWidget(u"ClassicNowPlayingCard"_s, …, tr("Now Playing"));
provider->registerWidget(u"ClassicLibrarySidebar"_s, …, tr("Library Sidebar"));
```

That registration is what makes the layout able to call them: the widget
provider creates widgets by layout name, they appear under **Layout → Add
widget**, and a `.fyl` refers to them by that name. `layout/classic-dark.fyl`
does exactly that:

- `ClassicLibrarySidebar` is the left column: fooyin's
  `LibraryTreeWidget` inside the theme's card, so the column browses the
  library itself.
- `ClassicPlaylist` replaces the layout's separate `SearchBar` + `Playlist` pair:
  the search field and the playlist share one card, and the field filters the
  playlist through the widget's own search handling.
- `ClassicNowPlayingCard` is the third child of the main splitter, so it runs
  the full height of the window on the right — the place the old
  `SelectionInfo` and then `ArtworkPanel` occupied. `ArtworkPanel` is gone, and
  with it the separate album cover; the card carries the cover.
- The centre is a vertical splitter: the playlist card (with its own search
  field) on top, `Lyrics` underneath.
- The transport strip keeps fooyin's controls and adds `LoveControl`; it has no
  now-playing block of its own.

The widgets read fooyin's models rather than copies: the card follows
`PlayerController::currentTrack()` and `currentTrackUpdated()`, artwork comes
from `CoverProvider` (including the `coverAdded` signal, so late-loading covers
appear), the playlist *is* fooyin's `PlaylistWidget`, and the sidebar *is*
`LibraryTreeWidget`, so it reads the library model directly.
The stylesheet-driven parts live in `theme/classic-dark.qss` under their object
names (`#classicNowPlayingCard`, `#cdArtworkLarge`, `#cdCardTitle`,
`#cdCardSubtitle`, `#cdDetailHeading`, `#cdDetailValue`, `#cdPlaylistSearch`,
`#cdLibraryTree`, …), so their colours and fonts are edited there. The rounded
card frames, the rail cover and the row chip are painted in
`widgets/classicdarkwidgets.cpp`; its `CardBackground`, `ListTextColour`,
`HighlightRadius` and `CoverArtRadius` constants are the ones to change.

### The sidebar's list

The sidebar lists no categories of its own. It hosts fooyin's `LibraryTreeWidget`
with the header row and the grouping selector switched off, so the rows, branch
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

The sidebar builds no rows of its own. Whatever grouping, counts or date nodes
fooyin's library tree is configured to show are the tree's; the sidebar only
supplies the card and the heading.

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

The bar keeps fooyin's seven menus, the same ones the mockup draws, in fooyin's
own order. The search button runs `Edit.SearchPlaylist`: it focuses an
integrated playlist search when that setting is on, and otherwise opens fooyin's
Search dialog. The card's own field filters the current playlist in place.

The menu bar stays in the toolbar — the stock *Place menu bar in a toolbar*
toggle cannot move it back out — and fooyin's Alt/F10 menu handling reads the bar
through `MainMenuBar` rather than `QMainWindow::menuBar()`, because the menu bar
is no longer the window's own. The look (the `#1A1A1A` strip, its `#292929`
hairline, muted 12 px menu items with a rounded hover chip and transparent 16 px
icon buttons) lives in `classic-dark.qss` under `QToolBar#MenuToolbar`,
`#classicBrandName` and the toolbar's tool buttons.

## `layout.fyl` vs `classic-dark.fyl`

`layout.fyl` is the untouched export from fooyin's layout editor, kept for
reference. `layout/classic-dark.fyl` is not an edited copy of that tree; it was
rebuilt for the custom widgets:

- `Name` → `Classic Dark`, `ApplyTheme` → `false`, the `Theme` blob dropped.
- The root splitter loses its `StatusBar` child: the old export had a status
  bar, a main row and a transport row; the shipped layout has the main row and
  the transport row.
- The main row becomes `ClassicLibrarySidebar` / a centre vertical splitter
  with `ClassicPlaylist` over `Lyrics` / `ClassicNowPlayingCard`. The old tree's
  `LibraryTree`, `SearchBar` + `Playlist`, `SelectionInfo` and `ArtworkPanel`
  nodes are gone.
- The transport row keeps `PlayerControls`, `SeekBar` and `VolumeControls`, adds
  `LoveControl`, and keeps `PlaylistControls` between them.
- The remaining splitters' `Locked` and `State` blobs are adjusted to the new
  children.

The original export's playlist `Columns` and `HeaderState` are not carried over,
and neither are the old `LibraryTree`, `SelectionInfo` or `ArtworkPanel`
settings. The embedded playlist starts from fooyin's playlist defaults and
`ClassicPlaylist` forwards its saved data when you save a layout. The sidebar
starts from `LibraryTreeWidget::currentConfig()` and has no layout data of its
own; the now-playing card has none either.

## Notes

- The patches target **fooyin 0.15.1**, the version nixpkgs ships today
  (`pkgs/by-name/fo/fooyin/package.nix`). If nixpkgs bumps fooyin, they may need
  a refresh — `default-theme.patch` adds one helper and one default-value change
  in `src/gui/internalguisettings.cpp`, plus an environment-variable stylesheet
  block in `src/app/main.cpp`. `classic-dark-widgets.patch` is the smaller risk:
  it touches one CMake source line, registers three widgets, hooks the title bar
  into `ToolbarManager` and `MainWindow`, and adds the `FOOYIN_ACTIVE_LAYOUT`
  fallback in `layoutprovider.cpp`. The widget sources are not in the patch;
  `nix/fooyin.nix` copies them in, so edit `widgets/` directly.
- If launching fails with *Only one player option can be used at a time.*, the
  build predates the `FOOYIN_STYLESHEET` change (or `-stylesheet` was passed by
  hand) — rebuild the flake.
- Importing `theme/classic-dark.fyt` by hand imports the palette and default
  font only. It does not bring the stylesheet, the title bar or the custom
  widgets; use the flake for those.
- `index.html`, `css/` and `js/` are the coded mockup, updated to mirror the
  current build. It uses sample tracks and covers; open `index.html` to see the
  intended look without building fooyin.

## Troubleshooting

The launcher reports what it resolved. Run it with the debug switch on:

```sh
FOOYIN_CLASSIC_DARK_DEBUG=1 nix run github:216598762/fooyintheme
```

It prints the config and state directories, whether the layout file is present
(`~/.config/fooyin/layouts/classic-dark.fyl`), whether the state was kept or
reset for this build, the layout name handed to the player, and the theme and
stylesheet paths. Recoverable problems are printed as a `fooyin-classic-dark:`
warning on stderr and the launch continues; an unset `HOME` aborts before fooyin
starts.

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

**The layout is an older export** (for example it still has a `LibraryTree`,
a `StatusBar` or the old album-art panel). The launcher only replaces the
installed layout while it is still the copy it wrote; once you have edited it in
fooyin, it is yours and is left alone. Remove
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
tr '\0' '\n' < /proc/$(pgrep -n fooyin)/environ | grep -E 'FOOYIN_(STYLESHEET|THEME_FILE)'
```

If the chrome is themed but the palette is stock, `FOOYIN_THEME_FILE` is unset
or the file cannot be read. The launcher warns about a missing theme; add
`QT_LOGGING_RULES='fy.*=true'` to see fooyin's own message.

The wrapped `fooyin` is a shell script in the Nix store; a direct
`…/bin/fooyin` is the raw binary. Add `QT_LOGGING_RULES='fy.*=true'` to a launch
to see fooyin's own layout, theme and path messages.

## Credits

- Base16 "Classic Dark" scheme — Jason Heeris.
- fooyin — Luke Taylor, GPL-3.0.
- The patch modifies GPL-3.0 code, so this repository is GPL-3.0 as well — see [LICENSE](LICENSE).
