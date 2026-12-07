#pragma once

#include <astia/api/syscalls.h>

#ifdef __cplusplus
extern "C" {
#endif

long __astia_epoll_create1_call(int flags);
long __astia_epoll_ctl_call(int epfd, int operation, int fd,
                            const struct astia_epoll_event* event);
long __astia_epoll_wait_call(int epfd, struct astia_epoll_event* events, int maxevents,
                             int timeout);
long __astia_epoll_pwait_call(int epfd, struct astia_epoll_event* events, int maxevents,
                              int timeout, const void* sigmask);
void __astia_epoll_close_call(int fd);

#ifdef __cplusplus
}
#endif
