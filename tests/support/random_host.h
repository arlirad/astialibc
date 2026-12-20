#pragma once

/* Test controls for the getrandom() host seam in random_host.c.  With no
 * injection queued every request is passed through to the host kernel. */
void     random_host_fail_next(int error, unsigned count);
unsigned random_host_calls(void);
