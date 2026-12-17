#include <stdint.h>

/*
 * SPARC V8 has no 64-bit atomic instruction and no libatomic exists for
 * this target, so the 8-byte atomics are built on a byte spinlock (ldstub
 * is native).  The lock itself uses native 8-bit atomics.
 */
static unsigned char atomic_lock;

static void atomic_begin(void) {
    while (__atomic_exchange_n(&atomic_lock, 1, __ATOMIC_ACQUIRE)) {
    }
}

static void atomic_end(void) {
    __atomic_store_n(&atomic_lock, 0, __ATOMIC_RELEASE);
}

unsigned long long __atomic_load_8(const volatile unsigned long long* pointer,
                                   int                                model) {
    (void) model;

    atomic_begin();

    const unsigned long long value = *pointer;

    atomic_end();

    return value;
}

void __atomic_store_8(volatile unsigned long long* pointer, unsigned long long value,
                      int model) {
    (void) model;

    atomic_begin();

    *pointer = value;

    atomic_end();
}

int __atomic_compare_exchange_8(volatile unsigned long long* pointer,
                                unsigned long long* expected, unsigned long long desired,
                                int weak, int success_model, int failure_model) {
    (void) weak;
    (void) success_model;
    (void) failure_model;

    atomic_begin();

    const unsigned long long current = *pointer;

    int exchanged = 0;

    if (current == *expected) {
        *pointer  = desired;
        exchanged = 1;
    }
    else {
        *expected = current;
    }

    atomic_end();

    return exchanged;
}
