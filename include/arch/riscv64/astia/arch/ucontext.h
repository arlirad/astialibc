#pragma once

/* The machine context handed to a signal handler is the kernel's saved
 * signal context; this port exposes its register names directly. */
#include "signal_context.h"

typedef astia_riscv64_signal_context_t mcontext_t;
