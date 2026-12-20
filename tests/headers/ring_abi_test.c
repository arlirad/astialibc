/* Pins the user/kernel ABI boundary around the time values and the shared AIO
 * ring header.  The kernel ABI structures are fixed-width int64 pairs, while
 * the public timeval follows time_t/suseconds_t; the ring header is the same
 * layout on both sides of the syscall.  These checks are formulas, not
 * host-specific numbers, so a cross build of this file pins the target too. */
#include <astia/api/aio.h>
#include <astia/api/syscalls.h>

#include "support/check.h"
#include <sys/resource.h>
#include <sys/time.h>

#include <stddef.h>
#include <stdint.h>
#include <time.h>

#define ABI_ROUND_UP(value, align) (((value) + (align) - 1) / (align) * (align))

/* ---- kernel time ABI: always two int64 fields ---- */
_Static_assert(sizeof(astia_timeval) == 16, "astia_timeval is two int64 fields");
_Static_assert(offsetof(astia_timeval, tv_sec) == 0, "astia_timeval.tv_sec");
_Static_assert(offsetof(astia_timeval, tv_usec) == 8, "astia_timeval.tv_usec");
_Static_assert(sizeof(astia_timespec) == 16, "astia_timespec is two int64 fields");
_Static_assert(sizeof(astia_itimerval) == 2 * sizeof(astia_timeval),
               "astia_itimerval is two astia_timeval");

/* ---- public time structures ---- */
_Static_assert(offsetof(struct timeval, tv_sec) == 0, "timeval.tv_sec first");
_Static_assert(offsetof(struct timeval, tv_usec) == sizeof(time_t),
               "timeval.tv_usec follows time_t");
_Static_assert(sizeof(struct timeval) ==
                   ABI_ROUND_UP(sizeof(time_t) + sizeof(suseconds_t),
                                _Alignof(struct timeval)),
               "timeval is time_t + suseconds_t with tail padding");
_Static_assert(sizeof(struct itimerval) == 2 * sizeof(struct timeval),
               "itimerval is two timeval");

/* rusage begins with the two timevals the kernel separately reports. */
_Static_assert(offsetof(struct rusage, ru_utime) == 0, "rusage.ru_utime first");
_Static_assert(offsetof(struct rusage, ru_stime) == sizeof(struct timeval),
               "rusage.ru_stime follows ru_utime");
_Static_assert(sizeof(struct rusage) == 2 * sizeof(struct timeval) + 14 * sizeof(long),
               "rusage is two timeval and fourteen longs");

/* ---- shared AIO ring header: one layout for kernel and userspace ---- */
_Static_assert(offsetof(astia_rings, magic) == 0, "rings magic");
_Static_assert(offsetof(astia_rings, features) == 8, "rings features");
_Static_assert(offsetof(astia_rings, sq_entries) == 16, "rings sq_entries");
_Static_assert(offsetof(astia_rings, cq_entries) == 20, "rings cq_entries");
_Static_assert(offsetof(astia_rings, sq_off) == 24, "rings sq_off");
/* 0x1c: the field both ppc32 crash reports point at. */
_Static_assert(offsetof(astia_rings, cq_off) == 0x1c, "rings cq_off at 0x1c");
_Static_assert(offsetof(astia_rings, sqes_off) == 32, "rings sqes_off");
_Static_assert(offsetof(astia_rings, cqes_off) == 36, "rings cqes_off");
_Static_assert(sizeof(astia_rings) == 64, "rings header ABI");

_Static_assert(sizeof(astia_sqe) == 48, "sqe ABI");
_Static_assert(offsetof(astia_sqe, offset) == 16, "sqe offset");
_Static_assert(offsetof(astia_sqe, address) == 24, "sqe address");
_Static_assert(offsetof(astia_sqe, length) == 32, "sqe length");
_Static_assert(offsetof(astia_sqe, aux) == 36, "sqe aux");
_Static_assert(offsetof(astia_sqe, user_data) == 40, "sqe user_data");
_Static_assert(sizeof(astia_cqe) == 16, "cqe ABI");

int main(void) {
    astia_rings rings = {0};

    rings.cq_off = 0x1c;

    CHECK(*(const uint32_t*) ((const uint8_t*) &rings + 0x1c) == rings.cq_off);

    /* A Y2038-sized value survives the public field type. */
    struct timeval value = {0};

    value.tv_sec = (time_t) UINT64_C(4102444800);

    CHECK((uint64_t) value.tv_sec == UINT64_C(4102444800));

    return fails != 0;
}
