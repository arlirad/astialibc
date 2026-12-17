/*
 * Legacy SPARC soft-quad entry points.
 *
 * clang's 32-bit SPARC backend keeps the 128-bit IEEE quad long double of
 * the SPARC ABI, but lowers long-double operations to the historical _Q_*
 * libcall names.  The sparc-elf libgcc has no quad routines (its GCC long
 * double is 64-bit), so these symbols are supplied here, backed by the
 * soft-fp archive built by tools/sparc-softfp-quad.sh from GCC libgcc's
 * soft-fp sources.
 *
 * The wrappers use plain long double (TF mode on SPARC), so clang's own
 * ABI for the _Q_* calls -- long double arguments by reference, a hidden
 * return-buffer pointer, and integer results in %o0 -- matches the
 * definitions exactly.  The __*tf* entry points use the same TF-mode ABI.
 *
 * This file is part of the Astia C library and is distributed under the
 * GNU Lesser General Public License, version 2.1 or later.
 */

extern long double        __addtf3(long double, long double);
extern long double        __multf3(long double, long double);
extern long double        __divtf3(long double, long double);
extern long double        __extenddftf2(double);
extern double             __trunctfdf2(long double);
extern float              __trunctfsf2(long double);
extern unsigned long long __fixunstfdi(long double);
extern long double        __floatunditf(unsigned long long);

extern int __eqtf2(long double, long double);
extern int __netf2(long double, long double);
extern int __gttf2(long double, long double);
extern int __lttf2(long double, long double);
extern int __unordtf2(long double, long double);

long double _Q_add(long double first, long double second) {
    return __addtf3(first, second);
}

long double _Q_mul(long double first, long double second) {
    return __multf3(first, second);
}

long double _Q_div(long double first, long double second) {
    return __divtf3(first, second);
}

long double _Q_dtoq(double value) {
    return __extenddftf2(value);
}

double _Q_qtod(long double value) {
    return __trunctfdf2(value);
}

float _Q_qtos(long double value) {
    return __trunctfsf2(value);
}

unsigned long long _Q_qtoull(long double value) {
    return __fixunstfdi(value);
}

long double _Q_ulltoq(unsigned long long value) {
    return __floatunditf(value);
}

int _Q_feq(long double first, long double second) {
    return __eqtf2(first, second) == 0;
}

int _Q_fne(long double first, long double second) {
    return __netf2(first, second) != 0;
}

int _Q_fgt(long double first, long double second) {
    return __gttf2(first, second) > 0;
}

int _Q_flt(long double first, long double second) {
    return __lttf2(first, second) < 0;
}

/* The SPARC floating-point condition code: 0 equal, 1 less, 2 greater,
   3 unordered.  */
int _Q_cmp(long double first, long double second) {
    if (__unordtf2(first, second))
        return 3;

    if (__gttf2(first, second) > 0)
        return 2;

    if (__lttf2(first, second) < 0)
        return 1;

    return 0;
}
