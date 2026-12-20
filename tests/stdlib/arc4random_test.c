#include "support/check.h"
#include "support/random_host.h"

#include <errno.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

extern int sleep_host_calls;

enum {
    LARGE_SIZE = 4 * 1024 * 1024,
    GUARD_SIZE = 64,
    CHUNK_SIZE = 4096,
    SENTINEL   = 0xa5,
};

static unsigned char first[LARGE_SIZE + GUARD_SIZE];
static unsigned char second[LARGE_SIZE + GUARD_SIZE];

static size_t count_value(const unsigned char* data, size_t length, unsigned char value) {
    size_t count = 0;

    for (size_t i = 0; i < length; i++) {
        if (data[i] == value)
            count++;
    }

    return count;
}

static int all_value(const unsigned char* data, size_t length, unsigned char value) {
    if (length == 0)
        return 1;

    return count_value(data, length, value) == length;
}

static void test_large_request(void) {
    memset(first, SENTINEL, sizeof first);
    memset(second, SENTINEL, sizeof second);

    arc4random_buf(first, LARGE_SIZE);

    CHECK(!all_value(first, LARGE_SIZE, 0));
    CHECK(!all_value(first, LARGE_SIZE, SENTINEL));
    CHECK(all_value(first + LARGE_SIZE, GUARD_SIZE, SENTINEL));

    for (size_t offset = 0; offset < LARGE_SIZE; offset += CHUNK_SIZE) {
        CHECK(!all_value(first + offset, CHUNK_SIZE, SENTINEL));
    }

    arc4random_buf(second, LARGE_SIZE);

    CHECK(!all_value(second, LARGE_SIZE, 0));
    CHECK(all_value(second + LARGE_SIZE, GUARD_SIZE, SENTINEL));
    CHECK(memcmp(first, second, LARGE_SIZE) != 0);
}

static void test_arc4random(void) {
    uint32_t values[16];

    int varied = 0;

    for (size_t i = 0; i < sizeof values / sizeof values[0]; i++) {
        values[i] = arc4random();
    }

    for (size_t i = 1; i < sizeof values / sizeof values[0]; i++) {
        if (values[i] != values[0])
            varied = 1;
    }

    CHECK(varied);
}

static void test_zero_request(void) {
    unsigned char small[16];

    memset(small, SENTINEL, sizeof small);

    arc4random_buf(small, 0);

    CHECK(all_value(small, sizeof small, SENTINEL));

    arc4random_buf(NULL, 0);

    CHECK(1);
}

static void test_unseeded_retry(void) {
    unsigned char data[64];

    memset(data, SENTINEL, sizeof data);

    const unsigned calls_before  = random_host_calls();
    const int      sleeps_before = sleep_host_calls;

    /* Until the kernel CSPRNG is seeded getrandom() returns EAGAIN.  The
     * buffer must still be filled by retrying, never by aborting. */
    random_host_fail_next(EAGAIN, 3);
    arc4random_buf(data, sizeof data);

    CHECK(random_host_calls() - calls_before >= 4);
    CHECK(sleep_host_calls > sleeps_before);
    CHECK(!all_value(data, sizeof data, SENTINEL));
    CHECK(!all_value(data, sizeof data, 0));
}

static void test_interrupted_retry(void) {
    unsigned char data[32];

    memset(data, SENTINEL, sizeof data);

    const int sleeps_before = sleep_host_calls;

    random_host_fail_next(EINTR, 2);
    arc4random_buf(data, sizeof data);

    CHECK(sleep_host_calls == sleeps_before);
    CHECK(!all_value(data, sizeof data, SENTINEL));
}

int main(void) {
    test_large_request();
    test_arc4random();
    test_unseeded_retry();
    test_interrupted_retry();
    test_zero_request();

    if (fails)
        printf("arc4random_test: %d failure(s)\n", fails);

    return fails != 0;
}
