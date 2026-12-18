#pragma once

#include <stdatomic.h>
#include <stdio.h>

/* The failure counter is atomic so multi-threaded tests can share the same
 * CHECK without a data race. */
static _Atomic int fails;

#define CHECK(condition)                                                     \
    do {                                                                     \
        if (!(condition)) {                                                  \
            printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #condition);       \
            fails++;                                                         \
        }                                                                    \
    } while (0)
