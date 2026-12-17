// notcurses MSVC compatibility layer -- minimal <term.h>.
//
// The Windows ConPTY backend fills its escape table from the static table in
// src/lib/windows.c and never calls setupterm(), so the only runtime pieces
// needed are a variadic tiparm() and harmless no-op capability lookups.
#ifndef NOTCURSES_MSVC_TERM_H
#define NOTCURSES_MSVC_TERM_H

#ifdef __cplusplus
extern "C" {
#endif

typedef struct notcurses_msvc_terminal {
    int unused;
} TERMINAL;

extern TERMINAL* cur_term;

char* tigetstr(const char* capname);
int tigetnum(const char* capname);
int tigetflag(const char* capname);
int setupterm(const char* term, int fildes, int* errret);
int del_curterm(TERMINAL* termp);
char* termname(void);
const char* curses_version(void);

/* ncurses attribute bits referenced by termdesc.c's ncv mask logic. */
#ifndef A_UNDERLINE
#define A_UNDERLINE 0x00020000
#endif
#ifndef A_BOLD
#define A_BOLD      0x00200000
#endif
#ifndef A_ITALIC
#define A_ITALIC    0x04000000
#endif

/* ncurses alias for tparm; expands a terminfo parameterized string. */
char* tiparm(const char* fmt, ...);

#ifdef __cplusplus
}
#endif

#endif /* NOTCURSES_MSVC_TERM_H */
