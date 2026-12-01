#!/bin/sh
# Cross-build this libc for Astia and install it into a sysroot.
#
#   ASTIA_CROSS_BUILD   build directory (default: build/cross)
#   ASTIA_SYSROOT       install prefix (default: <build>/sysroot)
set -eu

root=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
build=${ASTIA_CROSS_BUILD:-$root/build/cross}
sysroot=${ASTIA_SYSROOT:-$build/sysroot}

cmake -S "$root" -B "$build/libc" \
    -DCMAKE_TOOLCHAIN_FILE="$root/cmake/astia-x86_64-clang.cmake" \
    -DASTIA_BUILD_TESTS=OFF \
    -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_INSTALL_PREFIX="$sysroot"
cmake --build "$build/libc" --parallel "${JOBS:-4}"
cmake --install "$build/libc"

echo "libc: installed into $sysroot"
