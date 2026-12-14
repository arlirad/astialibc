#pragma once

#include <astia/api/termios.h>

#define _POSIX_VDISABLE 0

/* Default control characters.  The kernel ABI defines the c_cc slot
   names (VINTR, ...); these are the characters a terminal starts with,
   using the same values as glibc.  Slots the 11-byte c_cc cannot hold
   (VEOL, VWERASE, ...) are deliberately not defined. */
#define CINTR 3
#define CQUIT 28
#define CERASE 127
#define CKILL 21
#define CEOF 4
#define CSTART 17
#define CSTOP 19
#define CSUSP 26

#define TCSANOW 0
#define TCSADRAIN 1
#define TCSAFLUSH 2

#ifdef __cplusplus
extern "C" {
#endif

int     tcgetattr(int fd, struct termios* termios_p);
int     tcsetattr(int fd, int actions, const struct termios* termios_p);
int     tcsendbreak(int fd, int duration);
int     tcdrain(int fd);
int     tcflush(int fd, int queue_selector);
int     tcflow(int fd, int action);
speed_t cfgetispeed(const struct termios* termios_p);
speed_t cfgetospeed(const struct termios* termios_p);
int     cfsetispeed(struct termios* termios_p, speed_t speed);
int     cfsetospeed(struct termios* termios_p, speed_t speed);
int     cfsetspeed(struct termios* termios_p, speed_t speed);
void    cfmakeraw(struct termios* termios_p);

#ifdef __cplusplus
}
#endif
