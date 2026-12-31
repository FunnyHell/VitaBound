#!/usr/bin/env bash
#
# Install / launch OpenStarbound inside the Vita3K emulator.
#
# Usage:
#   scripts/vita/run_vita3k.sh          install the .vpk (auto-boots afterwards)
#   scripts/vita/run_vita3k.sh run      launch the already installed title
#   scripts/vita/run_vita3k.sh check    only verify the emulator prerequisites
#
# Environment:
#   VITA3K_DIR  Vita3K AppDir (default: <repo>/../vita3k/squashfs-root)
#   DISPLAY     X11/Wayland display (default :0)

set -euo pipefail

HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT="$(cd "$HERE/../.." && pwd)"

VITA3K_DIR="${VITA3K_DIR:-$ROOT/../vita3k/squashfs-root}"
TITLE_ID="OSBD00001"
VPK="$ROOT/vita/OpenStarbound.vpk"
# Vita3K's writable filesystem lives here (data partitions ur0:, ux0:, ...).
VITA3K_DATA="${VITA3K_DATA:-$HOME/.local/share/Vita3K/Vita3K}"

export DISPLAY="${DISPLAY:-:0}"

check() {
  local rc=0
  if [ ! -x "$VITA3K_DIR/AppRun" ]; then
    echo "FAIL: Vita3K not found at $VITA3K_DIR (set VITA3K_DIR)" >&2
    rc=1
  else
    echo "ok:   Vita3K at $VITA3K_DIR"
  fi

  # vitaGL cannot compile a single shader without the SceShaccCg module;
  # vitaShaRK loads ur0:/data/libshacccg.suprx and fails vglInit otherwise.
  # On a real console this file is produced by ShaRKF00D.
  local shacccg="$VITA3K_DATA/ur0/data/libshacccg.suprx"
  if [ -f "$shacccg" ]; then
    echo "ok:   $shacccg ($(stat -c%s "$shacccg") bytes)"
  else
    echo "FAIL: $shacccg is missing - vitaGL will not start." >&2
    echo "      Run ShaRKF00D once on a real Vita (needs PSM Runtime 2.01), then copy" >&2
    echo "      ur0:data/libshacccg.suprx from the console to that path." >&2
    rc=1
  fi

  if [ -f "$VPK" ]; then
    echo "ok:   $VPK ($(stat -c%s "$VPK") bytes)"
  else
    echo "FAIL: $VPK not built (run scripts/vita/package_vpk.sh)" >&2
    rc=1
  fi

  return $rc
}

cmd="${1:-install}"
check || exit 1

case "$cmd" in
  check)
    ;;
  install)
    cd "$VITA3K_DIR"
    # Passing a .vpk installs it and auto-boots the title.
    exec ./AppRun -l 1 "$VPK"
    ;;
  run)
    cd "$VITA3K_DIR"
    exec ./AppRun -l 1 --frontend sdl -r "$TITLE_ID"
    ;;
  gui)
    cd "$VITA3K_DIR"
    exec ./AppRun -l 1 -a 1
    ;;
  *)
    echo "unknown command: $cmd (use: install | run | gui | check)" >&2
    exit 2
    ;;
esac
