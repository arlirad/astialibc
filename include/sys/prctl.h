#pragma once

#ifdef __cplusplus
extern "C" {
#endif

#define PR_SET_NAME 15
#define PR_GET_NAME 16
/* Linux numbering.  Astia's prctl() is a stub today, so the values only
   let portable callers compile and probe. */
#define PR_GET_DUMPABLE 3
#define PR_SET_DUMPABLE 4

int prctl(int option, ...);

#ifdef __cplusplus
}
#endif
