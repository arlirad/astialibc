#!/bin/sh
# Build the MIPS32 O32 runtime archive that Astia userspace images need at
# link time.  There is no compiler-rt/libgcc builtins archive for O32 in the
# usual cross setups, and Astia's MIPS libc.so is a PIC/abicalls shared object:
# every member of this archive must be position independent and must not
# assume the non-abicalls $gp convention.
#
# The archive carries:
#   - soft-fp floating point helpers from GCC's libgcc/soft-fp (currently the
#     double <-> 64-bit integer conversions libc.so needs),
#   - 64-bit integer division helpers (__divdi3, __moddi3, __udivdi3) from
#     tools/mips32-runtime/div64.c,
#   - 8-byte atomic helpers from tools/mips32-runtime/atomic.c, which MIPS32
#     (32-bit LL/SC) cannot provide inline.
#
# Source and license: the floating point helpers are compiled from GCC
# libgcc's soft-fp implementation (libgcc/soft-fp/*.c plus
# libgcc/config/mips/sfp-machine.h), LGPL-2.1-or-later with the GCC
# runtime-library exception, so the compiled objects may be linked into
# Astia images.  GCC is used as the compiler because clang does not
# implement GCC's MIPS FCSR builtins (__builtin_mips_get_fcsr).  The integer
# and atomic helpers are Astia libc code (see LICENSE).
#
# Usage:
#   ASTIA_GCC_SRC=/path/to/gcc-16.2.0 \
#   MIPS32_GCC=mips-elf-gcc \
#   ./tools/mips32-softfp-builtins.sh [output-dir]   (default build/mips32-softfp)
#
# The compiler must emit ELF32/O32 big-endian objects for -mabi=32 (verify
# with `mips-elf-readelf -h <obj>`; the flags must read o32 and pic).
set -eu

root=$(CDPATH='' cd -- "$(dirname -- "$0")/.." && pwd)
gcc_src=${ASTIA_GCC_SRC:?set ASTIA_GCC_SRC to a GCC source tree (e.g. gcc-16.2.0)}
mips_gcc=${MIPS32_GCC:-mips-elf-gcc}
ar=${AR:-llvm-ar}
objcopy=${OBJCOPY:-llvm-objcopy}
out=${1:-$root/build/mips32-softfp}

# -mabicalls + -fPIC: SVR4 PIC calling convention ($t9 calls, $gp from
# _gp_disp) so the objects can live in libc.so.  -G0 keeps GCC from trying
# small-data accesses, which are not usable with abicalls.  -march=mips32r2
# matches the Astia MIPS kernel port (LL/SC, no 64-bit LL/SC).
common_flags="-mabi=32 -march=mips32r2 -EB -mabicalls -fPIC -G0 -O2 -ffreestanding -fno-builtin"

# Soft-fp helpers referenced by libc.so.  Extend this list when libc starts
# using another floating point conversion or operation that O32 cannot do in
# hardware.
softfp_sources="fixunsdfdi floatdidf floatundidf"

mkdir -p "$out"

objects=
for source in $softfp_sources; do
    # shellcheck disable=SC2086
    "$mips_gcc" $common_flags -nostdinc \
        -I "$gcc_src/include" \
        -I "$gcc_src/libgcc" \
        -I "$gcc_src/libgcc/soft-fp" \
        -I "$gcc_src/libgcc/config/mips" \
        -D__libgcc_cmp_return__=SI \
        -c "$gcc_src/libgcc/soft-fp/$source.c" -o "$out/$source.o"
    objects="$objects $out/$source.o"
done

for source in div64 atomic; do
    # The atomic entry points are compiler builtins with slightly different
    # prototypes than the libgcc ABI definitions here; the ABI is what matters.
    # shellcheck disable=SC2086
    "$mips_gcc" $common_flags -Wno-builtin-declaration-mismatch \
        -c "$root/tools/mips32-runtime/$source.c" -o "$out/$source.o"
    objects="$objects $out/$source.o"
done

# lld's MIPS port rejects GCC's local STT_FILE symbols ("symbol (N) has
# invalid binding: 0"), and the libc.so link goes through ld.lld.  The FILE
# symbols carry no code, so drop them before archiving.
for object in $objects; do
    "$objcopy" --wildcard --strip-symbol='*.c' "$object"
done

# shellcheck disable=SC2086
"$ar" rcsD "$out/libsoftfp-mips32.a" $objects

echo "built $out/libsoftfp-mips32.a"
