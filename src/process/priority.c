#include <sys/resource.h>

#include <errno.h>

/* The kernel has no scheduler priority interface: report that honestly
   instead of pretending the call changed something. */
int getpriority(int which, int who) {
    (void) which;
    (void) who;

    errno = ENOSYS;

    return -1;
}

int setpriority(int which, int who, int priority) {
    (void) which;
    (void) who;
    (void) priority;

    errno = ENOSYS;

    return -1;
}
