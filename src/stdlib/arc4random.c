#include <sys/random.h>

#include <errno.h>
#include <stdint.h>
#include <stdlib.h>
#include <time.h>
#include <unistd.h>

enum {
    ARC4RANDOM_CHUNK       = 1024 * 1024,
    ARC4RANDOM_WAIT_MIN_NS = 1000,
    ARC4RANDOM_WAIT_MAX_NS = 100 * 1000 * 1000,
};

/* getrandom() reports EAGAIN until the kernel CSPRNG has a usable seed.  The
 * kernel pool is seeded lazily from platform entropy, so the only correct
 * response is to come back later - never to hand out unseeded bytes.  The
 * delay doubles up to a cap, and an interrupted sleep resumes for the rest
 * of its interval. */
static void arc4random_wait(unsigned* delay_ns) {
    struct timespec requested = {0, (long) *delay_ns};
    struct timespec remaining;

    while (nanosleep(&requested, &remaining) != 0 && errno == EINTR) {
        requested = remaining;
    }

    *delay_ns *= 2;

    if (*delay_ns > ARC4RANDOM_WAIT_MAX_NS)
        *delay_ns = ARC4RANDOM_WAIT_MAX_NS;
}

void arc4random_buf(void* buffer, size_t length) {
    unsigned char* out = buffer;

    unsigned delay_ns = ARC4RANDOM_WAIT_MIN_NS;

    while (length != 0) {
        const size_t  chunk = length < ARC4RANDOM_CHUNK ? length : ARC4RANDOM_CHUNK;
        const ssize_t count = getrandom(out, chunk, GRND_NONBLOCK);

        if (count > 0) {
            out += (size_t) count;
            length -= (size_t) count;
            delay_ns = ARC4RANDOM_WAIT_MIN_NS;

            continue;
        }

        /* A signal only interrupted the call: retry at once.  Every other
         * failure - EAGAIN while the CSPRNG is unseeded, or a source that
         * cannot serve the request yet - is retried after a backoff.
         * arc4random_buf() has no error return, so it waits for the kernel
         * source instead of substituting predictable bytes. */
        if (count < 0 && errno == EINTR)
            continue;

        arc4random_wait(&delay_ns);
    }
}

uint32_t arc4random(void) {
    uint32_t value = 0;

    arc4random_buf(&value, sizeof value);

    return value;
}

uint32_t arc4random_uniform(uint32_t upper_bound) {
    if (upper_bound < 2)
        return 0;

    const uint32_t minimum = (uint32_t) (-upper_bound) % upper_bound;

    for (;;) {
        const uint32_t value = arc4random();
        if (value >= minimum)
            return value % upper_bound;
    }
}
