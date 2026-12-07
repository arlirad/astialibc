#include <sys/epoll.h>

#include <assert.h>
#include <errno.h>
#include <string.h>
#include <unistd.h>

static void test_epoll_basic(void) {
    struct epoll_event event;
    struct epoll_event ready;

    int  pipe_fds[2];
    int  epfd;
    char byte = 0;

    assert(pipe(pipe_fds) == 0);

    epfd = epoll_create1(EPOLL_CLOEXEC);

    assert(epfd >= 0);

    memset(&event, 0, sizeof event);

    event.events   = EPOLLIN;
    event.data.u64 = 0x1234567890abcdefull;

    assert(epoll_ctl(epfd, EPOLL_CTL_ADD, pipe_fds[0], &event) == 0);
    assert(epoll_ctl(epfd, EPOLL_CTL_ADD, pipe_fds[0], &event) == -1 && errno == EEXIST);
    assert(epoll_wait(epfd, &ready, 1, 0) == 0);

    assert(write(pipe_fds[1], "x", 1) == 1);

    memset(&ready, 0, sizeof ready);

    assert(epoll_wait(epfd, &ready, 1, 1000) == 1);
    assert((ready.events & EPOLLIN) != 0);
    assert(ready.data.u64 == 0x1234567890abcdefull);
    assert(read(pipe_fds[0], &byte, 1) == 1);

    assert(epoll_ctl(epfd, EPOLL_CTL_MOD, pipe_fds[0], &event) == 0);
    assert(epoll_ctl(epfd, EPOLL_CTL_DEL, pipe_fds[0], NULL) == 0);
    assert(epoll_ctl(epfd, EPOLL_CTL_DEL, pipe_fds[0], NULL) == -1 && errno == ENOENT);

    assert(close(epfd) == 0);
    assert(close(pipe_fds[0]) == 0);
    assert(close(pipe_fds[1]) == 0);
}

static void test_epoll_oneshot(void) {
    struct epoll_event event;
    struct epoll_event ready;

    int pipe_fds[2];
    int epfd;

    assert(pipe(pipe_fds) == 0);

    epfd = epoll_create1(0);

    assert(epfd >= 0);

    memset(&event, 0, sizeof event);

    event.events  = EPOLLIN | EPOLLONESHOT;
    event.data.fd = pipe_fds[0];

    assert(epoll_ctl(epfd, EPOLL_CTL_ADD, pipe_fds[0], &event) == 0);
    assert(write(pipe_fds[1], "x", 1) == 1);
    assert(epoll_wait(epfd, &ready, 1, 1000) == 1);
    assert(ready.data.fd == pipe_fds[0]);
    assert(epoll_wait(epfd, &ready, 1, 0) == 0);
    assert(epoll_ctl(epfd, EPOLL_CTL_MOD, pipe_fds[0], &event) == 0);
    assert(epoll_wait(epfd, &ready, 1, 1000) == 1);

    assert(close(epfd) == 0);
    assert(close(pipe_fds[0]) == 0);
    assert(close(pipe_fds[1]) == 0);
}

static void test_epoll_edge_triggered(void) {
    struct epoll_event event;
    struct epoll_event ready;

    int  pipe_fds[2];
    int  epfd;
    char byte = 0;

    assert(pipe(pipe_fds) == 0);

    epfd = epoll_create1(EPOLL_CLOEXEC);

    assert(epfd >= 0);

    memset(&event, 0, sizeof event);

    event.events   = EPOLLIN | EPOLLET;
    event.data.u64 = 0xabc;

    assert(epoll_ctl(epfd, EPOLL_CTL_ADD, pipe_fds[0], &event) == 0);
    assert(epoll_wait(epfd, &ready, 1, 0) == 0);

    assert(write(pipe_fds[1], "x", 1) == 1);
    assert(epoll_wait(epfd, &ready, 1, 1000) == 1);
    assert((ready.events & EPOLLIN) != 0);

    /* Data is still buffered and no new edge arrived. */
    assert(epoll_wait(epfd, &ready, 1, 0) == 0);

    assert(read(pipe_fds[0], &byte, 1) == 1);
    assert(epoll_wait(epfd, &ready, 1, 0) == 0);

    assert(write(pipe_fds[1], "y", 1) == 1);
    assert(epoll_wait(epfd, &ready, 1, 1000) == 1);
    assert(epoll_wait(epfd, &ready, 1, 0) == 0);
    assert(read(pipe_fds[0], &byte, 1) == 1);

    assert(close(epfd) == 0);
    assert(close(pipe_fds[0]) == 0);
    assert(close(pipe_fds[1]) == 0);
}

static void test_epoll_ctl_validation(void) {
    struct epoll_event event;

    int pipe_fds[2];
    int epfd;

    assert(pipe(pipe_fds) == 0);

    epfd = epoll_create1(0);

    assert(epfd >= 0);

    memset(&event, 0, sizeof event);

    event.events = EPOLLIN;

    errno = 0;

    assert(epoll_ctl(epfd, EPOLL_CTL_ADD, -1, &event) == -1 && errno == EBADF);

    errno = 0;

    assert(epoll_ctl(epfd, EPOLL_CTL_ADD, epfd, &event) == -1 && errno == EINVAL);

    errno = 0;

    assert(epoll_ctl(epfd, EPOLL_CTL_ADD, 1 << 20, &event) == -1 && errno == EBADF);

    errno = 0;

    assert(epoll_ctl(epfd, EPOLL_CTL_DEL, pipe_fds[0], NULL) == -1 && errno == ENOENT);

    errno = 0;

    assert(epoll_ctl(epfd, 99, pipe_fds[0], &event) == -1 && errno == EINVAL);

    assert(close(epfd) == 0);
    assert(close(pipe_fds[0]) == 0);
    assert(close(pipe_fds[1]) == 0);
}

int main(void) {
    test_epoll_basic();
    test_epoll_oneshot();
    test_epoll_edge_triggered();
    test_epoll_ctl_validation();

    return 0;
}
