#include "internal/epoll_port.h"
#include <sys/epoll.h>

#include <errno.h>
#include <fcntl.h>
#include <poll.h>
#include <pthread.h>
#include <string.h>
#include <unistd.h>

#define epoll_max_instances 32
#define epoll_max_entries 256

struct epoll_entry {
    int      fd;
    uint32_t events;
    uint32_t last_ready;
    uint64_t data;
    int      disabled;
};

struct epoll_instance {
    int                handle;
    unsigned           count;
    struct epoll_entry entries[epoll_max_entries];
};

static struct epoll_instance instances[epoll_max_instances];
static pthread_mutex_t       epoll_lock = PTHREAD_MUTEX_INITIALIZER;

static struct epoll_instance* find_instance(int fd) {
    for (unsigned index = 0; index < epoll_max_instances; ++index) {
        if (instances[index].handle == fd)
            return &instances[index];
    }

    return NULL;
}

static struct epoll_instance* find_free_instance(void) {
    for (unsigned index = 0; index < epoll_max_instances; ++index) {
        if (instances[index].handle == -1)
            return &instances[index];
    }

    return NULL;
}

static int initialize_instances(void) {
    static int initialized = 0;
    if (!initialized) {
        for (unsigned index = 0; index < epoll_max_instances; ++index) {
            instances[index].handle = -1;
        }

        initialized = 1;
    }

    return 0;
}

static int host_epoll_create1(int flags) {
    if ((flags & ~EPOLL_CLOEXEC) != 0) {
        errno = EINVAL;

        return -1;
    }

    int pipe_fds[2];

    if (pipe(pipe_fds) != 0)
        return -1;

    (void) fcntl(pipe_fds[1], F_SETFD, FD_CLOEXEC);

    if ((flags & EPOLL_CLOEXEC) != 0)
        (void) fcntl(pipe_fds[0], F_SETFD, FD_CLOEXEC);

    close(pipe_fds[1]);

    pthread_mutex_lock(&epoll_lock);
    initialize_instances();

    struct epoll_instance* instance = find_free_instance();
    if (instance == NULL) {
        pthread_mutex_unlock(&epoll_lock);
        close(pipe_fds[0]);

        errno = ENFILE;

        return -1;
    }

    memset(instance, 0, sizeof *instance);

    instance->handle = pipe_fds[0];

    pthread_mutex_unlock(&epoll_lock);

    return pipe_fds[0];
}

static int host_epoll_create(int size) {
    if (size <= 0) {
        errno = EINVAL;

        return -1;
    }

    return host_epoll_create1(0);
}

static struct epoll_entry* find_entry(struct epoll_instance* instance, int fd) {
    for (unsigned index = 0; index < instance->count; ++index) {
        if (instance->entries[index].fd == fd)
            return &instance->entries[index];
    }

    return NULL;
}

static int host_epoll_ctl(int epfd, int operation, int fd, struct epoll_event* event) {
    if (operation != EPOLL_CTL_ADD && operation != EPOLL_CTL_MOD &&
        operation != EPOLL_CTL_DEL) {
        errno = EINVAL;

        return -1;
    }

    if (operation != EPOLL_CTL_DEL && event == NULL) {
        errno = EINVAL;

        return -1;
    }

    int result = 0;

    pthread_mutex_lock(&epoll_lock);
    initialize_instances();

    struct epoll_instance* instance = find_instance(epfd);

    if (instance == NULL || fd < 0) {
        pthread_mutex_unlock(&epoll_lock);

        errno = EBADF;

        return -1;
    }

    if (fd == epfd) {
        pthread_mutex_unlock(&epoll_lock);

        errno = EINVAL;

        return -1;
    }

    /* A watch must name an existing descriptor; poll() would only turn the
     * mistake into POLLNVAL much later, while epoll_ctl reports it here. */
    if (fcntl(fd, F_GETFD) < 0) {
        pthread_mutex_unlock(&epoll_lock);

        return -1;
    }

    struct epoll_entry* entry = find_entry(instance, fd);

    switch (operation) {
    case EPOLL_CTL_ADD:
        if (entry != NULL) {
            result = EEXIST;

            break;
        }

        if (instance->count >= epoll_max_entries) {
            result = ENOSPC;

            break;
        }

        entry = &instance->entries[instance->count++];

        entry->fd         = fd;
        entry->events     = event->events;
        entry->last_ready = 0;
        entry->data       = event->data.u64;
        entry->disabled   = 0;

        break;
    case EPOLL_CTL_MOD:
        if (entry == NULL) {
            result = ENOENT;

            break;
        }

        entry->events     = event->events;
        entry->last_ready = 0;
        entry->data       = event->data.u64;
        entry->disabled   = 0;

        break;
    case EPOLL_CTL_DEL:
        if (entry == NULL) {
            result = ENOENT;

            break;
        }

        *entry = instance->entries[--instance->count];

        break;
    default:
        result = EINVAL;

        break;
    }

    pthread_mutex_unlock(&epoll_lock);

    if (result != 0) {
        errno = result;

        return -1;
    }

    return 0;
}

static short poll_events(uint32_t events) {
    short result = 0;

    if ((events & (EPOLLIN | EPOLLRDNORM)) != 0)
        result |= POLLIN;

    if ((events & (EPOLLOUT | EPOLLWRNORM)) != 0)
        result |= POLLOUT;

    if ((events & EPOLLPRI) != 0)
        result |= POLLPRI;

    return result;
}

static uint32_t epoll_events(short events) {
    uint32_t result = 0;

    if ((events & POLLIN) != 0)
        result |= EPOLLIN;

    if ((events & POLLOUT) != 0)
        result |= EPOLLOUT;

    if ((events & POLLPRI) != 0)
        result |= EPOLLPRI;

    if ((events & POLLERR) != 0)
        result |= EPOLLERR;

    if ((events & POLLHUP) != 0)
        result |= EPOLLHUP;

    if ((events & POLLNVAL) != 0)
        result |= EPOLLERR;

    return result;
}

static int host_epoll_wait(int epfd, struct epoll_event* events, int maxevents,
                           int timeout) {
    if (events == NULL || maxevents <= 0) {
        errno = EINVAL;

        return -1;
    }

    if (timeout < 0)
        timeout = -1;

    struct pollfd poll_fds[epoll_max_entries];

    struct {
        uint64_t data;
        uint32_t events;
        int      index;
    } map[epoll_max_entries];

    unsigned count = 0;

    pthread_mutex_lock(&epoll_lock);
    initialize_instances();

    struct epoll_instance* instance = find_instance(epfd);
    if (instance == NULL) {
        pthread_mutex_unlock(&epoll_lock);

        errno = EBADF;

        return -1;
    }

    for (unsigned index = 0; index < instance->count; ++index) {
        struct epoll_entry* entry = &instance->entries[index];

        if (entry->disabled)
            continue;

        poll_fds[count].fd      = entry->fd;
        poll_fds[count].events  = poll_events(entry->events);
        poll_fds[count].revents = 0;

        map[count].events = entry->events;
        map[count].data   = entry->data;
        map[count].index  = (int) index;

        ++count;
    }

    pthread_mutex_unlock(&epoll_lock);

    int ready = poll(poll_fds, count, timeout);
    if (ready < 0)
        return -1;

    int delivered = 0;

    pthread_mutex_lock(&epoll_lock);

    for (unsigned index = 0; index < count; ++index) {
        struct epoll_entry* entry = &instance->entries[map[index].index];

        /* A concurrent DEL may have reused the slot; only the same fd still
         * belongs to this snapshot entry. */
        int same = entry->fd == poll_fds[index].fd;
        int edge = same && (entry->events & EPOLLET) != 0;

        if (edge && poll_fds[index].revents == 0) {
            /* The descriptor went quiet, so the next readiness is an edge
             * again even if it reports the same bits as the last delivery. */
            entry->last_ready = 0;

            continue;
        }

        if (poll_fds[index].revents == 0)
            continue;

        if (delivered >= maxevents)
            continue;

        uint32_t revents = epoll_events(poll_fds[index].revents);

        if (edge) {
            if ((revents & ~entry->last_ready) == 0)
                continue;

            entry->last_ready = revents;
        }

        events[delivered].events   = revents;
        events[delivered].data.u64 = map[index].data;

        ++delivered;

        if ((map[index].events & EPOLLONESHOT) != 0 && same) {
            entry->disabled   = 1;
            entry->last_ready = 0;
        }
    }

    pthread_mutex_unlock(&epoll_lock);

    return delivered;
}

static int host_epoll_pwait(int epfd, struct epoll_event* events, int maxevents,
                            int timeout, const sigset_t* sigmask) {
    (void) sigmask;

    return host_epoll_wait(epfd, events, maxevents, timeout);
}

long __astia_epoll_create1_call(int flags) {
    int rc = host_epoll_create1(flags);

    return rc < 0 ? -errno : rc;
}

long __astia_epoll_ctl_call(int epfd, int operation, int fd,
                            const struct astia_epoll_event* event) {
    struct epoll_event value;

    if (event != NULL) {
        value.events   = event->events;
        value.data.u64 = event->data;
    }

    int rc = host_epoll_ctl(epfd, operation, fd, event != NULL ? &value : NULL);

    return rc < 0 ? -errno : rc;
}

long __astia_epoll_wait_call(int epfd, struct astia_epoll_event* events, int maxevents,
                             int timeout) {
    struct epoll_event batch[64];

    if (events == NULL || maxevents <= 0)
        return -EINVAL;

    if (maxevents > 64)
        maxevents = 64;

    int rc = host_epoll_wait(epfd, batch, maxevents, timeout);
    if (rc < 0)
        return -errno;

    for (int index = 0; index < rc; ++index) {
        events[index].events = batch[index].events;
        events[index].data   = batch[index].data.u64;
    }

    return rc;
}

long __astia_epoll_pwait_call(int epfd, struct astia_epoll_event* events, int maxevents,
                              int timeout, const void* sigmask) {
    (void) sigmask;

    return __astia_epoll_wait_call(epfd, events, maxevents, timeout);
}

void __astia_epoll_close_call(int fd) {
    pthread_mutex_lock(&epoll_lock);
    initialize_instances();

    struct epoll_instance* instance = find_instance(fd);
    if (instance != NULL)
        instance->handle = -1;

    pthread_mutex_unlock(&epoll_lock);
}
