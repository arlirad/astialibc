#!/bin/sh
# Cross-build this libc for Astia and install it into a sysroot.
#
#   ASTIA_ARCH          target architecture (x86_64 default, aarch64)
#   ASTIA_CROSS_BUILD   build directory (default: build/cross)
#   ASTIA_SYSROOT       install prefix (default: <build>/sysroot)
set -eu

root=$(CDPATH='' cd -- "$(dirname -- "$0")" && pwd)
build=${ASTIA_CROSS_BUILD:-$root/build/cross}
sysroot=${ASTIA_SYSROOT:-$build/sysroot}
arch=${ASTIA_ARCH:-x86_64}

case "$arch" in
    x86_64)
        toolchain=astia-x86_64-clang.cmake
        crt0=src/arch/x86_64/crt0.S
        target=${ASTIA_TARGET:-x86_64-unknown-elf}
        arch_flags=-mno-red-zone
        ;;
    aarch64)
        toolchain=astia-aarch64-clang.cmake
        crt0=src/arch/aarch64/crt0.S
        target=${ASTIA_TARGET:-aarch64-unknown-elf}
        arch_flags=-mno-outline-atomics
        ;;
    i686)
        toolchain=astia-i686-clang.cmake
        crt0=src/arch/i686/crt0.S
        target=${ASTIA_TARGET:-i686-linux-gnu}
        arch_flags=-mstackrealign
        # libc.so must carry the soft-arithmetic helpers itself: there is no
        # libgcc_s for this target.
        if [ -z "${ASTIA_LIBC_SHARED_BUILTINS:-}" ]; then
            resource=$(clang --target="$target" -print-resource-dir)
            ASTIA_LIBC_SHARED_BUILTINS=$(find "$resource" -name libclang_rt.builtins-i386.a -print -quit)
            export ASTIA_LIBC_SHARED_BUILTINS
        fi
        ;;
    mips)
        toolchain=astia-mips-clang.cmake
        crt0=src/arch/mips/crt0.S
        target=${ASTIA_TARGET:-mips-linux-gnu}
        arch_flags=-mabi=32
        ;;
    armv7)
        toolchain=astia-armv7-clang.cmake
        crt0=src/arch/armv7/crt0.S
        target=${ASTIA_TARGET:-armv7-linux-gnueabihf}
        arch_flags="-march=armv7-a -marm -mfloat-abi=soft"
        # libc.so must carry the EABI soft-arithmetic helpers itself:
        # there is no libgcc_s for this target.
        if [ -z "${ASTIA_LIBC_SHARED_BUILTINS:-}" ] &&
            command -v arm-none-eabi-gcc >/dev/null 2>&1; then
            ASTIA_LIBC_SHARED_BUILTINS=$(arm-none-eabi-gcc -print-libgcc-file-name)
            export ASTIA_LIBC_SHARED_BUILTINS
        fi
        ;;
    sparc)
        toolchain=astia-sparc-clang.cmake
        crt0=src/arch/sparc/crt0.S
        target=${ASTIA_TARGET:-sparc-linux-gnu}
        arch_flags=
        # libc.so must carry the libgcc soft-arithmetic helpers itself:
        # there is no libgcc_s for this target.
        if [ -z "${ASTIA_LIBC_SHARED_BUILTINS:-}" ] &&
            command -v sparc-elf-gcc >/dev/null 2>&1; then
            ASTIA_LIBC_SHARED_BUILTINS=$(sparc-elf-gcc -print-libgcc-file-name)
            export ASTIA_LIBC_SHARED_BUILTINS
        fi
        ;;
    mips64)
        toolchain=astia-mips64-clang.cmake
        crt0=src/arch/mips64/crt0.S
        target=${ASTIA_TARGET:-mips64-linux-gnuabi64}
        arch_flags=-mabi=64
        ;;
    sparc64)
        toolchain=astia-sparc64-clang.cmake
        crt0=src/arch/sparc64/crt0.S
        target=${ASTIA_TARGET:-sparc64-unknown-elf}
        arch_flags="-m64 -mcpu=v9"
        # libc.so must carry the libgcc soft-arithmetic helpers itself:
        # there is no libgcc_s for this target.
        if [ -z "${ASTIA_LIBC_SHARED_BUILTINS:-}" ] &&
            command -v sparc64-elf-gcc >/dev/null 2>&1; then
            ASTIA_LIBC_SHARED_BUILTINS=$(sparc64-elf-gcc -print-libgcc-file-name)
            export ASTIA_LIBC_SHARED_BUILTINS
        fi
        ;;
    *)
        echo "libc: unknown ASTIA_ARCH '$arch'" >&2
        exit 1
        ;;
esac

cmake -S "$root" -B "$build/libc" \
    -DCMAKE_TOOLCHAIN_FILE="$root/cmake/$toolchain" \
    -DASTIA_LIBC_SHARED_BUILTINS="${ASTIA_LIBC_SHARED_BUILTINS:-}" \
    -DASTIA_BUILD_TESTS=OFF \
    -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_INSTALL_PREFIX="$sysroot"
cmake --build "$build/libc" --parallel "${JOBS:-4}"
cmake --install "$build/libc"

# The startup object is part of the library's link interface: install it where
# userspace builds expect to find it.
clang=${CLANG:-clang}
"$clang" --target="$target" -ffreestanding -fno-builtin -fno-pic -fno-pie \
    -fno-stack-protector -fno-asynchronous-unwind-tables $arch_flags \
    -c "$root/$crt0" -o "$sysroot/lib/crt0.o"

echo "libc: installed into $sysroot"
