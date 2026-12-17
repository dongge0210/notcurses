#ifndef NOTCURSES_COMPAT
#define NOTCURSES_COMPAT

#if defined(_MSC_VER) && !defined(__clang__)
#ifndef __attribute__
#define __attribute__(x)
#endif
#endif

#ifdef __cplusplus
extern "C" {
#endif

#include <time.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <wchar.h>
#if defined(_MSC_VER)
#include "msvc/msvc_time.h"
#include <unistd.h>
#include <io.h>
#ifndef NOTCURSES_PID_T_DEFINED
#define NOTCURSES_PID_T_DEFINED
typedef int pid_t;
#endif
#ifndef NOTCURSES_SSIZE_T_DEFINED
#define NOTCURSES_SSIZE_T_DEFINED
typedef intptr_t ssize_t;
#endif
#ifndef restrict
#define restrict __restrict
#endif
#ifndef strdup
#define strdup _strdup
#endif
#ifndef strcasecmp
#define strcasecmp _stricmp
#define strncasecmp _strnicmp
#endif
#ifndef fwide
#define fwide(fp, mode) 0
#endif
#endif
#include <pthread.h>
#include <sys/types.h>

#if defined(_MSC_VER)
#ifndef EWOULDBLOCK
#define EWOULDBLOCK EAGAIN
#endif
#ifndef EINTR
#define EINTR 4
#endif
#endif

#define NANOSECS_IN_SEC 1000000000ul

#ifdef __APPLE__
#define TIMER_ABSTIME 1
#endif

#ifdef  _WIN32
static inline char
path_separator(void){
  return '\\';
}
#define NL "\r\n"
#include <lmcons.h>
#include <winsock2.h>
#define tcgetattr(x, y) (0)
#define tcsetattr(x, y, z) (0)
#define ECHO      0
#define ICANON    0
#define ICRNL     0
#define INLCR     0
#define ISIG      0
#define TCSAFLUSH 0
#define TCSANOW   0
#define O_NOCTTY  0
#ifdef _MSC_VER
#define O_CLOEXEC _O_NOINHERIT
#else
#define O_CLOEXEC O_NOINHERIT
#endif
#define O_NONBLOCK 0
#define O_DIRECTORY 0
#define S_IFLNK 0
#define SA_SIGINFO 0
#define SA_RESETHAND 0
#define SIGQUIT 0
#define SIGCONT 0
#define SIGWINCH 0
#define SIGSTOP 0
#if defined(__MINGW32__)
#define gettimeofday mingw_gettimeofday
#endif
#define sigaddset(x, y)
#define sigdelset(x, y) ((void)(x), (void)(y))
#define sigfillset(x) ((void)(x))
#define sigemptyset(x) ((void)(x))
typedef struct siginfo_t {
  int aieeee;
} siginfo_t;
#define sigset_t int
#define nl_langinfo(x) "UTF-8"
static inline int nc_msvc_ppoll(struct pollfd* fds, unsigned long nfds,
                                const struct timespec* ts, const void* sigmask){
  (void)sigmask;
  int timeout = -1;
  if(ts != NULL){
    long long ms = (long long)ts->tv_sec * 1000LL + ts->tv_nsec / 1000000L;
    timeout = ms > 0x7FFFFFFFLL ? 0x7FFFFFFF : (int)ms;
  }
  return WSAPoll(fds, nfds, timeout);
}
#define ppoll(w, x, y, z) nc_msvc_ppoll((w), (x), (y), (z))
pid_t waitpid(pid_t pid, int* ret, int flags);
struct winsize {
 unsigned short ws_row;
 unsigned short ws_col;
 unsigned short ws_xpixel;
 unsigned short ws_ypixel;
};
#define WNOHANG 0
#else
static inline char
path_separator(void){
  return '/';
}
#define NL "\n"
#include <poll.h>
#include <termios.h>
#include <sys/wait.h>
#include <sys/time.h>
#include <sys/mman.h>
#include <sys/ioctl.h>
#endif

// get the default data directory (heap-allocated). on unix, this is compiled
// in from builddef.h. on windows, we try to look it up in the registry (it
// ought have been written during installation), and fall back to builddef.h.
char* notcurses_data_dir(void);

// MSVC deprecates strerror() in favor of strerror_s() (C4996). provide a
// uniform wrapper: on POSIX it is plain strerror(), while on MSVC it uses a
// thread-local buffer filled by strerror_s(). the returned pointer is only
// valid until the next call from the same thread.
#if defined(_MSC_VER) && !defined(__clang__)
// file scope: MSVC only guarantees __declspec(thread) for objects with static
// storage duration at file scope (function-local ones can raise C2483).
static __declspec(thread) char nc_strerror_buf[256];
static inline const char*
nc_strerror(int errnum){
  if(strerror_s(nc_strerror_buf, sizeof(nc_strerror_buf), errnum)){
    snprintf(nc_strerror_buf, sizeof(nc_strerror_buf), "unknown error %d", errnum);
  }
  return nc_strerror_buf;
}
#else
static inline const char*
nc_strerror(int errnum){
  return strerror(errnum);
}
#endif

// MSVC deprecates wcsrtombs()/wcrtomb() (C4996), and its checked _s variants do
// not support the "query the required length" convention these call sites rely
// on. Windows wchar_t is UTF-16, so encode to UTF-8 directly on MSVC; POSIX
// keeps the libc behaviour. Neither wrapper writes a terminating NUL for
// nc_wcrtomb(), matching wcrtomb(), and *src is left untouched for the
// length query, matching the existing call sites.
#if defined(_MSC_VER) && !defined(__clang__)
static inline size_t
nc_msvc_wchar_to_utf8(wchar_t wc, char* s){
  uint32_t u = (uint16_t)wc;
  if(u >= 0xD800u && u <= 0xDFFFu){
    return (size_t)-1; // lone surrogate
  }
  if(s == NULL){
    return u < 0x80u ? 1 : u < 0x800u ? 2 : 3;
  }
  if(u < 0x80u){
    s[0] = (char)u;
    return 1;
  }
  if(u < 0x800u){
    s[0] = (char)(0xC0u | (u >> 6));
    s[1] = (char)(0x80u | (u & 0x3Fu));
    return 2;
  }
  s[0] = (char)(0xE0u | (u >> 12));
  s[1] = (char)(0x80u | ((u >> 6) & 0x3Fu));
  s[2] = (char)(0x80u | (u & 0x3Fu));
  return 3;
}

static inline size_t
nc_wcrtomb(char* s, wchar_t wc, mbstate_t* ps){
  (void)ps;
  return nc_msvc_wchar_to_utf8(wc, s);
}

static inline size_t
nc_wcsrtombs(char* dst, const wchar_t** src, size_t len, mbstate_t* ps){
  (void)ps;
  if(src == NULL || *src == NULL){
    return (size_t)-1;
  }
  size_t need = 0;
  for(const wchar_t* p = *src ; *p ; ++p){
    uint32_t u = (uint16_t)*p;
    if(u >= 0xD800u && u <= 0xDBFFu){
      uint16_t lo = (uint16_t)p[1];
      if(lo < 0xDC00u || lo > 0xDFFFu){
        return (size_t)-1;
      }
      ++p;
      need += 4;
    }else if(u >= 0xDC00u && u <= 0xDFFFu){
      return (size_t)-1;
    }else{
      need += u < 0x80u ? 1 : u < 0x800u ? 2 : 3;
    }
  }
  if(dst == NULL){
    return need;
  }
  if(need + 1 > len){
    return (size_t)-1;
  }
  size_t w = 0;
  for(const wchar_t* p = *src ; *p ; ++p){
    uint32_t u = (uint16_t)*p;
    if(u >= 0xD800u && u <= 0xDBFFu){
      uint16_t lo = (uint16_t)p[1];
      u = 0x10000u + ((u - 0xD800u) << 10) + (lo - 0xDC00u);
      ++p;
      dst[w++] = (char)(0xF0u | (u >> 18));
      dst[w++] = (char)(0x80u | ((u >> 12) & 0x3Fu));
      dst[w++] = (char)(0x80u | ((u >> 6) & 0x3Fu));
      dst[w++] = (char)(0x80u | (u & 0x3Fu));
    }else if(u < 0x80u){
      dst[w++] = (char)u;
    }else if(u < 0x800u){
      dst[w++] = (char)(0xC0u | (u >> 6));
      dst[w++] = (char)(0x80u | (u & 0x3Fu));
    }else{
      dst[w++] = (char)(0xE0u | (u >> 12));
      dst[w++] = (char)(0x80u | ((u >> 6) & 0x3Fu));
      dst[w++] = (char)(0x80u | (u & 0x3Fu));
    }
  }
  dst[w] = '\0';
  return w;
}
#else
static inline size_t
nc_wcrtomb(char* s, wchar_t wc, mbstate_t* ps){
  return wcrtomb(s, wc, ps);
}

static inline size_t
nc_wcsrtombs(char* dst, const wchar_t** src, size_t len, mbstate_t* ps){
  return wcsrtombs(dst, src, len, ps);
}
#endif

// Encode a Unicode scalar value held in a uint32_t (as in ncinput.id) as
// multibyte, with the same query convention as nc_wcrtomb(). MSVC has 16-bit
// wchar_t, so supplementary code points are transcoded straight from their
// scalar value; elsewhere wchar_t holds any scalar value and the libc
// converter applies.
static inline size_t
nc_ucrtomb(char* s, uint32_t uc, mbstate_t* ps){
#if defined(_MSC_VER) && !defined(__clang__)
  (void)ps;
  if(uc > 0x10FFFFu || (uc >= 0xD800u && uc <= 0xDFFFu)){
    return (size_t)-1; // not a Unicode scalar value
  }
  if(uc < 0x10000u){
    return nc_msvc_wchar_to_utf8((wchar_t)uc, s);
  }
  if(s == NULL){
    return 4;
  }
  s[0] = (char)(0xF0u | (uc >> 18));
  s[1] = (char)(0x80u | ((uc >> 12) & 0x3Fu));
  s[2] = (char)(0x80u | ((uc >> 6) & 0x3Fu));
  s[3] = (char)(0x80u | (uc & 0x3Fu));
  return 4;
#else
  if(uc > (uint32_t)WCHAR_MAX){
    return (size_t)-1;
  }
  return wcrtomb(s, (wchar_t)uc, ps);
#endif
}

// MSVC deprecates sscanf() in favor of sscanf_s() (C4996). for integer
// conversions (as used here) sscanf_s takes no additional size arguments, and
// returns the same value as sscanf().
#if defined(_MSC_VER) && !defined(__clang__)
#define nc_sscanf sscanf_s
#else
#define nc_sscanf sscanf
#endif

// initializes a pthread_cond_t to use CLOCK_MONOTONIC (as opposed to the
// default CLOCK_REALTIME) if possible. if not possible, initializes a
// regular ol' CLOCK_REALTIME condvar. this eliminates the need for
// pthread_cond_clockwait(), which is highly nonportable.
int pthread_condmonotonic_init(pthread_cond_t* cond);

int set_fd_nonblocking(int fd, unsigned state, unsigned* oldstate);
int set_fd_cloexec(int fd, unsigned state, unsigned* oldstate);

static inline uint64_t
timespec_to_ns(const struct timespec* ts){
  return ts->tv_sec * NANOSECS_IN_SEC + ts->tv_nsec;
}

static inline struct timespec*
ns_to_timespec(uint64_t ns, struct timespec* ts){
  ts->tv_sec = ns / NANOSECS_IN_SEC;
  ts->tv_nsec = ns % NANOSECS_IN_SEC;
  return ts;
}

static inline uint64_t
clock_getns(clockid_t clockid){
  struct timespec tspec;
  if(clock_gettime(clockid, &tspec) < 0){
    return 0;
  }
  return timespec_to_ns(&tspec);
}

// compatibility wrappers for code available only on certain operating systems.
// this file is not installed, but only consumed during compilation. if we're
// on an operating system which implements a given function, it won't be built.
int clock_nanosleep(clockid_t clockid, int flags,
                    const struct timespec *request,
                    struct timespec *remain);

__attribute__ ((nonnull (2))) __attribute__ ((malloc))
static inline char*
notcurses_data_path(const char* ddir, const char* f){
  char* datadir = NULL;
  if(ddir == NULL){
    datadir = notcurses_data_dir();
    if(datadir == NULL){
      return NULL;
    }
    ddir = datadir;
  }
  const size_t dlen = strlen(ddir);
  const size_t flen = strlen(f);
  // cast is for benefit of c++ callers, sigh
  char* path = (char*)malloc(dlen + 1 + flen + 1);
  if(path == NULL){
    free(datadir);
    return NULL;
  }
  // exact-size copies; avoids the MSVC-deprecated strcpy() (C4996) while
  // writing precisely the same bytes (including the NUL terminators).
  memcpy(path, ddir, dlen);
  free(datadir);
  path[dlen] = path_separator();
  memcpy(path + dlen + 1, f, flen + 1);
  return path;
}

#ifdef __cplusplus
}
#else
#ifdef _WIN32
char* strndup(const char* str, size_t size);
#endif
#endif

#endif
