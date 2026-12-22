/*
 * astia libc - freestanding C++ runtime.
 *
 * The compiler emits calls to these entry points for allocation and for the
 * initialization of function-local statics.  Astia userspace links no
 * libc++/libstdc++ runtime, so libc owns them.  Exceptions and RTTI are
 * disabled in the Stage 1 profile; when they are enabled, libc++abi supplies
 * the throwing half of the ABI.
 *
 * The replaceable global allocation functions are split across components:
 * this file owns the basic throwing operator new/delete (array and sized
 * forms), while the optional libc++ package adds the aligned and nothrow
 * forms its headers reference.  Keep the sets disjoint: adding a form here
 * that libc++ also defines would silently duplicate it in the link.
 */

#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>

namespace std {
    [[noreturn]] void terminate() noexcept {
        abort();
    }
} // namespace std

void* operator new(size_t size) {
    void* memory = malloc(size == 0 ? 1 : size);
    if (memory == nullptr)
        std::terminate();

    return memory;
}

void* operator new[](size_t size) {
    return ::operator new(size);
}

void operator delete(void* memory) noexcept {
    free(memory);
}

void operator delete[](void* memory) noexcept {
    ::operator delete(memory);
}

void operator delete(void* memory, size_t) noexcept {
    ::operator delete(memory);
}

void operator delete[](void* memory, size_t) noexcept {
    ::operator delete(memory);
}

extern "C" {
void __cxa_pure_virtual() {
    abort();
}

/// The Itanium ABI guard is two bytes: initialized, then in progress.
int __cxa_guard_acquire(uint64_t* guard) {
    auto* bytes = reinterpret_cast<unsigned char*>(guard);

    if (__atomic_load_n(&bytes[0], __ATOMIC_ACQUIRE) != 0)
        return 0;

    unsigned char expected = 0;

    if (__atomic_compare_exchange_n(&bytes[1], &expected, 1, false, __ATOMIC_ACQUIRE,
                                    __ATOMIC_RELAXED))
        return 1;

    while (__atomic_load_n(&bytes[1], __ATOMIC_ACQUIRE) != 0) {
    }

    return 0;
}

void __cxa_guard_release(uint64_t* guard) {
    auto* bytes = reinterpret_cast<unsigned char*>(guard);

    __atomic_store_n(&bytes[0], 1, __ATOMIC_RELEASE);
    __atomic_store_n(&bytes[1], 0, __ATOMIC_RELEASE);
}

void __cxa_guard_abort(uint64_t* guard) {
    auto* bytes = reinterpret_cast<unsigned char*>(guard);

    __atomic_store_n(&bytes[1], 0, __ATOMIC_RELEASE);
}

/*
 * crtbegin normally defines this for the executable.  Astia userspace
 * starts from crt0, so libc provides it; weak keeps a host test CRT's own
 * hidden definition.
 */
__attribute__((weak)) void* __dso_handle = nullptr;
}
