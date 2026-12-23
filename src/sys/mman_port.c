#include "internal/mman_port.h"

#include <astia/api/syscalls.h>

__attribute__((weak)) long __astia_mlock_call(const void* address, unsigned long length) {
    return astia_mlock(address, (uint64_t) length);
}

__attribute__((weak)) long __astia_munlock_call(const void*   address,
                                                unsigned long length) {
    return astia_munlock(address, (uint64_t) length);
}

__attribute__((weak)) long __astia_mlockall_call(unsigned int flags) {
    return astia_mlockall((uint32_t) flags);
}

__attribute__((weak)) long __astia_munlockall_call(void) {
    return astia_munlockall();
}
