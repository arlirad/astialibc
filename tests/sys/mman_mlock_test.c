#include "support/check.h"
#include <sys/mman.h>

#include <errno.h>
#include <stddef.h>

/* Drive the mlock family through the port hooks: the trap itself is the
 * kernel's job, but the libc-side flag validation, argument forwarding and
 * errno normalization are testable here. */
static const void*   last_address;
static unsigned long last_length;
static unsigned int  last_flags;
static long          next_result;
static int           calls;

long __astia_mlock_call(const void* address, unsigned long length) {
    last_address = address;
    last_length  = length;

    ++calls;

    return next_result;
}

long __astia_munlock_call(const void* address, unsigned long length) {
    last_address = address;
    last_length  = length;

    ++calls;

    return next_result;
}

long __astia_mlockall_call(unsigned int flags) {
    last_flags = flags;

    ++calls;

    return next_result;
}

long __astia_munlockall_call(void) {
    ++calls;

    return next_result;
}

int main(void) {
    static unsigned char storage[64];
    const size_t         length = sizeof storage;

    /* Success forwards the exact range and reports it. */
    next_result = 0;
    calls       = 0;
    errno       = 0;

    CHECK(mlock(storage, length) == 0);
    CHECK(calls == 1 && last_address == storage && last_length == length);
    CHECK(errno == 0);

    /* A kernel -ENOMEM (an unmapped hole or RLIMIT_MEMLOCK) becomes -1 with
     * errno, not silent success. */
    next_result = -ENOMEM;
    errno       = 0;

    CHECK(mlock(storage, length) == -1);
    CHECK(errno == ENOMEM);

    next_result = 0;
    calls       = 0;

    CHECK(munlock(storage, length) == 0);
    CHECK(calls == 1 && last_address == storage && last_length == length);

    next_result = -EINVAL;
    errno       = 0;

    CHECK(munlock(storage, length) == -1);
    CHECK(errno == EINVAL);

    /* mlockall forwards every combination the kernel accepts, ONFAULT
     * included. */
    static const int valid[] = {
        0,
        MCL_CURRENT,
        MCL_FUTURE,
        MCL_CURRENT | MCL_FUTURE,
        MCL_CURRENT | MCL_ONFAULT,
        MCL_FUTURE | MCL_ONFAULT,
        MCL_CURRENT | MCL_FUTURE | MCL_ONFAULT,
    };

    for (size_t i = 0; i < sizeof valid / sizeof valid[0]; ++i) {
        next_result = 0;
        calls       = 0;
        errno       = 0;

        CHECK(mlockall(valid[i]) == 0);
        CHECK(calls == 1 && last_flags == (unsigned int) valid[i]);
        CHECK(errno == 0);
    }

    /* Invalid flag sets are rejected without reaching the kernel: ONFAULT
     * alone, and unknown bits. */
    static const int invalid[] = {MCL_ONFAULT, 8, MCL_CURRENT | 8};

    for (size_t i = 0; i < sizeof invalid / sizeof invalid[0]; ++i) {
        calls = 0;
        errno = 0;

        CHECK(mlockall(invalid[i]) == -1);
        CHECK(errno == EINVAL);
        CHECK(calls == 0);
    }

    next_result = -ENOMEM;
    errno       = 0;

    CHECK(mlockall(MCL_CURRENT) == -1);
    CHECK(errno == ENOMEM);

    next_result = 0;
    calls       = 0;
    errno       = 0;

    CHECK(munlockall() == 0);
    CHECK(calls == 1);
    CHECK(errno == 0);

    next_result = -EINVAL;
    errno       = 0;

    CHECK(munlockall() == -1);
    CHECK(errno == EINVAL);

    return fails != 0;
}
