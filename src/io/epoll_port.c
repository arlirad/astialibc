#include "internal/epoll_port.h"

/* The kernel owns the interest set and the readiness scan; these weak
 * trampolines let host tests substitute a userspace implementation. */

__attribute__((weak)) long __astia_epoll_create1_call(int flags) {
    return astia_epoll_create1(flags);
}

__attribute__((weak)) long __astia_epoll_ctl_call(int epfd, int operation, int fd,
                                                  const struct astia_epoll_event* event) {
    return astia_epoll_ctl(epfd, operation, fd, event);
}

__attribute__((weak)) long __astia_epoll_wait_call(int                       epfd,
                                                   struct astia_epoll_event* events,
                                                   int maxevents, int timeout) {
    return astia_epoll_wait(epfd, events, maxevents, timeout);
}

__attribute__((weak)) long __astia_epoll_pwait_call(int                       epfd,
                                                    struct astia_epoll_event* events,
                                                    int maxevents, int timeout,
                                                    const void* sigmask) {
    return astia_epoll_pwait(epfd, events, maxevents, timeout, sigmask);
}

/* Kernel epoll instances die with their descriptor; the host backend needs
 * the notification to recycle its table entry. */
__attribute__((weak)) void __astia_epoll_close_call(int fd) {
    (void) fd;
}
