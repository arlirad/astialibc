#include <dlfcn.h>

#include <stddef.h>

/* Astia loads a single static image, so there is no dynamic linker to hand
 * out handles.  Report that honestly instead of pretending to succeed. */

static _Thread_local char dl_error[] = "dynamic loading is not supported";

void* dlopen(const char* file, int mode) {
    (void) file;
    (void) mode;

    return NULL;
}

int dlclose(void* handle) {
    (void) handle;

    return -1;
}

void* dlsym(void* handle, const char* name) {
    (void) handle;
    (void) name;

    return NULL;
}

char* dlerror(void) {
    return dl_error;
}

int dl_iterate_phdr(int (*callback)(struct dl_phdr_info*, size_t, void*),
                    void* data) {
    (void) callback;
    (void) data;

    return 0;
}
