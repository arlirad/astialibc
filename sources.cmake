# Single enumeration of the libc translation units.
#
# Grouped by the C/POSIX family the file primarily implements; the directories
# mirror the public headers and keep the build lists from drifting apart.
set(ASTIA_LIBC_CORE_SOURCES
  src/aio/aio.c
  src/aio/backend_aio.c
  src/aio/time_aio.c
  src/aio/time_sleep_aio.c
  src/fs/account_fields.c
  src/fs/database_line.c
  src/fs/dirent.c
  src/fs/group.c
  src/fs/mntent.c
  src/fs/flock.c
  src/fs/path.c
  src/fs/pwd.c
  src/fs/realpath.c
  src/fs/stat.c
  src/fs/statvfs.c
  src/io/epoll.c
  src/io/epoll_port.c
  src/io/ioctl.c
  src/io/poll.c
  src/io/pty.c
  src/io/select.c
  src/io/socket.c
  src/io/termcap.c
  src/io/termios.c
  src/io/uio.c
  src/locale/locale.c
  src/math/math.c
  src/net/inet.c
  src/net/netdb.c
  src/net/resolv_codec.c
  src/process/atfork.c
  src/process/dlfcn.c
  src/process/prctl.c
  src/process/priority.c
  src/process/process.c
  src/process/rlimit.c
  src/process/semaphore.c
  src/process/setjmp.c
  src/process/signal.c
  src/process/signal_name.c
  src/process/spawn.c
  src/regex/regcomp.c
  src/regex/regexec.c
  src/regex/regerror.c
  src/regex/tre-mem.c
  src/stdio/file.c
  src/stdio/printf.c
  src/stdio/tmpfile.c
  src/stdio/scanf.c
  src/stdio/snprintf.c
  src/stdlib/assert.c
  src/stdlib/getopt.c
  src/stdlib/getopt_long.c
  src/stdlib/arc4random.c
  src/stdlib/malloc.c
  src/stdlib/stdlib.c
  src/string/ctype.c
  src/string/fnmatch.c
  src/string/glob.c
  src/string/libgen.c
  src/string/string.c
  src/string/wchar.c
  src/sys/crypt.c
  src/sys/cwd_port.c
  src/sys/errno.c
  src/sys/mman.c
  src/sys/random.c
  src/sys/syslog.c
  src/sys/syslog_sink.c
  src/sys/unistd.c
  src/sys/utsname.c
  src/time/itimer_aio.c
  src/time/strptime.c
  src/time/time.c
  src/time/times.c
)

# AArch64 bring-up: the long-double math port is x87 assembly.  It is excluded
# from the first cross build; programs that need it wait for the AArch64
# implementations.
if (CMAKE_SYSTEM_PROCESSOR STREQUAL "aarch64")
    list(REMOVE_ITEM ASTIA_LIBC_CORE_SOURCES src/math/math.c)
    list(APPEND ASTIA_LIBC_CORE_SOURCES src/math/math_aarch64.c src/math/fma_aarch64.c)
endif ()

# The archive keeps the Astia-side AIO port; the host tests link their own
# backend in front of the archive instead.
set(ASTIA_LIBC_ARCHIVE_EXTRA_SOURCES
  src/aio/process_aio.c
  src/net/ifreq.c
  src/net/resolv.c
)

# The shared and freestanding userspace variants carry both the pthread
# objects and the Astia-side AIO port.
set(ASTIA_LIBC_SHARED_EXTRA_SOURCES
  src/process/pthread.c
  src/process/pthread_once.c
  src/aio/process_aio.c
  src/net/ifreq.c
  src/net/resolv.c
)

set(ASTIA_LIBC_ALL_SOURCES
  ${ASTIA_LIBC_CORE_SOURCES}
  ${ASTIA_LIBC_ARCHIVE_EXTRA_SOURCES}
  ${ASTIA_LIBC_SHARED_EXTRA_SOURCES}
)
list(REMOVE_DUPLICATES ASTIA_LIBC_ALL_SOURCES)
