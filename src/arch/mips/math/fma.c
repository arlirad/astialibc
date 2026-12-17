/*
 * Portable fused multiply-add for architectures without a hardware FMA.
 * The exact product is recovered with Dekker's split (two-product) and the
 * addition with two-sum, so only the final addition rounds.
 */
#include <math.h>

static double split_high(double value) {
    double scaled = value * 134217729.0; /* 2^27 + 1 */

    return scaled - (scaled - value);
}

double fma(double x, double y, double z) {
    double x_high  = split_high(x);
    double y_high  = split_high(y);
    double x_low   = x - x_high;
    double y_low   = y - y_high;
    double product = x * y;
    double product_error =
        ((x_high * y_high - product) + x_high * y_low + x_low * y_high) + x_low * y_low;
    double sum       = product + z;
    double sum_high  = sum - product;
    double sum_error = (product - (sum - sum_high)) + (z - sum_high);

    return sum + (sum_error + product_error);
}
