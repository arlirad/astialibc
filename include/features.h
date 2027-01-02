#pragma once

/*
 * Astia feature-test compatibility.
 *
 * GCC's target-specific C++ headers include <features.h> even when the
 * underlying C library is not glibc.  Keep the glibc version predicates
 * defined to false so those headers do not select glibc-only declarations.
 */
#define __GLIBC_PREREQ(major, minor) 0
