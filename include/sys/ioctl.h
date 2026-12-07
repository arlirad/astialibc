#pragma once

#ifdef __cplusplus
extern "C" {
#endif

#include <astia/api/termios.h>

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
