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

    return 0;
}
