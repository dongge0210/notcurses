// notcurses MSVC compatibility layer -- clock/time declarations.
//
// UCRT has no POSIX clock_gettime/clock_nanosleep/nanosleep/gettimeofday.
// compat.c implements these on top of QueryPerformanceCounter and
// GetSystemTimeAsFileTime for MSVC builds.
#ifndef NOTCURSES_MSVC_MSVC_TIME_H
#define NOTCURSES_MSVC_MSVC_TIME_H

#ifndef _MSC_VER
#error "this header is only for MSVC builds"
#endif

#include <time.h>

#ifdef __cplusplus
extern "C" {
#endif

#ifndef CLOCK_REALTIME
#define CLOCK_REALTIME 0
#endif
#ifndef CLOCK_MONOTONIC
#define CLOCK_MONOTONIC 1
#endif
#ifndef TIMER_ABSTIME
#define TIMER_ABSTIME 1
#endif

#ifndef NOTCURSES_CLOCKID_T_DEFINED
#define NOTCURSES_CLOCKID_T_DEFINED
typedef int clockid_t;
#endif

struct timespec;
#ifndef _TIMEVAL_DEFINED
struct timeval;
#endif

int clock_gettime(clockid_t clockid, struct timespec* ts);
int nanosleep(const struct timespec* req, struct timespec* rem);
int clock_nanosleep(clockid_t clockid, int flags,
                    const struct timespec* request,
                    struct timespec* remain);
int gettimeofday(struct timeval* tv, void* tz);

#ifdef __cplusplus
}
#endif

#endif
