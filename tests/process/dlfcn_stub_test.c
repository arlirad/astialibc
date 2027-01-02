#include <assert.h>
#include <dlfcn.h>
#include <stddef.h>
#include <string.h>

int main(void) {
    assert(dlopen("/lib/fixture.so", RTLD_NOW) == NULL);
    assert(strstr(dlerror(), "not supported") != NULL);
    assert(dlsym(NULL, "answer") == NULL);
    assert(dl_iterate_phdr(NULL, NULL) == 0);
    assert(dlclose(NULL) == -1);

    Dl_info info = {
        .dli_fname = "stale",
        .dli_fbase = (void*) 0x1000,
        .dli_sname = "stale",
        .dli_saddr = (void*) 0x2000,
    };

    assert(dladdr((const void*) 0x3000, &info) == 0);
    assert(info.dli_fname == NULL);
    assert(info.dli_fbase == NULL);
    assert(info.dli_sname == NULL);
    assert(info.dli_saddr == NULL);
    assert(dladdr(NULL, NULL) == 0);

    return 0;
}
