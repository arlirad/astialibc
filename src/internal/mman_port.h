#pragma once

/* The memory-residency trap, behind a weak hook so host tests can drive the
 * libc-side validation and errno normalization without executing a trap. */
#pragma GCC visibility push(default)
long                   __astia_mlock_call(const void* address, unsigned long length);
long                   __astia_munlock_call(const void* address, unsigned long length);
long                   __astia_mlockall_call(unsigned int flags);
long                   __astia_munlockall_call(void);
#pragma GCC visibility pop
