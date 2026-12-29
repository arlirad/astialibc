#include <astia/api/gfx.h>

#include "internal/file_port.h"
#include "internal/net_ifreq.h"
#include <sys/ioctl.h>

#include <errno.h>
#include <stdarg.h>
#include <termios.h>
#include <unistd.h>

#define ASTIA_GENERIC_IOCTL_MAX_BYTES 512u

static int generic_ioctl_length(unsigned long request, size_t* length) {
    const unsigned long raw  = request & 0xffffffffUL;
    const unsigned long dir  = _IOC_DIR(raw);
    const unsigned long size = _IOC_SIZE(raw);

    if (dir == 0) {
        if (size != 0)
            return 0;

        *length = 0;

        return 1;
    }

    if (size > ASTIA_GENERIC_IOCTL_MAX_BYTES)
        return 0;

    *length = (size_t) size;

    return 1;
}

int ioctl(int fd, unsigned long request, ...) {
    va_list ap;
    void*   arg;

    size_t length = 0;
    long   rc;

    if (fd < 0) {
        errno = EBADF;

        return -1;
    }

    if (request == TIOCSCTTY) {
        arg = NULL;
    }
    else {
        va_start(ap, request);

        arg = va_arg(ap, void*);

        va_end(ap);
    }

    /* Legacy <net/if.h> requests are a Linux ABI that libc emulates over the
     * netlink control socket; the kernel never sees them. */
    if (__astia_ifreq_supported(request)) {
        rc = __astia_ifreq_ioctl(fd, request, arg);
        if (rc < 0) {
            errno = (int) -rc;

            return -1;
        }

        return (int) rc;
    }

    if (request == TCGETS || request == TCSETS || request == TCSETSW ||
        request == TCSETSF) {
        length = sizeof(struct termios);
    }
    else if (request == TCFLSH) {
        length = sizeof(int);
    }
    else if (request == TCSBRK || request == TCXONC) {
        length = sizeof(int);
    }
    else if (request == TIOCGWINSZ || request == TIOCSWINSZ) {
        length = sizeof(struct winsize);
    }
    else if (request == TIOCGPGRP || request == TIOCSPGRP) {
        length = sizeof(int);
    }
    else if (request == TIOCGPTN || request == TIOCSPTLCK || request == TIOCGPTLCK) {
        length = sizeof(int);
    }
    else if (request == TIOCSCTTY) {
        length = 0;
    }
    else if (request == TIOCGNAME) {
        length = sizeof(struct astia_tty_name);
    }
    else if (request == GFX_IOCTL_GET_INFO) {
        length = sizeof(struct gfx_info);
    }
    else if (request == GFX_IOCTL_ALLOC_BUFFER) {
        length = sizeof(struct gfx_alloc);
    }
    else if (request == GFX_IOCTL_FREE_BUFFER) {
        length = sizeof(struct gfx_handle);
    }
    else if (request == GFX_IOCTL_EXPORT_BUFFER) {
        length = sizeof(struct gfx_fd_export);
    }
    else if (request == GFX_IOCTL_IMPORT_BUFFER) {
        length = sizeof(struct gfx_fd_import);
    }
    else if (request == GFX_IOCTL_IMPORT_DMABUF) {
        length = sizeof(struct gfx_dmabuf_import);
    }
    else if (request == GFX_IOCTL_CREATE_SCANOUT) {
        length = sizeof(struct gfx_scanout_desc);
    }
    else if (request == GFX_IOCTL_PAGE_FLIP) {
        length = sizeof(struct gfx_flip);
    }
    else if (request == GFX_IOCTL_WAIT_VBLANK) {
        length = sizeof(struct gfx_vblank);
    }
    else if (request == GFX_IOCTL_DESTROY_SCANOUT || request == GFX_IOCTL_TAKE_MASTER ||
             request == GFX_IOCTL_DROP_MASTER) {
        arg = NULL;
    }
    else if (!generic_ioctl_length(request, &length)) {
        errno = ENOTTY;

        return -1;
    }

    rc = __astia_fio_ioctl(fd, request, arg, length);
    if (rc < 0) {
        errno = (int) -rc;

        return -1;
    }

    return (int) rc;
}
