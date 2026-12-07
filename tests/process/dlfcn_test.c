#include <assert.h>
#include <dlfcn.h>
#include <stddef.h>
#include <string.h>

static char  loader_error[] = "fake loader error";
static void* open_handle    = (void*) 0x1234;
static int   open_calls     = 0;

void* __astia_dlopen(const char* file, int mode) {
    (void) file;
    (void) mode;

    ++open_calls;

    return open_handle;
}

int __astia_dlclose(void* handle) {
    return handle == open_handle ? 0 : -1;
}

void* __astia_dlsym(void* handle, const char* name) {
    if (handle != open_handle)
        return NULL;

    if (strcmp(name, "answer") == 0)
        return (void*) 42;

    return NULL;
}

char* __astia_dlerror(void) {
    return loader_error;
}

int __astia_dl_iterate_phdr(int (*callback)(struct dl_phdr_info*, size_t, void*),
                            void* data) {
    (void) callback;
    (void) data;

    return 7;
}

int main(void) {
    void* handle = dlopen("/lib/fixture.so", RTLD_NOW);

    assert(handle == open_handle);
    assert(open_calls == 1);
    assert(dlsym(handle, "answer") == (void*) 42);
    assert(dlsym(handle, "missing") == NULL);
    assert(strcmp(dlerror(), loader_error) == 0);
    assert(dl_iterate_phdr(NULL, NULL) == 7);
    assert(dlclose(handle) == 0);
    assert(dlclose((void*) 0x99) == -1);

    return 0;
}
