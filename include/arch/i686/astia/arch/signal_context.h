#pragma once

#include <stdint.h>

/* Provisional i686 signal context, shaped like the kernel's 64-byte
 * syscall_return image: mode, the general registers, the interrupted
 * eip/eflags/esp, then the signal bookkeeping.  Finalized with the kernel's
 * restorer contract. */
typedef struct astia_i686_signal_context {
    uint32_t mode;
    uint32_t eax, ebx, ecx, edx, esi, edi, ebp;
    uint32_t eip, eflags, esp;
    uint32_t signo;
    uint32_t info;
    uint32_t context;
    uint32_t restorer;
    uint32_t reserved;
} astia_i686_signal_context_t;
