#!/usr/bin/env bash
# Install the Classic Dark layout, reset fooyin's state when this is a new
# build, then start the patched fooyin with the layout and stylesheet named in
# the environment.
#
# Run with FOOYIN_CLASSIC_DARK_DEBUG=1 to see what this script resolved.
set -u

if [ -z "${HOME:-}" ]; then
  printf 'fooyin-classic-dark: HOME is not set\n' >&2
  exit 1
fi

config_home="${XDG_CONFIG_HOME:-$HOME/.config}"
state_home="${XDG_STATE_HOME:-$HOME/.local/state}"

# fooyin scans <config>/fooyin/layouts for *.fyl at startup.
layouts_dir="$config_home/fooyin/layouts"
layout_file="$layouts_dir/classic-dark.fyl"

# fooyin keeps every setting in <state>/fooyin/fooyin.state; the library and the
# playlists live in the data directory, not here.
state_dir="$state_home/fooyin"

# Outside state_dir, because state_dir is what a new build removes.
build_stamp="$state_home/fooyin-classic-dark.build"

warn() { printf 'fooyin-classic-dark: %s\n' "$*" >&2; }
debug() { if [ -n "${FOOYIN_CLASSIC_DARK_DEBUG:-}" ]; then warn "$*"; fi; return 0; }

debug "config dir: $config_home"
debug "state dir:  $state_home"

# A rebuilt package gets a fresh state once, so a profile made before the theme
# existed still picks up its layout and palette. The stamp means this happens
# once per build rather than on every launch, so settings made afterwards last.
reset_state_for_build() {
  build="@buildId@"

  case "$state_dir" in
    "" | / | "$HOME" | "$HOME/")
      warn "refusing to reset $state_dir"
      return 0
      ;;
  esac

  if [ -f "$build_stamp" ] && [ "$(cat "$build_stamp" 2>/dev/null)" = "$build" ]; then
    debug "state: kept (build $build)"
    return 0
  fi

  if [ -d "$state_dir" ]; then
    debug "state: resetting $state_dir for build $build"
    if ! rm -rf "$state_dir"; then
      warn "cannot reset $state_dir - choose the Classic Dark layout by hand"
      return 0
    fi
  fi

  if mkdir -p "$state_home"; then
    printf '%s\n' "$build" >"$build_stamp" 2>/dev/null || true
  fi
}

# A layout is also a file the user may have edited, so a newer shipped copy
# replaces the installed one only while that file is still the copy we wrote.
# The stamp records what was written; an install from an older launcher has no
# stamp and is treated as ours once, so an upgrade still gets the new layout.
layout_stamp="$layouts_dir/.classic-dark.fyl.sha256"

sha_of() { sha256sum "$1" 2>/dev/null | cut -d' ' -f1; }

install_layout() {
  if ! mkdir -p "$layouts_dir"; then
    warn "cannot create $layouts_dir - check that it is not a read-only symlink"
    return 0
  fi

  shipped_sha="$(sha_of "@layoutFile@")"
  installed_sha="$(sha_of "$layout_file")"
  recorded_sha="$(cat "$layout_stamp" 2>/dev/null || true)"

  if [ -z "$installed_sha" ]; then
    if cp "@layoutFile@" "$layout_file"; then
      debug "installed $layout_file"
    else
      warn "cannot write $layout_file - the layout will not be installed"
    fi
  elif [ -n "$shipped_sha" ] && [ "$installed_sha" != "$shipped_sha" ] \
    && { [ -z "$recorded_sha" ] || [ "$recorded_sha" = "$installed_sha" ]; }; then
    if cp "@layoutFile@" "$layout_file"; then
      debug "updated $layout_file to the shipped layout"
    else
      warn "cannot update $layout_file - keeping the installed layout"
    fi
  elif [ "$installed_sha" != "$shipped_sha" ]; then
    debug "kept the edited $layout_file"
  fi

  # Only a file that matches the package is ours; recording an edited file
  # would make the next launch overwrite the user's changes.
  if [ -n "$shipped_sha" ] && [ "$(sha_of "$layout_file")" = "$shipped_sha" ]; then
    printf '%s\n' "$shipped_sha" >"$layout_stamp" 2>/dev/null || true
  fi

  debug "layout file: $layout_file ($(if [ -e "$layout_file" ]; then echo present; else echo missing; fi))"
}

reset_state_for_build
install_layout

# The active layout is a fooyin setting, normally written into fooyin.state. The
# patched player reads it from the environment when the state has no layout of
# its own, which is exactly the case after a reset. Picking another layout in
# fooyin stores that instead, so the variable never overrides a choice.
export FOOYIN_ACTIVE_LAYOUT="${FOOYIN_ACTIVE_LAYOUT:-Classic Dark}"

# The palette default is read from this file while the profile has no theme of
# its own, so a colour edit needs no rebuild of the player.
theme_file="@themeFile@"
if [ ! -r "$theme_file" ]; then
  warn "theme missing: $theme_file"
fi
export FOOYIN_THEME_FILE="${FOOYIN_THEME_FILE:-$theme_file}"

# The stylesheet cannot be passed as "-stylesheet <file>": fooyin parses argv
# with getopt_long before QApplication exists, which turns that into the short
# option bundle -s -t ... and aborts with "Only one player option can be used
# at a time." The patch reads the path from the environment instead.
stylesheet="@qss@"
if [ ! -r "$stylesheet" ]; then
  warn "stylesheet missing: $stylesheet"
fi
export FOOYIN_STYLESHEET="${FOOYIN_STYLESHEET:-$stylesheet}"
# Fusion is the widget style that honours a custom palette.
export QT_STYLE_OVERRIDE="${QT_STYLE_OVERRIDE:-fusion}"

debug "active layout: $FOOYIN_ACTIVE_LAYOUT"
debug "theme: $FOOYIN_THEME_FILE"
debug "stylesheet: $FOOYIN_STYLESHEET"
debug "exec: @fooyinBin@"

exec "@fooyinBin@" "$@"
