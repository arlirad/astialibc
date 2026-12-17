#include <stdint.h>

/*
 * SPARC V8 has no compare-and-swap and no libatomic exists for this target,
 * so every atomic wider than the byte primitives is built on a byte
 * spinlock.  The lock itself must not lower to a libatomic call: ldstub is
 * the native atomic byte load-store, and a plain store releases it.
 */
static unsigned char atomic_lock;

static void atomic_begin(void) {
    unsigned int busy;

    do {
        __asm__ volatile("ldstub [%1], %0" : "=r"(busy) : "r"(&atomic_lock) : "memory");
    } while (busy != 0);

    __asm__ volatile("" ::: "memory");
}

static void atomic_end(void) {
    atomic_lock = 0;

    __asm__ volatile("" ::: "memory");
}

unsigned char __atomic_load_1(const volatile unsigned char* pointer, int model) {
    (void) model;

    atomic_begin();

    const unsigned char value = *pointer;

    atomic_end();

    return value;
}

void __atomic_store_1(volatile unsigned char* pointer, unsigned char value, int model) {
    (void) model;

    atomic_begin();

    *pointer = value;

    atomic_end();
}

unsigned char __atomic_exchange_1(volatile unsigned char* pointer, unsigned char value,
                                  int model) {
    (void) model;

    atomic_begin();

    const unsigned char previous = *pointer;

    *pointer = value;

    atomic_end();

    return previous;
}

unsigned int __atomic_load_4(const volatile unsigned int* pointer, int model) {
    (void) model;

    atomic_begin();

    const unsigned int value = *pointer;

    atomic_end();

    return value;
}

void __atomic_store_4(volatile unsigned int* pointer, unsigned int value, int model) {
    (void) model;

    atomic_begin();

    *pointer = value;

    atomic_end();
}

unsigned int __atomic_exchange_4(volatile unsigned int* pointer, unsigned int value,
                                 int model) {
    (void) model;

    atomic_begin();

    const unsigned int previous = *pointer;

    *pointer = value;

    atomic_end();

    return previous;
}

int __atomic_compare_exchange_4(volatile unsigned int* pointer, unsigned int* expected,
                                unsigned int desired, int weak, int success_model,
                                int failure_model) {
    (void) weak;
    (void) success_model;
    (void) failure_model;

    atomic_begin();

    const unsigned int current = *pointer;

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

unsigned int __atomic_fetch_add_4(volatile unsigned int* pointer, unsigned int value,
                                  int model) {
    (void) model;

    atomic_begin();

    const unsigned int previous = *pointer;

    *pointer = previous + value;

    atomic_end();

    return previous;
}

unsigned int __atomic_fetch_sub_4(volatile unsigned int* pointer, unsigned int value,
                                  int model) {
    (void) model;

    atomic_begin();

    const unsigned int previous = *pointer;

    *pointer = previous - value;

    atomic_end();

    return previous;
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
