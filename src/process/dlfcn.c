#include <dlfcn.h>
#include <stddef.h>

/* The real implementation lives in the ELF interpreter (/lib/ld.astia.so),
 * which cannot be a DT_NEEDED library: it is the image the kernel starts for
 * a dynamic executable.  libc exports the public entry points and forwards
 * them to the interpreter's __astia_* aliases.  A static image has no
 * interpreter, so the weak references stay null and the calls report that
 * dynamic loading is unavailable. */

extern void* __astia_dlopen(const char* file, int mode) __attribute__((weak));
extern int   __astia_dlclose(void* handle) __attribute__((weak));
extern void* __astia_dlsym(void* handle, const char* name) __attribute__((weak));
extern char* __astia_dlerror(void) __attribute__((weak));
extern int   __astia_dl_iterate_phdr(int (*callback)(struct dl_phdr_info*, size_t, void*),
                                     void* data) __attribute__((weak));
extern int   __astia_dladdr(const void* address, Dl_info* info) __attribute__((weak));

static _Thread_local char dl_error[] = "dynamic loading is not supported";

void* dlopen(const char* file, int mode) {
    if (__astia_dlopen == NULL)
        return NULL;

    return __astia_dlopen(file, mode);
}

int dlclose(void* handle) {
    if (__astia_dlclose == NULL)
        return -1;

    return __astia_dlclose(handle);
}

void* dlsym(void* handle, const char* name) {
    if (__astia_dlsym == NULL)
        return NULL;

    return __astia_dlsym(handle, name);
}

char* dlerror(void) {
    if (__astia_dlerror == NULL)
        return dl_error;

    return __astia_dlerror();
}

int dl_iterate_phdr(int (*callback)(struct dl_phdr_info*, size_t, void*), void* data) {
    if (__astia_dl_iterate_phdr == NULL)
        return 0;

    return __astia_dl_iterate_phdr(callback, data);
}

int dladdr(const void* address, Dl_info* info) {
    if (info == NULL)
        return 0;

    info->dli_fname = NULL;
    info->dli_fbase = NULL;
    info->dli_sname = NULL;
    info->dli_saddr = NULL;

    if (__astia_dladdr == NULL)
        return 0;

    return __astia_dladdr(address, info);
}
