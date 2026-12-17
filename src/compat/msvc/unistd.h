// notcurses MSVC compatibility layer -- <unistd.h> subset.
#ifndef NOTCURSES_MSVC_UNISTD_H
#define NOTCURSES_MSVC_UNISTD_H

#include <io.h>
#include <stdio.h>
#include <fcntl.h>
#include <process.h>
#include <direct.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <errno.h>

#ifndef NOTCURSES_PID_T_DEFINED
#define NOTCURSES_PID_T_DEFINED
typedef int pid_t;
#endif

#ifndef NOTCURSES_SSIZE_T_DEFINED
#define NOTCURSES_SSIZE_T_DEFINED
typedef intptr_t ssize_t;
#endif

#ifndef STDIN_FILENO
#define STDIN_FILENO  0
#define STDOUT_FILENO 1
#define STDERR_FILENO 2
#endif

/* POSIX names map onto the UCRT underscore entry points. The headers that
   declare those entry points (and the deprecated POSIX aliases they would
   otherwise turn into declarations of the underscore names) are included
   above, before the aliases are defined. */
#ifndef read
#define read     _read
#define write    _write
#define close    _close
#define open     _open
#define dup      _dup
#define dup2     _dup2
#define lseek    _lseek
#define unlink   _unlink
#define access   _access
#define isatty   _isatty
#define getpid   _getpid
#define fileno   _fileno
#endif

#ifndef _O_NOINHERIT
#define _O_NOINHERIT 0x0080
#endif
#ifndef O_RDONLY
#define O_RDONLY _O_RDONLY
#define O_WRONLY _O_WRONLY
#define O_RDWR   _O_RDWR
#endif
#ifndef O_CREAT
#define O_CREAT  _O_CREAT
#define O_TRUNC  _O_TRUNC
#define O_APPEND _O_APPEND
#endif
#ifndef O_BINARY
#define O_BINARY _O_BINARY
#endif

/* Directory and process helpers occasionally used by TUI diagnostics. */
#ifndef R_OK
#define F_OK 0
#define X_OK 1
#define W_OK 2
#define R_OK 4
#endif

#endif /* NOTCURSES_MSVC_UNISTD_H */
