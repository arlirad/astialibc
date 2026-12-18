#!/bin/sh
# Build the IBM double-double runtime archive for Astia's 32-bit PowerPC port.
#
# ppc32 long double is IBM double-double, but the powerpc-elf libgcc has no
# __gcc_q* helpers at all (GCC 16.2.0: nm shows none).  This compiles
# libgcc/config/rs6000/ibm-ldouble.c, which provides the complete set
# (__gcc_qadd/qsub/qmul/qdiv/qneg, the comparisons and the conversions), into
# libsoftfp-ppc32.a - the ppc32 analogue of the SPARC soft-quad archive.
#
#   GCC_SRC=/path/to/gcc-16.2.0 ./ppc32-softfp-ldouble.sh [output-archive]
#
# Source and license: GCC libgcc (LGPL-2.1-or-later with the GCC
# runtime-library exception), so the compiled objects may be linked into
# Astia images.
set -eu

root=$(CDPATH='' cd -- "$(dirname -- "$0")" && pwd)
gcc_src=${GCC_SRC:-/home/tymk/Projects/_prg/tools/cross/src/gcc-16.2.0}
root=$(CDPATH='' cd -- "$(dirname -- "$0")" && pwd)
source=$gcc_src/libgcc/config/rs6000/ibm-ldouble.c
# The TF-named conversions still needed after the DD switch: clang routes
# ibm128 <-> integer through _Float128, so the double-double-aware versions
# live in this repo.
convert=$root/ppc32-ldouble-convert.c
out=${1:-${OUT:-$(pwd)/libsoftfp-ppc32.a}}
clang=${CLANG:-clang}
work=${WORK:-$(dirname -- "$out")/ppc32-softfp}

if [ ! -f "$source" ]; then
    echo "ppc32-softfp: ibm-ldouble.c not found under $gcc_src" >&2
    exit 1
fi

mkdir -p "$work"

"$clang" --target=powerpc-unknown-elf -m32 -mbig-endian \
    -ffreestanding -fno-builtin -O2 \
    -c "$source" -o "$work/ibm-ldouble.o"

"$clang" --target=powerpc-unknown-elf -m32 -mbig-endian \
    -ffreestanding -fno-builtin -O2 \
    -c "$convert" -o "$work/ppc32-ldouble-convert.o"

llvm-ar rcs "$out" "$work/ibm-ldouble.o" "$work/ppc32-ldouble-convert.o"

echo "ppc32-softfp: built $out"
