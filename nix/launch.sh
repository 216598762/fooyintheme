#!/usr/bin/env bash
# Seed fooyin's layout + active-layout state on first run, then start the
# patched binary with the Classic Dark stylesheet.
set -eu

config_home="${XDG_CONFIG_HOME:-$HOME/.config}"
state_home="${XDG_STATE_HOME:-$HOME/.local/state}"

# fooyin discovers every *.fyl in <config>/fooyin/layouts.
layouts_dir="$config_home/fooyin/layouts"
mkdir -p "$layouts_dir"
if [ ! -e "$layouts_dir/classic-dark.fyl" ]; then
  cp "@layoutFile@" "$layouts_dir/classic-dark.fyl"
fi

# The active layout lives in fooyin's state file; only set it if the user
# has not already chosen one.
state_dir="$state_home/fooyin"
state_file="$state_dir/fooyin.state"
if ! grep -qs '^ActiveLayout=' "$state_file"; then
  mkdir -p "$state_dir"
  if grep -qs '^\[Interface\]' "$state_file"; then
    sed -i '/^\[Interface\]/a ActiveLayout=Classic Dark' "$state_file"
  else
    printf '[Interface]\nActiveLayout=Classic Dark\n' >> "$state_file"
  fi
fi

# The stylesheet cannot be passed as "-stylesheet <file>": fooyin parses argv
# with getopt_long before QApplication exists, which turns that into the short
# option bundle -s -t ... and aborts with "Only one player option can be used
# at a time." The patch reads the path from the environment instead.
export FOOYIN_STYLESHEET="${FOOYIN_STYLESHEET:-@qss@}"
# Fusion is the widget style that honours a custom palette.
export QT_STYLE_OVERRIDE="${QT_STYLE_OVERRIDE:-fusion}"

exec "@fooyinBin@" "$@"
