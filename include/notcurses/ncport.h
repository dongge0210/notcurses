#ifndef NOTCURSES_NCPORT
#define NOTCURSES_NCPORT

#ifdef __cplusplus
extern "C" {
#endif

// Platform-dependent preprocessor material (includes and definitions) needed
// to compile against Notcurses. A critical definition is htole(), which forces
// 32-bit values to little-endian (as used in the nccell gcluster field). This
// ought be defined so that it's a a no-op on little-endian builds.

#ifndef _WIN32                                   // All but Windows
#include <netinet/in.h>
#endif

#if defined(__linux__)                            // Linux
#include <byteswap.h>
#define htole(x) (__bswap_32(htonl(x)))
#elif defined(__APPLE__)                          // macOS
#include <libkern/OSByteOrder.h>
#define htole(x) (OSSwapInt32(htonl(x)))
#elif defined(__gnu_hurd__)                       // Hurd
#include <string.h>
#include <byteswap.h>
#define htole(x) (__bswap_32(htonl(x)))
#define wcwidth(w) 1 // FIXME lol, no
#define wcswidth(w, s) (int)(wcslen(w)) // FIXME lol, no
#elif defined(_WIN32)                              // Windows (MSVC / MinGW)
#include <stddef.h>
#include <string.h>
#include <wchar.h>
// Windows has no wcwidth(); a constant 1 makes East Asian wide characters
// (CJK) advance one cell while the terminal draws them two cells wide, which
// shifts everything after them and leaves stale glyphs on screen.
int nc_wcwidth(wchar_t wc);
int nc_wcswidth(const wchar_t* wcs, size_t n);
#define wcwidth(w) nc_wcwidth(w)
#define wcswidth(w, s) nc_wcswidth((w), (s))
#define htole(x) (x) // FIXME are all windows installs LE? ugh
#elif defined(__OpenBSD__)
#include <endian.h>
#define htole(x) (swap32(htonl(x)))
#else                                             // BSDs
#include <sys/endian.h>
#define htole(x) (bswap32(htonl(x)))
#endif

#ifdef __cplusplus
} // extern "C"
#endif

#endif
