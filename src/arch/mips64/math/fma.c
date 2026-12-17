/*
 * Fused multiply-add for MIPS64.
 *
 * N64 long double is IEEE binary128 (soft-float), so the product and the
 * sum are evaluated with far more precision than double and rounded once
 * on conversion.  This is the same approach the x86 implementation takes
 * with x87 extended precision; it is not bit-exactly a fused operation in
 * every corner, but it is much closer than x*y+z in double.
 */
double fma(double x, double y, double z) {
    return (double) ((long double) x * (long double) y + (long double) z);
}

float fmaf(float x, float y, float z) {
    return (float) ((long double) x * (long double) y + (long double) z);
}
