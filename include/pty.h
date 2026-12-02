#pragma once

#include <sys/types.h>

#include <termios.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Minimum capacity, including the terminating NUL, that openpty() requires
 * for its `name` buffer.  openpty() writes at most this many bytes and fails
 * with ERANGE instead of truncating a name that does not fit. */
#define PTY_NAME_MAX 32

int openpty(int* master, int* slave, char* name, const struct termios* termp,
            const struct winsize* winp);

/* openpty(), fork(), and the child's session/slave setup in one call.  The
   child returns 0 with the slave on standard input, output and error. */
pid_t forkpty(int* master, char* name, const struct termios* termp,
              const struct winsize* winp);

#ifdef __cplusplus
}
#endif
