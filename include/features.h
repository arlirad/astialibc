#pragma once

/*
 * Feature-test macros are not layered in this libc: every header exposes the
 * full ABI it implements.  The header exists because imported code (the math
 * library from musl) includes it.
 */

/* Visibility spellings musl's headers use. */
#ifndef hidden
#define hidden __attribute__((__visibility__("hidden")))
#endif
#ifndef weak
#define weak __attribute__((__weak__))
#endif
#ifndef strong
#define strong __attribute__((__visibility__("default")))
#endif
#ifndef weak_alias
#define weak_alias(old, new) \
    extern __typeof(old) new __attribute__((__weak__, __alias__(#old)))
#endif
