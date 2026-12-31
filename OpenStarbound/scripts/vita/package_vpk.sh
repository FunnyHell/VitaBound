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

# Content ids are "<32 chars>-<8 hex>-<8 hex>".
CID_PREFIX="$TITLE_ID"
while [ "${#CID_PREFIX}" -lt 32 ]; do CID_PREFIX="${CID_PREFIX}0"; done
CID_PREFIX="${CID_PREFIX:0:32}"
CONTENT_ID="${CID_PREFIX}-00000001-00000001"

if [ ! -f "$ROOT/assets/packed.pak" ]; then
  echo "WARNING: assets/packed.pak is missing - only OpenStarbound's own assets" >&2
  echo "         will be packaged, the game will not find the base game data." >&2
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
  -s CONTENT_ID="$CONTENT_ID" \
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
