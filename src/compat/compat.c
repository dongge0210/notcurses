#include "compat/compat.h"
#include <builddef.h>
#include <pthread.h>
#ifdef  _WIN32
#include <string.h>
#include <stdlib.h>
#include <synchapi.h>
#include <handleapi.h>
#include <processthreadsapi.h>
#include <stdio.h>
#ifdef _MSC_VER
#include <errno.h>
#include <stdarg.h>
#include <winreg.h>
#include <term.h>
#include <unictype.h>
#include <unigbrk.h>
#include <unistr.h>
#pragma comment(lib, "advapi32.lib")
#pragma comment(lib, "ws2_32.lib")
#pragma comment(lib, "secur32.lib")
#endif

char* notcurses_data_dir(void){
  const char key[] = "Software\\Notcurses\\DataDir";
  DWORD plen = 0;
  LSTATUS r = RegGetValueA(HKEY_CURRENT_USER, key,
			   NULL, RRF_RT_REG_SZ, NULL,
                           NULL, &plen);
  if(r){
    goto err;
  }
  char* val = malloc(plen + 1);
  if(val == NULL){
    goto err;
  }
  r = RegGetValueA(HKEY_CURRENT_USER, key, NULL, RRF_RT_REG_SZ, NULL, val, &plen);
  if(r){
    free(val);
    goto err;
  }
  return val;

err:
  return strdup(NOTCURSES_SHARE); // fall back to build path
}

char* strndup(const char* str, size_t size){
  if(str == NULL){
    return NULL;
  }
  if(size == 0){
    char* empty = malloc(1);
    if(empty){
      empty[0] = '\0';
    }
    return empty;
  }
  // t is how many bytes we're copying from the old string (not including
  // any NUL terminator). it cannot be larger than strlen(str), nor can it
  // be larger than size.
  size_t t = strlen(str);
  if(t > size){
    t = size;
  }
  char* r = malloc(t + 1);
  if(r){
    if(t){
      memcpy(r, str, t);
    }
    r[t] = '\0';
  }
  return r;
}

int set_fd_nonblocking(int fd, unsigned state, unsigned* oldstate){ // FIXME
  (void)fd;
  (void)state;
  (void)oldstate;
  return 0;
}

int set_fd_cloexec(int fd, unsigned state, unsigned* oldstate){ // FIXME
  (void)fd;
  (void)state;
  (void)oldstate;
  return 0;
}

pid_t waitpid(pid_t pid, int* state, int options){ // FIXME
  (void)options;
  (void)pid;
  (void)state;
  /*
  WaitForSingleObject(pid, INFINITE);
  long unsigned pstate;
  GetExitCodeProcess(pid, &pstate);
  *state = pstate;
  CloseHandle(pid);
  return pid;
  */
  return 0;
}

#ifdef _MSC_VER
// UCRT lacks the POSIX clock family; back it with Win32 timers.
int clock_gettime(clockid_t clockid, struct timespec* ts){
  if(ts == NULL){
    return -1;
  }
  if(clockid == CLOCK_MONOTONIC){
    LARGE_INTEGER freq, ctr;
    if(!QueryPerformanceFrequency(&freq) || !QueryPerformanceCounter(&ctr)){
      return -1;
    }
    uint64_t f = (uint64_t)freq.QuadPart;
    uint64_t q = (uint64_t)ctr.QuadPart;
    ts->tv_sec = (time_t)(q / f);
    ts->tv_nsec = (long)(((q % f) * 1000000000ULL) / f);
    return 0;
  }
  if(clockid == CLOCK_REALTIME){
    FILETIME ft;
    GetSystemTimeAsFileTime(&ft);
    ULARGE_INTEGER ui;
    ui.LowPart = ft.dwLowDateTime;
    ui.HighPart = ft.dwHighDateTime;
    uint64_t t = ui.QuadPart - 116444736000000000ULL; // 1601 -> 1970
    ts->tv_sec = (time_t)(t / 10000000ULL);
    ts->tv_nsec = (long)((t % 10000000ULL) * 100ULL);
    return 0;
  }
  errno = EINVAL;
  return -1;
}

int nanosleep(const struct timespec* req, struct timespec* rem){
  if(req == NULL || req->tv_sec < 0 || req->tv_nsec < 0 || req->tv_nsec >= 1000000000L){
    return -1;
  }
  uint64_t sec = (uint64_t)req->tv_sec;
  uint64_t ms = sec * 1000ULL + ((uint64_t)req->tv_nsec + 999999ULL) / 1000000ULL;
  while(ms > 0){
    DWORD waitms = ms > 0x7FFFFFFFULL ? 0x7FFFFFFF : (DWORD)ms;
    Sleep(waitms);
    ms -= waitms;
  }
  if(rem){
    rem->tv_sec = 0;
    rem->tv_nsec = 0;
  }
  return 0;
}

int clock_nanosleep(clockid_t clockid, int flags,
                    const struct timespec* request,
                    struct timespec* remain){
  if(request == NULL || request->tv_nsec < 0 || request->tv_nsec >= 1000000000L){
    return EINVAL;
  }
  if(flags & TIMER_ABSTIME){
    struct timespec now;
    if(clock_gettime(clockid, &now) != 0){
      return EINVAL;
    }
    int64_t sec = (int64_t)request->tv_sec - (int64_t)now.tv_sec;
    int64_t nsec = (int64_t)request->tv_nsec - (int64_t)now.tv_nsec;
    if(sec < 0 || (sec == 0 && nsec <= 0)){
      return 0;
    }
    struct timespec rel;
    if(sec > 100000000LL){
      rel.tv_sec = 100000000;
      rel.tv_nsec = 0;
    }else{
      int64_t total = sec * 1000000000LL + nsec;
      if(total <= 0) return 0;
      rel.tv_sec = (time_t)(total / 1000000000LL);
      rel.tv_nsec = (long)(total % 1000000000LL);
    }
    return nanosleep(&rel, remain) == 0 ? 0 : EINVAL;
  }
  return nanosleep(request, remain) == 0 ? 0 : EINVAL;
}

int gettimeofday(struct timeval* tv, void* tz){
  (void)tz;
  if(tv == NULL){
    return -1;
  }
  FILETIME ft;
  GetSystemTimeAsFileTime(&ft);
  ULARGE_INTEGER ui;
  ui.LowPart = ft.dwLowDateTime;
  ui.HighPart = ft.dwHighDateTime;
  uint64_t t = ui.QuadPart - 116444736000000000ULL; // 1601 -> 1970
  tv->tv_sec = (long)(t / 10000000ULL);
  tv->tv_usec = (long)((t % 10000000ULL) / 10ULL);
  return 0;
}

// Minimal libunistring subset used by notcurses-core (categories/grapheme
// break/UTF-32 to UTF-8). On Windows the wide-character helpers already
// degrade through the ncport.h wcwidth() macro, so a compact implementation is
// enough to compile and link without an MSVC-built libunistring.
int uc_is_property_variation_selector(uint32_t uc){
  if((uc >= 0x180Bu && uc <= 0x180Du) ||
     (uc >= 0xFE00u && uc <= 0xFE0Fu) ||
     (uc >= 0xE0100u && uc <= 0xE01EFu)){
    return 1;
  }
  return 0;
}

int uc_is_general_category_withtable(uint32_t uc, uint32_t bitmask){
  if((bitmask & UC_CATEGORY_MASK_Zl) && uc == 0x2028u) return 1;
  if((bitmask & UC_CATEGORY_MASK_Zp) && uc == 0x2029u) return 1;
  if(bitmask & (UC_CATEGORY_MASK_Z | UC_CATEGORY_MASK_Zs)){
    if(uc == 0x0020u || uc == 0x00A0u || uc == 0x1680u ||
       (uc >= 0x2000u && uc <= 0x200Au) || uc == 0x202Fu || uc == 0x205Fu ||
       uc == 0x3000u){
      return 1;
    }
  }
  return 0;
}

int uc_is_grapheme_break(uint32_t a, uint32_t b){
  if(a == 0x000Du && b == 0x000Au) return 0; // CR LF
  if(a == 0x000Du || a == 0x000Au || a == 0x0085u) return 1;
  if(b == 0x000Du || b == 0x000Au || b == 0x0085u) return 1;
  if(a == 0x200Du) return 0; // ZWJ joins
  if(uc_is_property_variation_selector(b)) return 0;
  if((b >= 0x0300u && b <= 0x036Fu) || (b >= 0x1AB0u && b <= 0x1AFFu) ||
     (b >= 0x1DC0u && b <= 0x1DFFu) || (b >= 0x20D0u && b <= 0x20FFu) ||
     (b >= 0xFE20u && b <= 0xFE2Fu)){
    return 0; // combining marks
  }
  if(b == 0x200Cu || b == 0x200Du || (b >= 0xFE00u && b <= 0xFE0Fu)) return 0;
  // Hangul jamo and conjoining suffixes (approximate)
  if(a >= 0x1100u && a <= 0x115Fu){
    if(b >= 0x1100u && b <= 0x11FFu) return 0;
  }
  if(a >= 0xAC00u && a <= 0xD7A3u){
    if((b >= 0x1160u && b <= 0x11FFu) || (b >= 0x11A8u && b <= 0x11FFu)) return 0;
  }
  if(a >= 0x1160u && a <= 0x11FFu && b >= 0x1160u && b <= 0x11FFu) return 0;
  return 1;
}

uint8_t* u32_to_u8(const uint32_t* s, size_t n, uint8_t* resultbuf, size_t* lengthp){
  size_t need = 0;
  for(size_t i = 0 ; i < n ; ++i){
    uint32_t c = s[i];
    if(c < 0x80u) need += 1;
    else if(c < 0x800u) need += 2;
    else if(c < 0x10000u) need += 3;
    else need += 4;
  }
  if(lengthp == NULL || resultbuf == NULL || *lengthp < need){
    if(lengthp) *lengthp = need;
    return NULL;
  }
  uint8_t* p = resultbuf;
  for(size_t i = 0 ; i < n ; ++i){
    uint32_t c = s[i];
    if(c < 0x80u){
      *p++ = (uint8_t)c;
    }else if(c < 0x800u){
      *p++ = (uint8_t)(0xC0u | (c >> 6));
      *p++ = (uint8_t)(0x80u | (c & 0x3Fu));
    }else if(c < 0x10000u){
      *p++ = (uint8_t)(0xE0u | (c >> 12));
      *p++ = (uint8_t)(0x80u | ((c >> 6) & 0x3Fu));
      *p++ = (uint8_t)(0x80u | (c & 0x3Fu));
    }else{
      *p++ = (uint8_t)(0xF0u | (c >> 18));
      *p++ = (uint8_t)(0x80u | ((c >> 12) & 0x3Fu));
      *p++ = (uint8_t)(0x80u | ((c >> 6) & 0x3Fu));
      *p++ = (uint8_t)(0x80u | (c & 0x3Fu));
    }
  }
  *lengthp = need;
  return resultbuf;
}

// Minimal terminfo runtime: the Windows ConPTY backend fills its escape table
// from the static table in windows.c and never calls setupterm(), so the
// capability lookups just report "absent" and tiparm() expands the parameter
// sequences (%pN, %i, %{n}, arithmetic and printf conversions) stored there.
TERMINAL* cur_term = NULL;

char* tigetstr(const char* capname){
  (void)capname;
  return NULL;
}

int tigetnum(const char* capname){
  (void)capname;
  return -1;
}

int tigetflag(const char* capname){
  (void)capname;
  return -1;
}

int setupterm(const char* term, int fildes, int* errret){
  (void)term;
  (void)fildes;
  if(errret){
    *errret = -1;
  }
  return -1;
}

int del_curterm(TERMINAL* termp){
  (void)termp;
  return 0;
}

char* termname(void){
  return (char*)"windows";
}

const char* curses_version(void){
  return "notcurses";
}

char* tiparm(const char* fmt, ...){
  enum { NC_TIPARM_STACK = 32, NC_TIPARM_BUF = 1024 };
  static __declspec(thread) char out[NC_TIPARM_BUF];
  long args[9] = {0};
  int nargs = 0;
  const char* scan;
  if(fmt == NULL){
    out[0] = '\0';
    return out;
  }
  for(scan = fmt; *scan; ++scan){
    if(*scan == '%' && scan[1] == 'p' && scan[2] >= '1' && scan[2] <= '9'){
      int idx = scan[2] - '0';
      if(idx > nargs) nargs = idx;
    }
  }
  if(nargs > 9) nargs = 9;
  if(nargs > 0){
    va_list ap;
    va_start(ap, fmt);
    for(int i = 0 ; i < nargs ; ++i){
      args[i] = va_arg(ap, int);
    }
    va_end(ap);
  }
  long stack[NC_TIPARM_STACK];
  int sp = 0;
  size_t w = 0;
  const char* p = fmt;
  while(*p && w + 1 < sizeof(out)){
    if(*p != '%'){
      out[w++] = *p++;
      continue;
    }
    ++p;
    if(*p == '\0'){
      break;
    }
    if(*p == '%'){
      out[w++] = '%';
      ++p;
      continue;
    }
    if(*p == 'i'){
      args[0]++;
      args[1]++;
      ++p;
      continue;
    }
    if(*p == 'p'){
      ++p;
      int idx = 0;
      while(*p >= '0' && *p <= '9'){
        idx = idx * 10 + (*p - '0');
        ++p;
      }
      if(idx >= 1 && idx <= 9 && sp < NC_TIPARM_STACK){
        stack[sp++] = args[idx - 1];
      }
      continue;
    }
    if(*p == '{'){
      ++p;
      char* endp;
      long v = strtol(p, &endp, 10);
      p = endp;
      if(*p == '}'){
        ++p;
      }
      if(sp < NC_TIPARM_STACK){
        stack[sp++] = v;
      }
      continue;
    }
    if(*p == '\''){
      ++p;
      long v = 0;
      if(*p){
        v = (unsigned char)*p++;
        if(*p == '\''){
          ++p;
        }
      }
      if(sp < NC_TIPARM_STACK){
        stack[sp++] = v;
      }
      continue;
    }
    if((*p == '-' || *p == '+' || *p == '#' || *p == ' ' || *p == '0' ||
        *p == '.' || (*p >= '1' && *p <= '9'))){
      char spec[32];
      size_t slen = 0;
      spec[slen++] = '%';
      while(*p && slen + 2 < sizeof(spec) &&
            (*p == '-' || *p == '+' || *p == '#' || *p == ' ' || *p == '0' ||
             *p == '.' || (*p >= '0' && *p <= '9'))){
        spec[slen++] = *p++;
      }
      if(*p == 'l'){
        ++p;
      }
      if(*p == '\0'){
        break;
      }
      char conv = *p++;
      spec[slen++] = conv;
      spec[slen] = '\0';
      long v = sp > 0 ? stack[--sp] : 0;
      if(conv == 's'){
        snprintf(out + w, sizeof(out) - w, spec, (char*)(intptr_t)v);
      }else if(conv == 'c'){
        snprintf(out + w, sizeof(out) - w, spec, (int)v);
      }else{
        snprintf(out + w, sizeof(out) - w, spec, (unsigned int)v);
      }
      w = strlen(out);
      continue;
    }
    switch(*p){
      case 'd': case 'o': case 'x': case 'X': case 's': case 'u': case 'c': {
        char conv = *p++;
        long v = sp > 0 ? stack[--sp] : 0;
        if(conv == 's'){
          snprintf(out + w, sizeof(out) - w, "%s", (char*)(intptr_t)v);
        }else if(conv == 'c'){
          snprintf(out + w, sizeof(out) - w, "%c", (int)v);
        }else{
          char spec[4] = {'%', 'l', conv, '\0'};
          if(conv == 'u'){
            snprintf(out + w, sizeof(out) - w, "%lu", (unsigned long)v);
          }else{
            snprintf(out + w, sizeof(out) - w, spec, v);
          }
        }
        w = strlen(out);
        break;
      }
      case '+': case '-': case '*': case '/': case 'm': case '&': case '|': case '^':
      case '=': case '>': case '<': case 'A': case 'O': {
        char op = *p++;
        long b = sp > 0 ? stack[--sp] : 0;
        long a = sp > 0 ? stack[--sp] : 0;
        long r = 0;
        switch(op){
          case '+': r = a + b; break;
          case '-': r = a - b; break;
          case '*': r = a * b; break;
          case '/': r = b ? a / b : 0; break;
          case 'm': r = b ? a % b : 0; break;
          case '&': r = a & b; break;
          case '|': r = a | b; break;
          case '^': r = a ^ b; break;
          case '=': r = (a == b); break;
          case '>': r = (a > b); break;
          case '<': r = (a < b); break;
          case 'A': r = (a && b); break;
          case 'O': r = (a || b); break;
        }
        if(sp < NC_TIPARM_STACK){
          stack[sp++] = r;
        }
        break;
      }
      case '!': {
        ++p;
        long v = sp > 0 ? stack[--sp] : 0;
        if(sp < NC_TIPARM_STACK){
          stack[sp++] = !v;
        }
        break;
      }
      case '~': {
        ++p;
        long v = sp > 0 ? stack[--sp] : 0;
        if(sp < NC_TIPARM_STACK){
          stack[sp++] = ~v;
        }
        break;
      }
      default:
        ++p;
        break;
    }
  }
  if(w >= sizeof(out)){
    w = sizeof(out) - 1;
  }
  out[w] = '\0';
  return out;
}
#endif

#else // not windows
#include <time.h>
#include <stdint.h>
#include <unistd.h>
#include <string.h>
#include <fcntl.h>
char* notcurses_data_dir(void){
  return strdup(NOTCURSES_SHARE);
}

int set_fd_nonblocking(int fd, unsigned state, unsigned* oldstate){
  int flags = fcntl(fd, F_GETFL);
  if(flags < 0){
    return -1;
  }
  if(oldstate){
    *oldstate = flags & O_NONBLOCK;
  }
  if(state){
    if(flags & O_NONBLOCK){
      return 0;
    }
    flags |= O_NONBLOCK;
  }else{
    if(!(flags & O_NONBLOCK)){
      return 0;
    }
    flags &= ~O_NONBLOCK;
  }
  if(fcntl(fd, F_SETFL, flags)){
    return -1;
  }
  return 0;
}

int set_fd_cloexec(int fd, unsigned state, unsigned* oldstate){
  int flags = fcntl(fd, F_GETFD);
  if(flags < 0){
    return -1;
  }
  if(oldstate){
    *oldstate = flags & FD_CLOEXEC;
  }
  if(state){
    if(flags & FD_CLOEXEC){
      return 0;
    }
    flags |= FD_CLOEXEC;
  }else{
    if(!(flags & FD_CLOEXEC)){
      return 0;
    }
    flags &= ~FD_CLOEXEC;
  }
  if(fcntl(fd, F_SETFD, flags)){
    return -1;
  }
  return 0;
}
#if !defined(__DragonFly_version) || __DragonFly_version < 500907
// clock_nanosleep is unavailable on DragonFly BSD and Mac OS X
int clock_nanosleep(clockid_t clockid, int flags, const struct timespec *request,
                    struct timespec *remain){
  struct timespec now;
  if(clock_gettime(clockid, &now)){
    return -1;
  }
  uint64_t nowns = timespec_to_ns(&now);
  uint64_t targns = timespec_to_ns(request);
  if(flags != TIMER_ABSTIME){
    targns += nowns;
  }
  if(nowns < targns){
    uint64_t waitns = targns - nowns;
    struct timespec waitts = {
      .tv_sec = waitns / 1000000000,
      .tv_nsec = waitns % 1000000000,
    };
    return nanosleep(&waitts, remain);
  }
  return 0;

}
#endif
#endif

// initializes a pthread_cond_t to use CLOCK_MONOTONIC (as opposed to the
// default CLOCK_REALTIME) if possible. if not possible, initializes a
// regular ol' CLOCK_REALTIME condvar.
int pthread_condmonotonic_init(pthread_cond_t* cond){
  pthread_condattr_t cat;
  if(pthread_condattr_init(&cat)){
    return -1;
  }
  // FIXME we need a solution for this on macos/windows
#if !defined(__APPLE__) && (!defined(_WIN32) || defined(_MSC_VER))
  if(pthread_condattr_setclock(&cat, CLOCK_MONOTONIC)){
    pthread_condattr_destroy(&cat);
    return -1;
  }
#endif
  if(pthread_cond_init(cond, &cat)){
    pthread_condattr_destroy(&cat);
    return -1;
  }
  pthread_condattr_destroy(&cat);
  return 0;
}
