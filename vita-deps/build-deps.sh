#!/bin/bash
# Build zstd + re2 for PS Vita and install into vita-deps/install
set -e
export VITASDK=/home/red/Desktop/vitaBound/vitasdk
export PATH=$VITASDK/bin:$PATH
HERE=$(cd "$(dirname "$0")" && pwd)
SRC=$HERE/src
INSTALL=$HERE/install
TOOLCHAIN=$VITASDK/share/vita.toolchain.cmake

mkdir -p "$INSTALL"

# --- zstd ---
if [ ! -f "$INSTALL/lib/libzstd.a" ]; then
  echo "=== Building zstd ==="
  cmake -S "$SRC/zstd-1.5.6/build/cmake" -B "$SRC/zstd-build" \
    -DCMAKE_TOOLCHAIN_FILE="$TOOLCHAIN" \
    -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_INSTALL_PREFIX="$INSTALL" \
    -DBUILD_SHARED_LIBS=OFF \
    -DZSTD_BUILD_STATIC=ON \
    -DZSTD_BUILD_SHARED=OFF \
    -DZSTD_BUILD_PROGRAMS=OFF \
    -DZSTD_MULTITHREAD=OFF
  cmake --build "$SRC/zstd-build" --parallel $(nproc)
  cmake --install "$SRC/zstd-build"
fi

# --- re2 ---
if [ ! -f "$INSTALL/lib/libre2.a" ]; then
  echo "=== Building re2 ==="
  cmake -S "$SRC/re2-2021-11-01" -B "$SRC/re2-build" \
    -DCMAKE_TOOLCHAIN_FILE="$TOOLCHAIN" \
    -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_INSTALL_PREFIX="$INSTALL" \
    -DCMAKE_CXX_FLAGS="-O2 -DNDEBUG" \
    -DBUILD_SHARED_LIBS=OFF \
    -DRE2_BUILD_TESTING=OFF
  cmake --build "$SRC/re2-build" --parallel $(nproc)
  cmake --install "$SRC/re2-build"
fi

echo "=== Dependencies installed to $INSTALL ==="
ls -la "$INSTALL/lib" "$INSTALL/include" 2>/dev/null
