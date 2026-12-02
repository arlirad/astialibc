#include <signal.h>

/*
 * astia libc — signal descriptions.
 *
 * strsignal() and the historical sys_siglist array back the diagnostic
 * messages shells and coreutils print for a terminating signal.  NSIG is
 * the complete table: signals outside it have no name.
 */
const char* const sys_siglist[NSIG] = {
    "Unknown signal 0",
    "Hangup",
    "Interrupt",
    "Quit",
    "Illegal instruction",
    "Trace/breakpoint trap",
    "Aborted",
    "Bus error",
    "Floating point exception",
    "Killed",
    "User defined signal 1",
    "Segmentation fault",
    "User defined signal 2",
    "Broken pipe",
    "Alarm clock",
    "Terminated",
    "Stack fault",
    "Child exited",
    "Continued",
    "Stopped (signal)",
    "Stopped",
    "Stopped (tty input)",
    "Stopped (tty output)",
    "Urgent I/O condition",
    "CPU time limit exceeded",
    "File size limit exceeded",
    "Virtual timer expired",
    "Profiling timer expired",
    "Window changed",
    "I/O possible",
    "Power failure",
    "Bad system call",
};

char* strsignal(int signal_number) {
    if (signal_number < 0 || signal_number >= NSIG)
        return (char*) "Unknown signal";

    return (char*) sys_siglist[signal_number];
}
