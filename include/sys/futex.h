#pragma once

#include <stdint.h>
#include <time.h>

/* The FUTEX_* identifiers are the ABI's enum (astia/api/syscalls.h, pulled
   in by time.h); redefining them here broke callers that include this
   header after the ABI one. */

#ifdef __cplusplus
extern "C" {
#endif

/* Small private-futex surface used by libc synchronization code.  A
 * wait returns immediately with EAGAIN when the word no longer equals
 * expected; wake returns the number of waiters released. */
int futex_wait(uint32_t* address, uint32_t expected);
int futex_wait_until(uint32_t* address, uint32_t expected,
                     const struct timespec* deadline);
int futex_wait_cancelable(uint32_t* address, uint32_t expected);
int futex_wait_cancelable_until(uint32_t* address, uint32_t expected,
                                const struct timespec* deadline);
int futex_wake(uint32_t* address, uint32_t count);

#ifdef __cplusplus
}
#endif
