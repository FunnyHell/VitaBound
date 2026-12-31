#!/usr/bin/env bash
#
# Packages the cross compiled OpenStarbound ELF into a .vpk that can be
# installed on a PS Vita (or loaded by Vita3K).
#
# Usage:
#   scripts/vita/package_vpk.sh [build-dir] [output-dir]
#
# Environment:
#   VITASDK   - vitasdk install prefix (defaults to ../../vitasdk next to the repo)
#   TITLE_ID  - 9 character title id (default OSBD00001)

set -euo pipefail

HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT="$(cd "$HERE/../.." && pwd)"

BUILD_DIR="${1:-$ROOT/build-vita}"
OUT_DIR="${2:-$ROOT/vita}"

if [ -z "${VITASDK:-}" ]; then
  if [ -d "$ROOT/../vitasdk" ]; then
    export VITASDK="$(cd "$ROOT/../vitasdk" && pwd)"
  else
    echo "VITASDK is not set" >&2
    exit 1
  fi
fi
export PATH="$VITASDK/bin:$PATH"

TITLE_ID="${TITLE_ID:-OSBD00001}"
TITLE="${TITLE:-OpenStarbound}"

ELF=""
for candidate in "$ROOT/dist/starbound" "$BUILD_DIR/client/starbound" "$BUILD_DIR/starbound"; do
  if [ -f "$candidate" ]; then ELF="$candidate"; break; fi
done
if [ -z "$ELF" ]; then
  echo "starbound ELF not found (looked in dist/ and $BUILD_DIR/client) - build first" >&2
  exit 1
fi

# No CONTENT_ID in param.sfo on purpose. VitaShell copies that field into
# head.bin as is, and without it writes a valid
# "EP9000-<TITLE_ID>_00-0000000000000000" by itself. A malformed content id
# makes the promoter derive a wrong title id, leaves a broken entry in the app
# database and the install fails with 0x80101104.
APP_VER="${APP_VER:-01.00}"

if [ ! -f "$ROOT/assets/packed.pak" ]; then
  echo "NOTE: assets/packed.pak is not packaged. Copy packed.pak from the game" >&2
  echo "      to ux0:/data/OpenStarbound/assets/ (on the Vita, or the same path" >&2
  echo "      under Vita3K's ux0), the game does not start without it." >&2
fi

rm -rf "$OUT_DIR"
mkdir -p "$OUT_DIR/sce_sys"

echo "==> ELF -> velf -> eboot.bin"
# 38MB of debug info is pointless inside a vpk; keep the original intact.
cp "$ELF" "$OUT_DIR/starbound.elf"
arm-vita-eabi-strip --strip-debug "$OUT_DIR/starbound.elf" 2>/dev/null || true
ELF="$OUT_DIR/starbound.elf"
vita-elf-create "$ELF" "$OUT_DIR/eboot.velf"
vita-make-fself "$OUT_DIR/eboot.velf" "$OUT_DIR/eboot.bin"

echo "==> param.sfo"
vita-mksfoex \
  -s TITLE_ID="$TITLE_ID" \
  -s TITLE="$TITLE" \
  -s APP_VER="$APP_VER" \
  -s VERSION="$APP_VER" \
  -d ATTRIBUTE2=12 \
  -d PARENTAL_LEVEL=1 \
  -d STANDBY_ENABLED=1 \
  -d AUTO_SUSPEND=1 \
  "$TITLE" "$OUT_DIR/sce_sys/param.sfo"

echo "==> staging data"
cp "$HERE/sbinit.config" "$OUT_DIR/sbinit.config"
cp -r "$ROOT/assets" "$OUT_DIR/assets"

echo "==> OpenStarbound.vpk"
vita-pack-vpk \
  -s "$OUT_DIR/sce_sys/param.sfo" \
  -b "$OUT_DIR/eboot.bin" \
  -a "$OUT_DIR/sbinit.config=sbinit.config" \
  -a "$OUT_DIR/assets=assets" \
  "$OUT_DIR/OpenStarbound.vpk"

ls -la "$OUT_DIR/OpenStarbound.vpk"
