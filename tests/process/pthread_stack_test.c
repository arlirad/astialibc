/*
 * The default thread stack must be large enough for real programs.  git's
 * pkt-line reader puts a 64 KiB buffer on the stack, and nested readers
 * exhausted the old 64 KiB default with a fatal page fault.  The attribute
 * object is the documented source of the default, so check it directly.
 */
#include <errno.h>
#include <pthread.h>
#include <stdio.h>

static int fails;

static void check(int ok, const char* what) {
    if (!ok) {
        printf("FAIL %s\n", what);

        fails = 1;
    }
}

int main(void) {
    pthread_attr_t attr;

    check(pthread_attr_init(&attr) == 0, "pthread_attr_init");

    size_t size = 0;

    check(pthread_attr_getstacksize(&attr, &size) == 0, "pthread_attr_getstacksize");
    check(size >= 1024 * 1024, "the default stack is at least 1 MiB");

    size_t guardsize = (size_t) -1;

    check(pthread_attr_getguardsize(&attr, &guardsize) == 0, "pthread_attr_getguardsize");
    check(guardsize == 0, "no guard page is reported");
    check(pthread_attr_setguardsize(&attr, 4096) == 0, "pthread_attr_setguardsize");
    check(pthread_attr_getguardsize(&attr, &guardsize) == 0, "guardsize re-read");
    check(guardsize == 0, "the requested guard size has no effect");
    check(pthread_attr_getguardsize(NULL, &guardsize) == EINVAL, "NULL attr");
    check(pthread_attr_setguardsize(NULL, 0) == EINVAL, "NULL attr");

    check(pthread_attr_destroy(&attr) == 0, "pthread_attr_destroy");

    if (fails == 0)
        printf("default thread stack: %zu bytes\n", size);

    return fails == 0 ? 0 : 1;
}
