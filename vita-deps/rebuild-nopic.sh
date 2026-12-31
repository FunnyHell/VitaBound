#!/bin/bash
# Rebuild zstd + re2 as non-PIC static libraries.
# vita-elf-create rejects the R_ARM_BASE_PREL / R_ARM_GOT_BREL relocations that
# PIC code leaves behind in the final ELF (it only understands a fixed set of
# ARM relocation types), and a static Vita executable does not need PIC anyway.
set -e
export VITASDK=/home/red/Desktop/vitaBound/vitasdk
export PATH="$VITASDK/bin:$PATH"
HERE="$(cd "$(dirname "$0")" && pwd)"
SRC="$HERE/src"
INSTALL="$HERE/install"
TOOLCHAIN="$VITASDK/share/vita.toolchain.cmake"

rm -f "$INSTALL/lib/libzstd.a" "$INSTALL/lib/libre2.a"

echo "=== Building zstd (no PIC) ==="
cmake -S "$SRC/zstd-1.5.6/build/cmake" -B "$SRC/zstd-build" \
  -DCMAKE_TOOLCHAIN_FILE="$TOOLCHAIN" \
  -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_INSTALL_PREFIX="$INSTALL" \
  -DCMAKE_POSITION_INDEPENDENT_CODE=OFF \
  -DCMAKE_C_FLAGS="-fno-pic -fno-pie" \
  -DBUILD_SHARED_LIBS=OFF \
  -DZSTD_BUILD_STATIC=ON \
  -DZSTD_BUILD_SHARED=OFF \
  -DZSTD_BUILD_PROGRAMS=OFF \
  -DZSTD_MULTITHREAD=OFF
cmake --build "$SRC/zstd-build" --parallel "$(nproc)"
cmake --install "$SRC/zstd-build"

echo "=== Building re2 (no PIC) ==="
cmake -S "$SRC/re2-2021-11-01" -B "$SRC/re2-build" \
  -DCMAKE_TOOLCHAIN_FILE="$TOOLCHAIN" \
  -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_INSTALL_PREFIX="$INSTALL" \
  -DCMAKE_POSITION_INDEPENDENT_CODE=OFF \
  -DCMAKE_C_FLAGS="-fno-pic -fno-pie" \
  -DCMAKE_CXX_FLAGS="-O2 -DNDEBUG -fno-pic -fno-pie" \
  -DBUILD_SHARED_LIBS=OFF \
  -DRE2_BUILD_TESTING=OFF
cmake --build "$SRC/re2-build" --parallel "$(nproc)"
cmake --install "$SRC/re2-build"

echo "=== checking for GOT relocations ==="
for lib in "$INSTALL/lib/libzstd.a" "$INSTALL/lib/libre2.a"; do
  n=$(arm-vita-eabi-readelf -W -r "$lib" 2>/dev/null | grep -c "R_ARM_GOT_BREL\|R_ARM_BASE_PREL" || true)
  echo "$(basename "$lib"): GOT relocs = $n"
done
