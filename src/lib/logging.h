#ifndef NOTCURSES_LOGGING
#define NOTCURSES_LOGGING

#if defined(_MSC_VER) && !defined(__clang__)
#ifndef __attribute__
#define __attribute__(x)
#endif
#endif

#ifdef __cplusplus
extern "C" {
#endif

// logging
extern ncloglevel_e loglevel;

static inline void nclog(const char* fmt, ...)
__attribute__ ((format (printf, 1, 2)));

static inline void
nclog(const char* fmt, ...){
  va_list va;
  va_start(va, fmt);
  vfprintf(stderr, fmt, va);
  va_end(va);
}

// MSVC's conformant preprocessor (/Zc:preprocessor, implied by /std:c17)
// has no GNU ", ##__VA_ARGS__" comma elision. Pass the whole pack through as
// __VA_ARGS__ instead, so a call with no extra arguments is just as valid.
static inline void nclog_at(const char* func, int line, const char* fmt, ...)
__attribute__ ((format (printf, 3, 4)));

static inline void
nclog_at(const char* func, int line, const char* fmt, ...){
  va_list va;
  fprintf(stderr, "%s:%d:", func, line);
  va_start(va, fmt);
  vfprintf(stderr, fmt, va);
  va_end(va);
  fputs(NL, stderr);
}

#define logpanic(...) do{ \
  if(loglevel >= NCLOGLEVEL_PANIC){ \
    nclog_at(__func__, __LINE__, __VA_ARGS__); } \
  } while(0);

#define logfatal(...) do{ \
  if(loglevel >= NCLOGLEVEL_FATAL){ \
    nclog_at(__func__, __LINE__, __VA_ARGS__); } \
  } while(0);

#define logerror(...) do{ \
  if(loglevel >= NCLOGLEVEL_ERROR){ \
    nclog_at(__func__, __LINE__, __VA_ARGS__); } \
  } while(0);

#define logwarn(...) do{ \
  if(loglevel >= NCLOGLEVEL_WARNING){ \
    nclog_at(__func__, __LINE__, __VA_ARGS__); } \
  } while(0);

#define loginfo(...) do{ \
  if(loglevel >= NCLOGLEVEL_INFO){ \
    nclog_at(__func__, __LINE__, __VA_ARGS__); } \
  } while(0);

#define logverbose(...) do{ \
  if(loglevel >= NCLOGLEVEL_VERBOSE){ \
    nclog_at(__func__, __LINE__, __VA_ARGS__); } \
  } while(0);

#define logdebug(...) do{ \
  if(loglevel >= NCLOGLEVEL_DEBUG){ \
    nclog_at(__func__, __LINE__, __VA_ARGS__); } \
  } while(0);

#define logtrace(...) do{ \
  if(loglevel >= NCLOGLEVEL_TRACE){ \
    nclog_at(__func__, __LINE__, __VA_ARGS__); } \
  } while(0);

#ifdef __cplusplus
}
#endif

#endif
