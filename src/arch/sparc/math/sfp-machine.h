/* Soft-fp machine description for Astia's 32-bit SPARC V8 port.
 *
 * Consumed only by tools/sparc-softfp-quad.sh, which builds the legacy
 * _Q_* soft-quad runtime from GCC libgcc's soft-fp sources.
 *
 * The integer primitives are written in C instead of pulling in GCC's
 * longlong.h: its SPARC inline assembly trips clang's inline-asm checking
 * (-Winvalid-gnu-asm-cast) and its count_leading_zeros drags in __clzsi2.
 * SPARC V8 supplies umul (32x32->64) and udiv (64/32), which clang expands
 * from these plain 64-bit operations.
 *
 * Word layout, NaN encoding and rounding/tininess follow the SPARC ABI and
 * glibc's sysdeps/sparc/sparc32/sfp-machine.h.
 *
 * Copyright (C) 1997-2026 Free Software Foundation, Inc.
 *
 * This file is part of the Astia C library.  It is derived from the GNU C
 * Library's and GCC's soft-fp machine descriptions, distributed under the
 * GNU Lesser General Public License, version 2.1 or later, together with
 * GCC's runtime-library exception (https://www.gnu.org/licenses/).
 */

#define _FP_W_TYPE_SIZE 32
#define _FP_W_TYPE unsigned int
#define _FP_WS_TYPE signed int
#define _FP_I_TYPE int

#define umul_ppmm(w1, w0, u, v)                                       \
    do {                                                              \
        unsigned long long __p =                                      \
            (unsigned long long) (_FP_W_TYPE) (u) * (_FP_W_TYPE) (v); \
        (w0) = (unsigned int) __p;                                    \
        (w1) = (unsigned int) (__p >> 32);                            \
    } while (0)

#define udiv_qrnnd(q, r, n1, n0, d)                                             \
    do {                                                                        \
        unsigned long long __n =                                                \
            ((unsigned long long) (_FP_W_TYPE) (n1) << 32) | (_FP_W_TYPE) (n0); \
        (q) = (unsigned int) (__n / (_FP_W_TYPE) (d));                          \
        (r) = (unsigned int) (__n % (_FP_W_TYPE) (d));                          \
    } while (0)

#define add_ssaaaa(sh, sl, ah, al, bh, bl)                                      \
    do {                                                                        \
        unsigned long long __a =                                                \
            ((unsigned long long) (_FP_W_TYPE) (ah) << 32) | (_FP_W_TYPE) (al); \
        unsigned long long __b =                                                \
            ((unsigned long long) (_FP_W_TYPE) (bh) << 32) | (_FP_W_TYPE) (bl); \
        unsigned long long __s = __a + __b;                                     \
        (sh)                   = (unsigned int) (__s >> 32);                    \
        (sl)                   = (unsigned int) __s;                            \
    } while (0)

#define sub_ddmmss(sh, sl, ah, al, bh, bl)                                      \
    do {                                                                        \
        unsigned long long __a =                                                \
            ((unsigned long long) (_FP_W_TYPE) (ah) << 32) | (_FP_W_TYPE) (al); \
        unsigned long long __b =                                                \
            ((unsigned long long) (_FP_W_TYPE) (bh) << 32) | (_FP_W_TYPE) (bl); \
        unsigned long long __s = __a - __b;                                     \
        (sh)                   = (unsigned int) (__s >> 32);                    \
        (sl)                   = (unsigned int) __s;                            \
    } while (0)

#define _FP_MUL_MEAT_S(R, X, Y) _FP_MUL_MEAT_1_wide(_FP_WFRACBITS_S, R, X, Y, umul_ppmm)
#define _FP_MUL_MEAT_D(R, X, Y) _FP_MUL_MEAT_2_wide(_FP_WFRACBITS_D, R, X, Y, umul_ppmm)
#define _FP_MUL_MEAT_Q(R, X, Y) _FP_MUL_MEAT_4_wide(_FP_WFRACBITS_Q, R, X, Y, umul_ppmm)

#define _FP_DIV_MEAT_S(R, X, Y) _FP_DIV_MEAT_1_udiv_norm(S, R, X, Y)
#define _FP_DIV_MEAT_D(R, X, Y) _FP_DIV_MEAT_2_udiv(D, R, X, Y)
#define _FP_DIV_MEAT_Q(R, X, Y) _FP_DIV_MEAT_4_udiv(Q, R, X, Y)

#define _FP_NANFRAC_S ((_FP_QNANBIT_S << 1) - 1)
#define _FP_NANFRAC_D ((_FP_QNANBIT_D << 1) - 1), -1
#define _FP_NANFRAC_Q ((_FP_QNANBIT_Q << 1) - 1), -1, -1, -1
#define _FP_NANSIGN_S 0
#define _FP_NANSIGN_D 0
#define _FP_NANSIGN_Q 0

#define _FP_KEEPNANFRACP 1
#define _FP_QNANNEGATEDP 0

/* Prefer the signaling NaN, otherwise the first operand (SPARC V9 manual
   B.2.2; same choice as glibc's _Q_* soft-fp).  */
#define _FP_CHOOSENAN(fs, wc, R, X, Y, OP)                     \
    do {                                                       \
        if ((_FP_FRAC_HIGH_RAW_##fs(X) & _FP_QNANBIT_##fs) &&  \
            !(_FP_FRAC_HIGH_RAW_##fs(Y) & _FP_QNANBIT_##fs)) { \
            R##_s = Y##_s;                                     \
            _FP_FRAC_COPY_##wc(R, Y);                          \
        }                                                      \
        else {                                                 \
            R##_s = X##_s;                                     \
            _FP_FRAC_COPY_##wc(R, X);                          \
        }                                                      \
        R##_c = FP_CLS_NAN;                                    \
    } while (0)

#define _FP_TININESS_AFTER_ROUNDING 0

#define __LITTLE_ENDIAN 1234
#define __BIG_ENDIAN 4321
#define __BYTE_ORDER __BIG_ENDIAN

#define strong_alias(name, aliasname) _strong_alias(name, aliasname)
#define _strong_alias(name, aliasname) \
    extern __typeof(name) aliasname __attribute__((alias(#name)));

/* _FP_UNREACHABLE expands to abort() because clang reports __GNUC__ 4.2.  */
extern void abort(void) __attribute__((__noreturn__));

/* Rounding and exception flags live in the SPARC V8 floating-point status
   register: rounding direction in bits 30-31, accrued exceptions in 0-4
   (NV=16, OF=8, UF=4, DZ=2, NX=1).  */
static inline unsigned long __sfp_get_fsr(void) {
    unsigned long fsr;

    __asm__ volatile("st %%fsr, %0" : "=m"(fsr));

    return fsr;
}

static inline void __sfp_set_fsr(unsigned long fsr) {
    __asm__ volatile("ld %0, %%fsr" : : "m"(fsr));
}

#define _FP_DECL_EX unsigned long _fsr __attribute__((unused)) = 0
#define FP_INIT_ROUNDMODE       \
    do {                        \
        _fsr = __sfp_get_fsr(); \
    } while (0)
#define FP_ROUNDMODE ((int) ((_fsr >> 30) & 3))

#define FP_EX_INVALID (1 << 4)
#define FP_EX_OVERFLOW (1 << 3)
#define FP_EX_UNDERFLOW (1 << 2)
#define FP_EX_DIVZERO (1 << 1)
#define FP_EX_INEXACT (1 << 0)

#define FP_HANDLE_EXCEPTIONS                                         \
    do {                                                             \
        if (_fex)                                                    \
            __sfp_set_fsr(__sfp_get_fsr() | (unsigned long) (_fex)); \
    } while (0)
