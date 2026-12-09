#pragma once

/// Restorer the kernel enters after a signal handler returns: it restores the
/// interrupted context with rt_sigreturn.  Each architecture provides it in
/// src/arch/<arch>/process/signal_trampoline.c.
void astia_signal_trampoline(void);
