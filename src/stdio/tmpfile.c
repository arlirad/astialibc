#include <errno.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

/*
 * POSIX temporary files.  tmpfile() creates the file through mkstemp(),
 * removes the name immediately so nothing is left behind when the process
 * exits, and hands the descriptor to the ordinary FILE machinery.
 */

FILE* tmpfile(void) {
    char path[] = P_tmpdir "/astia-XXXXXX";
    int  fd;

    FILE* stream;

    fd = mkstemp(path);
    if (fd < 0)
        return NULL;

    if (unlink(path) != 0) {
        int error = errno;

        (void) close(fd);

        errno = error;

        return NULL;
    }

    stream = fdopen(fd, "w+b");
    if (stream == NULL) {
        int error = errno;

        (void) close(fd);

        errno = error;

        return NULL;
    }

    return stream;
}

char* tmpnam(char* s) {
    static char buffer[L_tmpnam];

    char* target = s != NULL ? s : buffer;

    memcpy(target, P_tmpdir "/astia-XXXXXX", sizeof(P_tmpdir "/astia-XXXXXX"));

    return mktemp(target);
}
