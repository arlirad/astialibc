/*
 * -lm compatibility DSO.
 *
 * The math implementation lives in libc.so; this object gives libm.so a
 * loadable segment and a symbol while the linker resolves sin()/pow()/... from
 * libc.so, which every program links anyway.  Keeping one implementation is
 * important: a second copy of libc would duplicate state such as errno's TLS.
 */

const int __astia_libm_alias = 0;
