/*
 * Host tests link src/process/signal.c without a kernel ABI to return to, so
 * the restorer only has to exist: sigaction() stores its address in the
 * disposition the test installs.
 */
__attribute__((noreturn)) void astia_signal_trampoline(void) {
    __builtin_trap();
}
