/*
 * 64-bit integer division helpers for MIPS32 O32.
 *
 * MIPS O32 has 32-bit registers, so the compiler lowers 64-bit division to
 * the libgcc entry points __divdi3, __moddi3 and __udivdi3.  Astia's MIPS
 * userspace has no libgcc, so the helpers libc.so needs are part of the
 * runtime archive built by tools/mips32-softfp-builtins.sh.
 *
 * The algorithm is restoring long division on 64-bit values.  The remainder
 * is kept below the divisor, so shifting it left may carry out of bit 63;
 * that carry is remembered and forces the subtraction, which stays correct
 * modulo 2^64 because the true remainder fits in 64 bits.
 *
 * This is Astia libc code; see LICENSE.
 */

typedef unsigned long long u64;
typedef long long          s64;

static u64 udivmod64(u64 numerator, u64 denominator, u64* remainder) {
    u64 quotient = 0;
    u64 rest     = 0;
    int bit;

    if (denominator == 0) {
        /* libgcc traps here; the hardware would raise an exception.  Astia
         * never reaches this through the helpers, so stay total and return
         * the wrapped result instead of depending on a trap instruction. */
        if (remainder != 0)
            *remainder = numerator;

        return 0;
    }

    for (bit = 63; bit >= 0; bit--) {
        const u64 carry = rest >> 63;

        rest = (rest << 1) | ((numerator >> bit) & 1);
        quotient <<= 1;

        if (carry != 0 || rest >= denominator) {
            rest -= denominator;
            quotient |= 1;
        }
    }

    if (remainder != 0)
        *remainder = rest;

    return quotient;
}

u64 __udivdi3(u64 numerator, u64 denominator) {
    return udivmod64(numerator, denominator, 0);
}

s64 __divdi3(s64 numerator, s64 denominator) {
    const int negative = (numerator < 0) != (denominator < 0);
    const u64 ua       = numerator < 0 ? -(u64) numerator : (u64) numerator;
    const u64 ub       = denominator < 0 ? -(u64) denominator : (u64) denominator;
    const u64 q        = udivmod64(ua, ub, 0);

    return (s64) (negative ? -q : q);
}

s64 __moddi3(s64 numerator, s64 denominator) {
    const int negative = numerator < 0;
    const u64 ua       = negative ? -(u64) numerator : (u64) numerator;
    const u64 ub       = denominator < 0 ? -(u64) denominator : (u64) denominator;
    u64       r;

    udivmod64(ua, ub, &r);

    return (s64) (negative ? -r : r);
}
