#!/bin/sh
# Build the soft-quad runtime archive for Astia's 32-bit SPARC port.
#
# clang for SPARC keeps the SPARC ABI's 128-bit IEEE quad long double, but
# lowers long-double operations to the historical _Q_* libcall names.  The
# sparc-elf libgcc has no quad routines (its GCC long double is 64-bit), so
# libc.so needs this archive in addition to libgcc.
#
# Source and license: GCC libgcc's soft-fp implementation
# (libgcc/soft-fp/*.c and *.h), LGPL-2.1-or-later with the GCC
# runtime-library exception, so the compiled objects may be linked into
# Astia images.  GCC is used from an unmodified source tree; the SPARC
# machine description is src/arch/sparc/math/sfp-machine.h in this repo.
#
# Sources compiled (all under libgcc/soft-fp/):
#   addtf3.c       __addtf3          _Q_add
#   multf3.c       __multf3          _Q_mul
#   divtf3.c       __divtf3          _Q_div
#   extenddftf2.c  __extenddftf2     _Q_dtoq
#   trunctfdf2.c   __trunctfdf2     _Q_qtod
#   trunctfsf2.c   __trunctfsf2     _Q_qtos
#   fixunstfdi.c   __fixunstfdi     _Q_qtoull
#   floatunditf.c  __floatunditf     _Q_ulltoq
#   eqtf2.c        __eqtf2/__netf2   _Q_feq/_Q_fne
#   getf2.c        __getf2/__gttf2   _Q_fgt/_Q_cmp
#   letf2.c        __letf2/__lttf2   _Q_flt/_Q_cmp
#   unordtf2.c     __unordtf2       _Q_cmp
#
# The _Q_* wrappers themselves live in src/arch/sparc/math/quad_helpers.c.
#
# Usage:
#   ASTIA_GCC_SRC=/path/to/gcc-16.2.0 \
#   ./tools/sparc-softfp-quad.sh [output-dir]     (default build/sparc-softfp)
set -eu

gcc_src=${ASTIA_GCC_SRC:?set ASTIA_GCC_SRC to a GCC source tree (e.g. gcc-16.2.0)}
cc=${CC:-clang}
target=${SPARC_TARGET:-sparc-linux-gnu}
ar=${AR:-llvm-ar}
out=${1:-build/sparc-softfp}

root=$(CDPATH='' cd -- "$(dirname -- "$0")/.." && pwd)
resource=$("$cc" --target="$target" -print-resource-dir)

mkdir -p "$out"

sources="addtf3 multf3 divtf3 extenddftf2 trunctfdf2 trunctfsf2 \
         fixunstfdi floatunditf eqtf2 getf2 letf2 unordtf2"

objects=
for source in $sources; do
    "$cc" --target="$target" -std=gnu11 -O2 -ffreestanding -fno-builtin \
        -fno-stack-protector -fvisibility=hidden -mcpu=v8 \
        -Wno-shift-count-negative \
        -nostdinc \
        -isystem "$resource/include" \
        -I "$root/src/arch/sparc/math" \
        -I "$gcc_src/include" \
        -I "$gcc_src/libgcc" \
        -I "$gcc_src/libgcc/soft-fp" \
        -c "$gcc_src/libgcc/soft-fp/$source.c" -o "$out/$source.o"
    objects="$objects $out/$source.o"
done

# shellcheck disable=SC2086
"$ar" rcs "$out/libsoftfp-quad-sparc.a" $objects
echo "built $out/libsoftfp-quad-sparc.a"
