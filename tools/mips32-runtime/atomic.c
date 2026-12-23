/*
 * 8-byte atomics for MIPS32 O32.
 *
 * MIPS32 only has 32-bit LL/SC, so an 8-byte atomic cannot be a single
 * hardware operation.  As on the i686 and SPARC ports, the 8-byte operations
 * are built on a word spinlock: the lock itself is a native 32-bit LL/SC
 * atomic, so only the protected 8-byte access is serialized.  The one libc
 * user is pthread_once's 64-bit once control (pid in the high word, phase in
 * the low word).
 *
 * The spinlock is not recursive and not signal-safe, matching the other
 * 32-bit ports.
 *
 * This is Astia libc code; see LICENSE.
 */

static unsigned int atomic_lock;

static void atomic_begin(void) {
    while (__atomic_exchange_n(&atomic_lock, 1, __ATOMIC_ACQUIRE) != 0) {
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
