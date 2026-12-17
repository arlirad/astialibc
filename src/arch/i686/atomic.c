#include <stddef.h>
#include <stdint.h>
#include <string.h>

/*
 * i686 has no libatomic here, so the 8-byte atomics are built on a byte
 * spinlock (xchg is native).  cmpxchg8b exists on the CPU but the lock is
 * simpler to keep correct.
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

/* The generic libatomic entry points take the size at run time; pthread_once
 * reaches them for its 8-byte once control.  They are builtins to the
 * compiler, so the definitions carry the libatomic names as assembler
 * labels instead. */
void astia_atomic_load(size_t size, void* memory, void* result,
                       int model) __asm__("__atomic_load");

void astia_atomic_load(size_t size, void* memory, void* result, int model) {
    (void) model;

    atomic_begin();

    memcpy(result, memory, size);

    atomic_end();
}

void astia_atomic_store(size_t size, void* memory, void* value,
                        int model) __asm__("__atomic_store");

void astia_atomic_store(size_t size, void* memory, void* value, int model) {
    (void) model;

    atomic_begin();

    memcpy(memory, value, size);

    atomic_end();
}

int astia_atomic_compare_exchange(size_t size, void* memory, void* expected,
                                  void* desired, int success_model,
                                  int failure_model) __asm__("__atomic_compare_exchange");

int astia_atomic_compare_exchange(size_t size, void* memory, void* expected,
                                  void* desired, int success_model, int failure_model) {
    (void) success_model;
    (void) failure_model;

    atomic_begin();

    int exchanged = 0;

    if (memcmp(memory, expected, size) == 0) {
        memcpy(memory, desired, size);

        exchanged = 1;
    }
    else {
        memcpy(expected, memory, size);
    }

    atomic_end();

    return exchanged;
}
