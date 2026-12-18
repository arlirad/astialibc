/*
 * Behavioural checks for the shared portable math set.
 *
 * The source is included directly: a shared host libc never causes a
 * duplicate-symbol error, so these definitions simply preempt the host's and
 * the checks exercise the portable code.  Compiled with -fno-builtin so a
 * call is a call.  fma stays per-arch and is not checked here.
 */
#include "../../src/math/portable/math.c"

#include <math.h>
#include <stdio.h>

static int failures;

static void expect(int condition, const char* what) {
    if (!condition) {
        fprintf(stderr, "FAIL: %s\n", what);
        ++failures;
    }
}

int main(void) {
    /* Volatile inputs keep the compiler from folding the calls. */
    volatile float a = 3.25f;
    volatile float b = -3.25f;
    volatile float c = 8.5f;
    volatile float d = 2.5f;
    volatile float e = 3.5f;
    volatile float x = 3.0f;
    volatile float y = 4.0f;

    float whole = 0.0f;

    expect(modff(a, &whole) == 0.25f && whole == 3.0f, "modff positive");
    expect(modff(b, &whole) == -0.25f && whole == -3.0f, "modff negative");

    int exponent = -1;

    expect(frexpf(c, &exponent) == 0.53125f && exponent == 4, "frexpf 8.5");
    expect(frexpf(0.0f, &exponent) == 0.0f && exponent == 0, "frexpf zero");

    expect(isnan(acosf(2.0f)), "acosf outside the domain is NaN");
    expect(isnan(sqrtf(-1.0f)), "sqrtf of a negative is NaN");
    expect(isnan(logf(-1.0f)), "logf of a negative is NaN");
    expect(isinf(expf(1000.0f)) && expf(1000.0f) > 0.0f, "expf overflow is +Inf");
    expect(expf(-1000.0f) == 0.0f, "expf underflow is zero");
    expect(isinf(powf(10.0f, 1000.0f)), "powf overflow is Inf");
    expect(copysignf(3.0f, -0.0f) == -3.0f, "copysignf takes the sign");
    expect(fmaxf(NAN, 1.0f) == 1.0f, "fmaxf ignores NaN");
    expect(fminf(NAN, 1.0f) == 1.0f, "fminf ignores NaN");
    expect(rintf(d) == 2.0f, "rintf ties to even (2.5 -> 2)");
    expect(rintf(e) == 4.0f, "rintf ties to even (3.5 -> 4)");
    expect(fmodf(-7.5f, 2.0f) == -1.5f, "fmodf keeps the dividend sign");
    expect(hypotf(x, y) == 5.0f, "hypotf 3-4-5");

    expect(fabsl(-2.5L) == 2.5L, "fabsl");
    expect(copysignl(3.0L, -0.0L) == -3.0L, "copysignl takes the sign");
    expect(fmaxl(NAN, 1.0L) == 1.0L, "fmaxl ignores NaN");
    expect(sqrtl(9.0L) == 3.0L, "sqrtl evaluates the double algorithm");
    expect(fabsl(-0.0L) == 0.0L && !signbit(fabsl(-0.0L)), "fabsl(-0) is +0");
    expect(!signbit(fabsl(-NAN)), "fabsl(-NaN) clears the sign");
    expect(!signbit(copysignl(-0.0L, 0.0L)), "copysignl(-0, +0) is +0");
    expect(!signbit(fmaxl(0.0L, -0.0L)), "fmaxl prefers +0");
    expect(signbit(fminl(0.0L, -0.0L)), "fminl prefers -0");

    if (failures == 0)
        printf("all portable math behaviour checks passed\n");

    return failures != 0;
}
