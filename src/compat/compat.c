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
#endif

// East Asian width and combining-mark classification for the Windows
// wcwidth()/wcswidth() macros in ncport.h. The tables follow the classic
// Markus Kuhn intervals, which cover the CJK ranges Windows fonts render.
int nc_wcwidth(wchar_t wc){
  const unsigned c = (unsigned)wc;
  if(c == 0){
    return 0;
  }
  if(c < 0x20u || (c >= 0x7fu && c < 0xa0u)){
    return -1;
  }
  if(c < 0x300u){
    return 1;
  }
  // Combining and zero-width format characters.
  if((c >= 0x0300u && c <= 0x036fu) ||
     (c >= 0x0483u && c <= 0x0489u) ||
     (c >= 0x0591u && c <= 0x05bdu) || c == 0x05bfu ||
     (c >= 0x05c1u && c <= 0x05c2u) || (c >= 0x05c4u && c <= 0x05c5u) ||
     c == 0x05c7u ||
     (c >= 0x0610u && c <= 0x061au) ||
     (c >= 0x064bu && c <= 0x065eu) ||
     (c >= 0x0670u && c <= 0x0670u) ||
     (c >= 0x06d6u && c <= 0x06dcu) ||
     (c >= 0x06deu && c <= 0x06e4u) ||
     (c >= 0x06e7u && c <= 0x06e8u) ||
     (c >= 0x06eau && c <= 0x06edu) ||
     c == 0x0711u ||
     (c >= 0x0730u && c <= 0x074au) ||
     (c >= 0x07a6u && c <= 0x07b0u) ||
     (c >= 0x07ebu && c <= 0x07f3u) ||
     (c >= 0x0901u && c <= 0x0902u) || c == 0x093cu ||
     (c >= 0x0941u && c <= 0x0948u) || c == 0x094du ||
     (c >= 0x0951u && c <= 0x0954u) ||
     (c >= 0x0962u && c <= 0x0963u) ||
     (c >= 0x0981u && c <= 0x0981u) || c == 0x09bcu ||
     (c >= 0x09c1u && c <= 0x09c4u) || c == 0x09cdu ||
     (c >= 0x09e2u && c <= 0x09e3u) ||
     (c >= 0x0a01u && c <= 0x0a02u) || c == 0x0a3cu ||
     (c >= 0x0a41u && c <= 0x0a42u) || (c >= 0x0a47u && c <= 0x0a48u) ||
     (c >= 0x0a4bu && c <= 0x0a4du) || c == 0x0a51u ||
     (c >= 0x0a70u && c <= 0x0a71u) || c == 0x0a75u ||
     (c >= 0x0a81u && c <= 0x0a82u) || c == 0x0abcu ||
     (c >= 0x0ac1u && c <= 0x0ac5u) || (c >= 0x0ac7u && c <= 0x0ac8u) ||
     c == 0x0acdu || (c >= 0x0ae2u && c <= 0x0ae3u) ||
     (c >= 0x0b01u && c <= 0x0b01u) || c == 0x0b3cu ||
     (c >= 0x0b3fu && c <= 0x0b3fu) || (c >= 0x0b41u && c <= 0x0b44u) ||
     (c >= 0x0b4du && c <= 0x0b4du) || (c >= 0x0b56u && c <= 0x0b56u) ||
     (c >= 0x0b62u && c <= 0x0b63u) ||
     (c >= 0x0b82u && c <= 0x0b82u) || c == 0x0bc0u ||
     (c >= 0x0bcau && c <= 0x0bccu) || (c >= 0x0c3eu && c <= 0x0c40u) ||
     (c >= 0x0c46u && c <= 0x0c48u) || (c >= 0x0c4au && c <= 0x0c4du) ||
     (c >= 0x0c55u && c <= 0x0c56u) || (c >= 0x0c62u && c <= 0x0c63u) ||
     (c >= 0x0c81u && c <= 0x0c81u) || c == 0x0cbcu ||
     (c >= 0x0cc6u && c <= 0x0cc6u) || (c >= 0x0cccU && c <= 0x0ccdu) ||
     (c >= 0x0ce2u && c <= 0x0ce3u) ||
     (c >= 0x0d41u && c <= 0x0d44u) || c == 0x0d4du ||
     (c >= 0x0d62u && c <= 0x0d63u) ||
     (c >= 0x0d81u && c <= 0x0d81u) || c == 0x0d4du ||
     (c >= 0x0dcau && c <= 0x0dcau) || (c >= 0x0dd2u && c <= 0x0dd4u) ||
     (c >= 0x0dd6u && c <= 0x0dd6u) ||
     (c >= 0x0e31u && c <= 0x0e31u) || (c >= 0x0e34u && c <= 0x0e3au) ||
     (c >= 0x0e47u && c <= 0x0e4eu) || c == 0x0eb1u ||
     (c >= 0x0eb4u && c <= 0x0eb9u) || (c >= 0x0ebbu && c <= 0x0ebcu) ||
     (c >= 0x0ec8u && c <= 0x0ecdu) ||
     (c >= 0x0f18u && c <= 0x0f19u) || c == 0x0f35u || c == 0x0f37u ||
     c == 0x0f39u || (c >= 0x0f71u && c <= 0x0f7eu) ||
     (c >= 0x0f80u && c <= 0x0f84u) || (c >= 0x0f86u && c <= 0x0f87u) ||
     (c >= 0x0f90u && c <= 0x0f97u) || (c >= 0x0f99u && c <= 0x0fbcu) ||
     (c >= 0x0fc6u && c <= 0x0fc6u) ||
     (c >= 0x102du && c <= 0x1030u) || (c >= 0x1032u && c <= 0x1037u) ||
     (c >= 0x1039u && c <= 0x103au) || (c >= 0x1058u && c <= 0x1059u) ||
     (c >= 0x135du && c <= 0x135fu) || (c >= 0x1712u && c <= 0x1714u) ||
     (c >= 0x1732u && c <= 0x1734u) || (c >= 0x1752u && c <= 0x1753u) ||
     (c >= 0x1772u && c <= 0x1773u) || (c >= 0x17b4u && c <= 0x17b5u) ||
     (c >= 0x17b7u && c <= 0x17bdu) || (c >= 0x17c6u && c <= 0x17c6u) ||
     (c >= 0x17c9u && c <= 0x17d3u) || c == 0x17ddu ||
     (c >= 0x180bu && c <= 0x180du) ||
     (c >= 0x18a9u && c <= 0x18a9u) ||
     (c >= 0x1920u && c <= 0x1922u) || (c >= 0x1927u && c <= 0x1928u) ||
     c == 0x1932u || (c >= 0x1939u && c <= 0x193bu) ||
     (c >= 0x1a17u && c <= 0x1a18u) || c == 0x1a56u ||
     (c >= 0x1a58u && c <= 0x1a5eu) || c == 0x1a60u || c == 0x1a62u ||
     (c >= 0x1a65u && c <= 0x1a6cu) || (c >= 0x1a73u && c <= 0x1a7cu) ||
     c == 0x1a7fu || (c >= 0x1a80u && c <= 0x1a89u) ||
     (c >= 0x1a90u && c <= 0x1a99u) || c == 0x1aa7u ||
     (c >= 0x1b00u && c <= 0x1b03u) || c == 0x1b34u ||
     (c >= 0x1b36u && c <= 0x1b3au) || (c >= 0x1b3cu && c <= 0x1b3cu) ||
     c == 0x1b42u || (c >= 0x1b6bu && c <= 0x1b73u) ||
     (c >= 0x1baau && c <= 0x1babu) ||
     (c >= 0x1c2cu && c <= 0x1c33u) || (c >= 0x1c36u && c <= 0x1c37u) ||
     (c >= 0x1cd0u && c <= 0x1cd2u) || (c >= 0x1cd4u && c <= 0x1ce0u) ||
     (c >= 0x1ce2u && c <= 0x1ce8u) || c == 0x1cedu ||
     c == 0x1cf4u || (c >= 0x1dc0u && c <= 0x1dfFu) ||
     (c >= 0x200Bu && c <= 0x200Fu) || (c >= 0x202Au && c <= 0x202Eu) ||
     (c >= 0x2060u && c <= 0x2064u) || (c >= 0x2066u && c <= 0x206Fu) ||
     (c >= 0x20D0u && c <= 0x20F0u) || (c >= 0x2CEFu && c <= 0x2CF1u) ||
     c == 0x2D7Fu || (c >= 0x2DE0u && c <= 0x2DFFu) ||
     (c >= 0x302Au && c <= 0x302Fu) || (c >= 0x3099u && c <= 0x309Au) ||
     (c >= 0xA66Fu && c <= 0xA672u) || c == 0xA67Cu ||
     (c >= 0xA67Eu && c <= 0xA67Fu) || (c >= 0xA6A0u && c <= 0xA6F1u) ||
     (c >= 0xA802u && c <= 0xA802u) || c == 0xA806u || c == 0xA80Bu ||
     (c >= 0xA825u && c <= 0xA826u) || c == 0xA8C4u ||
     (c >= 0xA8E0u && c <= 0xA8F1u) || c == 0xA926u ||
     (c >= 0xA947u && c <= 0xA951u) || (c >= 0xA980u && c <= 0xA982u) ||
     c == 0xA9B3u || (c >= 0xA9B6u && c <= 0xA9B9u) ||
     (c >= 0xA9BCu && c <= 0xA9BCu) || (c >= 0xA9E5u && c <= 0xA9E5u) ||
     (c >= 0xAA29u && c <= 0xAA2Eu) || (c >= 0xAA31u && c <= 0xAA32u) ||
     (c >= 0xAA35u && c <= 0xAA36u) || c == 0xAA43u || c == 0xAA4Cu ||
     (c >= 0xAA7Cu && c <= 0xAA7Cu) || c == 0xAAB0u ||
     (c >= 0xAAB2u && c <= 0xAAB4u) || (c >= 0xAAB7u && c <= 0xAAB8u) ||
     (c >= 0xAABEu && c <= 0xAABFu) || (c >= 0xAAC1u && c <= 0xAAC1u) ||
     (c >= 0xAAECu && c <= 0xAAEDu) || c == 0xAAF6u || c == 0xABE5u ||
     c == 0xABE8u || c == 0xABEDu ||
     c == 0xFB1Eu || (c >= 0xFE00u && c <= 0xFE0Fu) ||
     (c >= 0xFE20u && c <= 0xFE26u) || (c >= 0xFEFFu && c <= 0xFEFFu) ||
     (c >= 0xFFF9u && c <= 0xFFFBu) || (c >= 0x101FDu && c <= 0x101FDu) ||
     (c >= 0x10A01u && c <= 0x10A0Fu) || (c >= 0x11001u && c <= 0x11001u) ||
     (c >= 0x1D167u && c <= 0x1D169u) ||
     (c >= 0x1D173u && c <= 0x1D182u) ||
     (c >= 0x1D185u && c <= 0x1D18Bu) ||
     (c >= 0x1D1AAu && c <= 0x1D1ADu) ||
     (c >= 0xE0100u && c <= 0xE01EFu)){
    return 0;
  }
  // East Asian Wide / Fullwidth.
  if(c >= 0x1100u && (
       c <= 0x115fu || c == 0x2329u || c == 0x232au ||
       (c >= 0x2e80u && c <= 0xa4cfu && c != 0x303fu) ||
       (c >= 0xac00u && c <= 0xd7a3u) ||
       (c >= 0xf900u && c <= 0xfaffu) ||
       (c >= 0xfe10u && c <= 0xfe19u) ||
       (c >= 0xfe30u && c <= 0xfe6fu) ||
       (c >= 0xff00u && c <= 0xff60u) ||
       (c >= 0xffe0u && c <= 0xffe6u))){
    return 2;
  }
  return 1;
}

int nc_wcswidth(const wchar_t* wcs, size_t n){
  int total = 0;
  size_t i;
  for(i = 0 ; i < n && wcs[i] != L'\0' ; ++i){
    const int w = nc_wcwidth(wcs[i]);
    if(w < 0){
      return -1;
    }
    total += w;
  }
  return total;
}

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
