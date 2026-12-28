#pragma once

#ifdef __cplusplus
extern "C" {
#endif

#include <astia/api/termios.h>

/* Linux-compatible ioctl request encoding.  Drivers that use _IOW/_IOR/_IOWR
 * describe their fixed payload size in the request; libc passes that size to
 * the kernel, where the bound driver validates it against its ioctl layout. */
#define _IOC_NRBITS 8
#define _IOC_TYPEBITS 8
#define _IOC_SIZEBITS 14
#define _IOC_DIRBITS 2

#define _IOC_NRSHIFT 0
#define _IOC_TYPESHIFT (_IOC_NRSHIFT + _IOC_NRBITS)
#define _IOC_SIZESHIFT (_IOC_TYPESHIFT + _IOC_TYPEBITS)
#define _IOC_DIRSHIFT (_IOC_SIZESHIFT + _IOC_SIZEBITS)

#define _IOC_NONE 0U
#define _IOC_WRITE 1U
#define _IOC_READ 2U

#define _IOC_DIRBITS_MASK ((1UL << _IOC_DIRBITS) - 1)
#define _IOC_NR(x) (((x) >> _IOC_NRSHIFT) & ((1UL << _IOC_NRBITS) - 1))
#define _IOC_TYPE(x) (((x) >> _IOC_TYPESHIFT) & ((1UL << _IOC_TYPEBITS) - 1))
#define _IOC_SIZE(x) (((x) >> _IOC_SIZESHIFT) & ((1UL << _IOC_SIZEBITS) - 1))
#define _IOC_DIR(x) (((x) >> _IOC_DIRSHIFT) & _IOC_DIRBITS_MASK)

#define _IOC(dir, type, nr, size)                 \
    (((unsigned long) (dir) << _IOC_DIRSHIFT) |   \
     ((unsigned long) (type) << _IOC_TYPESHIFT) | \
     ((unsigned long) (nr) << _IOC_NRSHIFT) |     \
     ((unsigned long) (size) << _IOC_SIZESHIFT))

#define _IO(type, nr) _IOC(_IOC_NONE, (type), (nr), 0)
#define _IOR(type, nr, size) _IOC(_IOC_READ, (type), (nr), sizeof(size))
#define _IOW(type, nr, size) _IOC(_IOC_WRITE, (type), (nr), sizeof(size))
#define _IOWR(type, nr, size) _IOC(_IOC_READ | _IOC_WRITE, (type), (nr), sizeof(size))

#ifndef TIOCGPTN
#define TIOCGPTN 0x80045430UL
#define TIOCSPTLCK 0x40045431UL
#define TIOCGPTLCK 0x80045439UL
#endif

/* Requests the kernel may not implement; ENOTTY is a valid answer. */
#ifndef FIONREAD
#define FIONREAD 0x541bUL
#endif
#ifndef FIONBIO
#define FIONBIO 0x5421UL
#endif
#ifndef FIOCLEX
#define FIOCLEX 0x5451UL
#endif
#ifndef FIONCLEX
#define FIONCLEX 0x5450UL
#endif
#ifndef TIOCGSID
#define TIOCGSID 0x5429UL
#endif

int ioctl(int fd, unsigned long request, ...);

#ifdef __cplusplus
}
#endif
