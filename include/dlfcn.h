#pragma once

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define RTLD_LAZY 0x1
#define RTLD_NOW 0x2
#define RTLD_LOCAL 0
#define RTLD_GLOBAL 0x100
#define RTLD_NODELETE 0x1000
/* Recognised but unsupported: dlopen() rejects it with dlerror(). */
#define RTLD_NOLOAD 0x4
#define RTLD_DEFAULT ((void*) 0)

typedef struct {
    const char* dli_fname;
    void*       dli_fbase;
    const char* dli_sname;
    void*       dli_saddr;
} Dl_info;

struct dl_phdr_info {
    uint64_t    dlpi_addr;
    const char* dlpi_name;
    const void* dlpi_phdr;
    uint16_t    dlpi_phnum;
    uint64_t    dlpi_adds;
    uint64_t    dlpi_subs;
    uint64_t    dlpi_tls_modid;
    void*       dlpi_tls_data;
};

void* dlopen(const char* file, int mode);
int   dlclose(void* handle);
void* dlsym(void* handle, const char* name);
char* dlerror(void);
int   dl_iterate_phdr(int (*callback)(struct dl_phdr_info*, size_t, void*), void* data);
int   dladdr(const void* address, Dl_info* info);

/* dladdr resolves address to the loaded image containing it.  dli_fname is
 * that image's path (or argv[0] for the main program), dli_fbase its load
 * base, and dli_sname/dli_saddr the nearest dynamic symbol at or below the
 * address, or NULL when no symbol matches.  It returns non-zero on success
 * and zero when address names no loaded image; info is zeroed on failure.
 */

/* dl_iterate_phdr visits every used image in load order, including the
 * prelinked interpreter; the payload reports an empty dlpi_name.
 * dlpi_adds/dlpi_subs are the cumulative images added/removed since startup;
 * dlpi_tls_modid is the image's TLS module ID, or zero without PT_TLS. */

#ifdef __cplusplus
}
#endif
