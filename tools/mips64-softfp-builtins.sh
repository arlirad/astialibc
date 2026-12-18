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
#
# Set MIPS64_SOFT_FLOAT=1 to build the archive for the soft-float N64 ABI
# (one FP ABI across userland when the kernel does not save FP context).
# Every object then carries "FP ABI: Soft float" in .MIPS.abiflags, which
# ld.lld checks against the consumers.
set -eu

gcc_src=${ASTIA_GCC_SRC:?set ASTIA_GCC_SRC to a GCC source tree (e.g. gcc-16.2.0)}
mips_gcc=${MIPS64_GCC:-mips64-elf-gcc}
ar=${AR:-llvm-ar}
out=${1:-build/mips64-softfp}
float_flags=
if [ "${MIPS64_SOFT_FLOAT:-0}" = 1 ]; then
    float_flags=-msoft-float
fi

mkdir -p "$out"

# The compiler-rt/libgcc set for N64: quad (tf), double (df) and single (sf)
# arithmetic and conversions.  libc references these from its stdlib and
# printf, and a partial set fails the ld.lld --no-allow-shlib-undefined link.
sources="addtf3 multf3 extenddftf2 trunctfdf2 fixunstfdi eqtf2 getf2 letf2 unordtf2
    floatunditf fixtfdi fixtfsi fixunstfsi trunctfsf2 extendsftf2 subtf3 divtf3 negtf2
    adddf3 subdf3 muldf3 divdf3 negdf2 extendsfdf2 fixdfsi fixdfdi fixunsdfsi fixunsdfdi
    floatsidf floatdidf floatunsidf floatundidf eqdf2 nedf2 ltdf2 ledf2 gtdf2 gedf2 unorddf2
    addsf3 subsf3 mulsf3 divsf3 negsf2 extendsfdf2 fixsfsi fixsfdi fixunssfsi fixunssfdi
    floatsisf floatdisf floatunsisf floatundisf eqsf2 nesf2 ltsf2 lesf2 gtsf2 gesf2 unordsf2"

objects=
for source in $sources; do
    [ -f "$gcc_src/libgcc/soft-fp/$source.c" ] || continue
    "$mips_gcc" -mabi=64 -march=mips64r2 -mabicalls $float_flags \
        -O2 -ffreestanding -fno-builtin \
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
