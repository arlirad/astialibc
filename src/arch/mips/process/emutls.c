#include <stddef.h>
#include <stdint.h>
#include <string.h>

/* Emulated TLS for the PSP target, which has no thread pointer register
 * (no UserLocal/rdhwr).  The compiler emits one control block per
 * thread-local variable and calls __emutls_get_address for every access.
 *
 * Single-thread only: each variable gets one instance per process, so this
 * is only correct while a process has exactly one thread.  pthread_create
 * is still built but unsupported on the PSP: a second thread would share
 * every "thread-local" variable, errno included.  fork() is fine because the
 * child gets a copy of the whole address space.
 *
 * Storage comes from a static pool rather than malloc, because malloc
 * itself has thread-local state and would recurse into this function. */

typedef struct __emutls_control {
    size_t size;
    size_t align;

    union {
        uintptr_t index;
        void*     address;
    } object;

    void* value; /* initializer image, or NULL for zero-fill */
} __emutls_control;

#define ASTIA_EMUTLS_POOL_SIZE 16384

static unsigned char astia_emutls_pool[ASTIA_EMUTLS_POOL_SIZE]
    __attribute__((aligned(16)));
static size_t astia_emutls_used;

void* __emutls_get_address(__emutls_control* control) {
    if (control->object.address)
        return control->object.address;

    size_t align = control->align ? control->align : 1;
    size_t start = (astia_emutls_used + align - 1) & ~(align - 1);

    if (start > ASTIA_EMUTLS_POOL_SIZE || control->size > ASTIA_EMUTLS_POOL_SIZE - start)
        __builtin_trap();

    void* object = astia_emutls_pool + start;

    astia_emutls_used = start + control->size;

    if (control->value)
        memcpy(object, control->value, control->size);

    /* The pool is .bss, so the zero-fill case needs no memset. */
    control->object.address = object;

    return object;
}
