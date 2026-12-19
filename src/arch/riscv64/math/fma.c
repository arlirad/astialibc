/*
 * AArch64 fused multiply-add: one hardware instruction, so the result is
 * exactly rounded.  It lives in its own file because a definition of fma in
 * the same translation unit as a __builtin_fma use makes clang inline it
 * recursively and mark the surrounding path unreachable.
 */
#include <math.h>

double fma(double x, double y, double z) {
    double result;

    __asm__("fmadd.d %0, %1, %2, %3" : "=f"(result) : "f"(x), "f"(y), "f"(z));

    return result;
}
