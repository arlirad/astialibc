#!/bin/sh
# Build the compiler-rt builtins archive for the PSP target (mipsel):
# soft-float double/single arithmetic and 64-bit integer helpers
# (__adddf3, __divdi3, __udivdi3, ...).  There is no mipsel libgcc or
# compiler-rt package to take them from.
#
# Usage:
#   ./tools/mipsel-builtins.sh <compiler-rt/lib/builtins> [output-dir]
#
# The first argument is the lib/builtins directory of an llvm-project source
# tree matching the clang in use (e.g. llvm-project-23.1.7.src).  The output
# is <output-dir>/libclang_rt.builtins-mipsel.a (default build/mipsel-builtins).
#
# The source list is compiler-rt's GENERIC_SOURCES minus the 128-bit (ti)
# helpers, which need __int128, and the Darwin/trampoline/OS files.  Atomics
# and emulated TLS are not here: libc provides __atomic_*_8 and
# __emutls_get_address for this target.
set -eu

src=${1:?usage: $0 <compiler-rt/lib/builtins> [output-dir]}
root=$(CDPATH='' cd -- "$(dirname -- "$0")/.." && pwd)
out=${2:-$root/build/mipsel-builtins}
clang=${CLANG:-clang}
ar=${AR:-llvm-ar}

[ -f "$src/int_lib.h" ] || { echo "$src does not look like compiler-rt/lib/builtins" >&2; exit 1; }

flags="--target=mipsel-linux-gnu -march=mips2 -mabi=32 -EL -msoft-float
    -mno-check-zero-division -mno-abicalls -mno-gpopt -fno-pic -femulated-tls
    -O2 -ffreestanding -fno-builtin -fno-stack-protector
    -fno-asynchronous-unwind-tables -fvisibility=hidden -nostdinc
    -isystem $($clang -print-resource-dir)/include"

sources="absvdi2 absvsi2 adddf3 addsf3 addvdi3 addvsi3 ashldi3 ashrdi3
    bswapdi2 bswapsi2 clzdi2 clzsi2 cmpdi2 comparedf2 comparesf2 ctzdi2 ctzsi2
    divdc3 divdf3 divdi3 divmoddi4 divmodsi4 divsc3 divsf3 divsi3
    extendsfdf2 extendhfsf2 extendhfdf2 ffsdi2 ffssi2
    fixdfdi fixdfsi fixsfdi fixsfsi fixunsdfdi fixunsdfsi fixunssfdi fixunssfsi
    floatdidf floatdisf floatsidf floatsisf floatundidf floatundisf floatunsidf
    floatunsisf fp_mode int_util lshrdi3 moddi3 modsi3 muldc3 muldf3 muldi3
    mulodi4 mulosi4 mulsc3 mulsf3 mulvdi3 mulvsi3 negdf2 negdi2 negsf2 negvdi2
    negvsi2 paritydi2 paritysi2 popcountdi2 popcountsi2 powidf2 powisf2
    subdf3 subsf3 subvdi3 subvsi3 truncdfhf2 truncdfsf2 truncsfhf2 ucmpdi2
    udivdi3 udivmoddi4 udivmodsi4 udivsi3 umoddi3 umodsi3"

rm -rf "$out/obj"
mkdir -p "$out/obj"
objects=
for source in $sources; do
    # shellcheck disable=SC2086
    "$clang" $flags -c "$src/$source.c" -o "$out/obj/$source.o"
    objects="$objects $out/obj/$source.o"
done

rm -f "$out/libclang_rt.builtins-mipsel.a"
# shellcheck disable=SC2086
"$ar" rcsD "$out/libclang_rt.builtins-mipsel.a" $objects
echo "built $out/libclang_rt.builtins-mipsel.a"
