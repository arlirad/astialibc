#define _GNU_SOURCE

#include <sys/random.h>
#include <sys/syscall.h>
#include <sys/types.h>

#include <errno.h>
#include <stddef.h>

extern long syscall(long number, ...);
extern int* __errno_location(void);

enum { HOST_GETRANDOM_MAX = 1024 * 1024, HOST_GETRANDOM_CHUNK = 64 * 1024 };

static int      injected_error;
static unsigned injected_count;
static unsigned call_count;

void random_host_fail_next(int error, unsigned count) {
    injected_error = error;
    injected_count = count;
}

unsigned random_host_calls(void) {
    return call_count;
}

ssize_t getrandom(void* buffer, size_t length, unsigned flags) {
    ++call_count;

    if (injected_count != 0) {
        --injected_count;

        errno = injected_error;

        return -1;
    }

    if ((flags & ~GRND_NONBLOCK) != 0 || length > HOST_GETRANDOM_MAX) {
        errno = EINVAL;

        return -1;
    }

    const size_t chunk  = length < HOST_GETRANDOM_CHUNK ? length : HOST_GETRANDOM_CHUNK;
    const long   result = syscall(SYS_getrandom, buffer, chunk, flags);

    if (result < 0)
        errno = *__errno_location();

    return (ssize_t) result;
}
