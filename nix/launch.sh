#!/usr/bin/env bash
# Install the Classic Dark layout, make it fooyin's active layout once, then
# start the patched fooyin with the Classic Dark stylesheet.
#
# Run with FOOYIN_CLASSIC_DARK_DEBUG=1 to see what this script resolved.
set -u

config_home="${XDG_CONFIG_HOME:-$HOME/.config}"
state_home="${XDG_STATE_HOME:-$HOME/.local/state}"

# fooyin scans <config>/fooyin/layouts for *.fyl at startup.
layouts_dir="$config_home/fooyin/layouts"
layout_file="$layouts_dir/classic-dark.fyl"

# The active layout name is Interface/ActiveLayout in fooyin.state.
state_dir="$state_home/fooyin"
state_file="$state_dir/fooyin.state"

# Written once the layout has been activated, so that choosing another layout
# in fooyin's Layout menu is not overwritten on the next launch. Delete it to
# have Classic Dark activated again.
marker="$state_dir/classic-dark-applied"

warn() { printf 'fooyin-classic-dark: %s\n' "$*" >&2; }
debug() { if [ -n "${FOOYIN_CLASSIC_DARK_DEBUG:-}" ]; then warn "$*"; fi; return 0; }

debug "config dir: $config_home"
debug "state dir:  $state_home"

if ! mkdir -p "$layouts_dir"; then
  warn "cannot create $layouts_dir - check that it is not a read-only symlink"
elif [ ! -e "$layout_file" ]; then
  if cp "@layoutFile@" "$layout_file"; then
    debug "installed $layout_file"
  else
    warn "cannot write $layout_file - the layout will not be installed"
  fi
fi
debug "layout file: $layout_file ($(if [ -e "$layout_file" ]; then echo present; else echo missing; fi))"

# A state file naming a layout that does not exist makes fooyin fall back to its
# built-in layout without saying so, which is why this is written once by us
# rather than relying on the setting being unset.
if [ -e "$layout_file" ] && [ ! -e "$marker" ] && mkdir -p "$state_dir"; then
  if [ -r "$state_file" ] || [ ! -e "$state_file" ]; then
    tmp="$(mktemp "$state_dir/.fooyin.state.XXXXXX")" || tmp=""
    if [ -n "$tmp" ]; then
      if [ -f "$state_file" ]; then
        # Replace ActiveLayout wherever it is, inserting it into [Interface].
        awk '
          /^\[/ {
            if ($0 == "[Interface]") {
              print
              if (!seen) { print "ActiveLayout=Classic Dark"; seen = 1 }
              next
            }
          }
          /^ActiveLayout=/ { next }
          { print }
          END {
            if (!seen) { print ""; print "[Interface]"; print "ActiveLayout=Classic Dark" }
          }
        ' "$state_file" >"$tmp" || { rm -f "$tmp"; tmp=""; }
      else
        printf '[Interface]\nActiveLayout=Classic Dark\n' >"$tmp"
      fi
      if [ -n "$tmp" ] && mv -f "$tmp" "$state_file"; then
        : >"$marker"
        debug "active layout: Classic Dark"
      elif [ -n "$tmp" ]; then
        rm -f "$tmp"
      fi
    fi
  else
    warn "cannot read $state_file - leaving the active layout alone"
  fi
elif [ -e "$marker" ]; then
  debug "active layout: left alone (already applied once)"
fi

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

debug "stylesheet: $FOOYIN_STYLESHEET"
debug "exec: @fooyinBin@"

exec "@fooyinBin@" "$@"
