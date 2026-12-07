#include "internal/epoll_port.h"
#include <sys/epoll.h>

#include <errno.h>
#include <stddef.h>

/* epoll lives in the kernel: it owns the interest set and the readiness
 * scan, so a level-triggered wait parks on the same notifications the AIO
 * ring uses.  This file only translates the public structs and errno. */

enum { epoll_event_batch = 64 };

int epoll_create1(int flags) {
    long rc = __astia_epoll_create1_call(flags);
    if (rc < 0) {
        errno = (int) -rc;

        return -1;
    }

    return (int) rc;
}

int epoll_create(int size) {
    if (size <= 0) {
        errno = EINVAL;

        return -1;
    }

    return epoll_create1(0);
}

int epoll_ctl(int epfd, int operation, int fd, struct epoll_event* event) {
    struct astia_epoll_event value;

    if (operation != EPOLL_CTL_ADD && operation != EPOLL_CTL_MOD &&
        operation != EPOLL_CTL_DEL) {
        errno = EINVAL;

        return -1;
    }

    if (operation != EPOLL_CTL_DEL) {
        if (event == NULL) {
            errno = EFAULT;

            return -1;
        }

        value.events = event->events;
        value.data   = event->data.u64;
    }

    long rc = __astia_epoll_ctl_call(epfd, operation, fd,
                                     operation != EPOLL_CTL_DEL ? &value : NULL);
    if (rc < 0) {
        errno = (int) -rc;

        return -1;
    }

    return 0;
}

static int epoll_wait_common(int epfd, struct epoll_event* events, int maxevents,
                             int timeout, const void* sigmask) {
    if (events == NULL || maxevents <= 0) {
        errno = EINVAL;

        return -1;
    }

    if (maxevents > epoll_event_batch)
        maxevents = epoll_event_batch;

    struct astia_epoll_event batch[epoll_event_batch];

    long rc;

    if (sigmask != NULL)
        rc = __astia_epoll_pwait_call(epfd, batch, maxevents, timeout, sigmask);
    else
        rc = __astia_epoll_wait_call(epfd, batch, maxevents, timeout);

    if (rc < 0) {
        errno = (int) -rc;

        return -1;
    }

    for (int index = 0; index < (int) rc; ++index) {
        events[index].events   = batch[index].events;
        events[index].data.u64 = batch[index].data;
    }

    return (int) rc;
}

int epoll_wait(int epfd, struct epoll_event* events, int maxevents, int timeout) {
    return epoll_wait_common(epfd, events, maxevents, timeout, NULL);
}

int epoll_pwait(int epfd, struct epoll_event* events, int maxevents, int timeout,
                const sigset_t* sigmask) {
    return epoll_wait_common(epfd, events, maxevents, timeout, sigmask);
}
