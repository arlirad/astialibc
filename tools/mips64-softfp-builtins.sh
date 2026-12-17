#!/bin/sh
# Build the MIPS64 (N64) soft-float builtins archive that Astia userspace
# images need at link time.  There is no compiler-rt/libgcc for N64 in the
# usual cross setups, and the quad-precision helpers (__addtf3, __multf3,
# __extenddftf2, __trunctfdf2, __fixunstfdi, __eqtf2, __getf2, __letf2,
# __unordtf2) are referenced by libc's long-double stdlib code.
#
# Source and license: GCC libgcc's soft-fp implementation
# (libgcc/soft-fp/*.c plus libgcc/config/mips/sfp-machine.h), LGPL-2.1-or-later
# with the GCC runtime-library exception, so the compiled objects may be
# linked into Astia images.  GCC is used as the compiler because clang does
# not implement GCC's MIPS FCSR builtins (__builtin_mips_get_fcsr).
#
# Usage:
#   ASTIA_GCC_SRC=/path/to/gcc-16.2.0 \
#   MIPS64_GCC=mips64-elf-gcc \
#   ./tools/mips64-softfp-builtins.sh [output-dir]     (default build/mips64-softfp)
#
# The compiler must emit ELF64/N64 objects for -mabi=64 (verify with
# `mips64-elf-readelf -h <obj>` before trusting the archive).
set -eu

gcc_src=${ASTIA_GCC_SRC:?set ASTIA_GCC_SRC to a GCC source tree (e.g. gcc-16.2.0)}
mips_gcc=${MIPS64_GCC:-mips64-elf-gcc}
ar=${AR:-llvm-ar}
out=${1:-build/mips64-softfp}

mkdir -p "$out"

objects=
for source in addtf3 multf3 extenddftf2 trunctfdf2 fixunstfdi eqtf2 getf2 letf2 unordtf2; do
    "$mips_gcc" -mabi=64 -march=mips64r2 -mabicalls -O2 -ffreestanding -fno-builtin \
        -nostdinc \
        -I "$gcc_src/include" \
        -I "$gcc_src/libgcc" \
        -I "$gcc_src/libgcc/soft-fp" \
        -I "$gcc_src/libgcc/config/mips" \
        -D__libgcc_cmp_return__=SI \
        -c "$gcc_src/libgcc/soft-fp/$source.c" -o "$out/$source.o"
    objects="$objects $out/$source.o"
done

# shellcheck disable=SC2086
"$ar" rcs "$out/libsoftfp-n64.a" $objects
echo "built $out/libsoftfp-n64.a"
