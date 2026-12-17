/*
 * Portable fused multiply-add for architectures without a hardware FMA.
 *
 * The operands are scaled by powers of two so Dekker's split (two-product)
 * and the product never overflow or underflow, the product error is exact,
 * and the addition with z uses two-sum.  Only the final addition rounds, in
 * the normal range.  When z cannot be expressed at the product's scale it
 * dominates (or is dominated by) the product and the corresponding operand
 * is returned: cancellation between operands more than about 1000 binary
 * exponents apart is not represented.  The last bit is not guaranteed to be
 * correctly rounded (the error terms are rounded once before the rescale).
 */
#include <math.h>

static double split_high(double value) {
    double scaled = value * 134217729.0; /* 2^27 + 1 */

    return scaled - (scaled - value);
}

double fma(double x, double y, double z) {
    if (!isfinite(x) || !isfinite(y) || !isfinite(z) || x == 0.0 || y == 0.0)
        return x * y + z;

    int    x_exp;
    int    y_exp;
    double x_frac = frexp(x, &x_exp);
    double y_frac = frexp(y, &y_exp);
    int    scale  = x_exp + y_exp;

    /* Both fractions are in [0.5, 1): the split and the product are safe. */
    double x_high  = split_high(x_frac);
    double y_high  = split_high(y_frac);
    double x_low   = x_frac - x_high;
    double y_low   = y_frac - y_high;
    double product = x_frac * y_frac;
    double error =
        ((x_high * y_high - product) + x_high * y_low + x_low * y_high) + x_low * y_low;

    /* Bring z to the product's scale. */
    double scaled_z = ldexp(z, -scale);

    if (isinf(scaled_z))
        return z; /* |z| is beyond the product's rounding boundary */

    if (scaled_z == 0.0)
        return ldexp(product + error, scale); /* the product dominates z */

    double sum       = product + scaled_z;
    double sum_high  = sum - product;
    double sum_error = (product - (sum - sum_high)) + (scaled_z - sum_high);

    return ldexp(sum + (sum_error + error), scale);
}
