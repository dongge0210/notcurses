// notcurses MSVC compatibility layer -- minimal pthread subset on Win32.
//
// Only for cl.exe (_MSC_VER). MinGW and POSIX keep using their own pthread.
// Covers the API surface used by notcurses-core. Header-only so the future
// MSVC project only needs this include directory before the system headers.
#ifndef NOTCURSES_MSVC_PTHREAD_H
#define NOTCURSES_MSVC_PTHREAD_H

#ifndef _MSC_VER
#error "this header is the MSVC compatibility shim"
#endif

#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0A00
#endif
#ifndef WINVER
#define WINVER 0x0A00
#endif
#ifndef _WINSOCK2API_
#include <winsock2.h>
#endif
#include <windows.h>
#include <process.h>
#include <time.h>
#include <errno.h>
#include <stdint.h>
#include <stddef.h>
#include <stdlib.h>

#include "msvc_time.h"

#ifndef ETIMEDOUT
#define ETIMEDOUT 138
#endif
#ifndef EINVAL
#define EINVAL 22
#endif
#ifndef EAGAIN
#define EAGAIN 11
#endif
#ifndef EBUSY
#define EBUSY 16
#endif
#ifndef ENOMEM
#define ENOMEM 12
#endif

/* ------------------------------------------------------------------ */
/* mutex: CRITICAL_SECTION is recursive, matching pthread recursive.  */
/* ------------------------------------------------------------------ */
typedef struct {
    CRITICAL_SECTION cs;
    volatile LONG state; /* 0 uninit, 1 initializing, 2 ready */
} pthread_mutex_t;

#define PTHREAD_MUTEX_INITIALIZER {0}

typedef struct {
    int type;
} pthread_mutexattr_t;

#ifndef PTHREAD_MUTEX_DEFAULT
#define PTHREAD_MUTEX_DEFAULT 0
#endif
#ifndef PTHREAD_MUTEX_RECURSIVE
#define PTHREAD_MUTEX_RECURSIVE 1
#endif

static inline void nc_msvc_mutex_ensure(pthread_mutex_t* m) {
    if (m->state != 2) {
        if (InterlockedCompareExchange(&m->state, 1, 0) == 0) {
            InitializeCriticalSection(&m->cs);
            InterlockedExchange(&m->state, 2);
        } else {
            while (InterlockedCompareExchange(&m->state, 2, 2) != 2) {
                Sleep(0);
            }
        }
    }
}

static inline int pthread_mutex_init(pthread_mutex_t* m, const pthread_mutexattr_t* attr) {
    (void)attr;
    InitializeCriticalSection(&m->cs);
    InterlockedExchange(&m->state, 2);
    return 0;
}

static inline int pthread_mutex_destroy(pthread_mutex_t* m) {
    if (m && InterlockedExchange(&m->state, 0) == 2) {
        DeleteCriticalSection(&m->cs);
    }
    return 0;
}

static inline int pthread_mutex_lock(pthread_mutex_t* m) {
    nc_msvc_mutex_ensure(m);
    EnterCriticalSection(&m->cs);
    return 0;
}

static inline int pthread_mutex_trylock(pthread_mutex_t* m) {
    nc_msvc_mutex_ensure(m);
    return TryEnterCriticalSection(&m->cs) ? 0 : EBUSY;
}

static inline int pthread_mutex_unlock(pthread_mutex_t* m) {
    LeaveCriticalSection(&m->cs);
    return 0;
}

static inline int pthread_mutexattr_init(pthread_mutexattr_t* a) {
    if (a) a->type = PTHREAD_MUTEX_DEFAULT;
    return 0;
}

static inline int pthread_mutexattr_destroy(pthread_mutexattr_t* a) {
    (void)a;
    return 0;
}

static inline int pthread_mutexattr_settype(pthread_mutexattr_t* a, int type) {
    if (a) a->type = type;
    return 0;
}

/* ------------------------------------------------------------------ */
/* condition variables                                                */
/* ------------------------------------------------------------------ */
typedef struct {
    CONDITION_VARIABLE cv;
    clockid_t clock_id;
    volatile LONG state;
} pthread_cond_t;

#define PTHREAD_COND_INITIALIZER {0}

typedef struct {
    clockid_t clock_id;
} pthread_condattr_t;

struct nc_pthread {
    HANDLE handle;
    DWORD id;
    void* (*fn)(void*);
    void* arg;
    void* result;
    volatile LONG canceled;
    volatile LONG state; /* 0 running, 1 done, 2 detached */
    pthread_cond_t* volatile waiting; /* cond we are blocked on, if any */
};

typedef struct nc_pthread* pthread_t;
typedef void* pthread_attr_t;

#define PTHREAD_CANCELED ((void*)(intptr_t)-1)

/* ------------------------------------------------------------------ */
/* thread-local cancellation bookkeeping                              */
/* ------------------------------------------------------------------ */
struct nc_pthread;

#define NC_MSVC_CLEANUP_MAX 16
struct nc_msvc_cleanup {
    void (*fn)(void*);
    void* arg;
};

/* file scope: MSVC only guarantees __declspec(thread) for objects with static
   storage duration at file scope. */
static __declspec(thread) struct nc_pthread* nc_msvc_current_thread;
static __declspec(thread) struct nc_msvc_cleanup nc_msvc_cleanups[NC_MSVC_CLEANUP_MAX];
static __declspec(thread) int nc_msvc_cleanup_top;

static inline void nc_msvc_cleanup_push(void (*fn)(void*), void* arg) {
    if (nc_msvc_cleanup_top < NC_MSVC_CLEANUP_MAX) {
        nc_msvc_cleanups[nc_msvc_cleanup_top].fn = fn;
        nc_msvc_cleanups[nc_msvc_cleanup_top].arg = arg;
        ++nc_msvc_cleanup_top;
    }
}

static inline void nc_msvc_cleanup_pop(void) {
    if (nc_msvc_cleanup_top > 0) --nc_msvc_cleanup_top;
}

static inline void nc_msvc_cleanup_pop_exec(void) {
    if (nc_msvc_cleanup_top > 0) {
        --nc_msvc_cleanup_top;
        nc_msvc_cleanups[nc_msvc_cleanup_top].fn(nc_msvc_cleanups[nc_msvc_cleanup_top].arg);
    }
}

/* runs every pending handler, innermost first, as a cancelled thread unwinds */
static void nc_msvc_cleanup_run_all(void) {
    while (nc_msvc_cleanup_top > 0) {
        --nc_msvc_cleanup_top;
        nc_msvc_cleanups[nc_msvc_cleanup_top].fn(nc_msvc_cleanups[nc_msvc_cleanup_top].arg);
    }
}

/* exits the calling thread after cancellation, releasing its bookkeeping */
static void nc_msvc_exit_canceled(struct nc_pthread* self) {
    self->result = PTHREAD_CANCELED;
    if (InterlockedCompareExchange(&self->state, 1, 0) == 2) {
        CloseHandle(self->handle);
        free(self);
    }
    ExitThread(0);
}

static inline void nc_msvc_cond_ensure(pthread_cond_t* c) {
    if (c->state != 2) {
        if (InterlockedCompareExchange(&c->state, 1, 0) == 0) {
            InitializeConditionVariable(&c->cv);
            InterlockedExchange(&c->state, 2);
        } else {
            while (InterlockedCompareExchange(&c->state, 2, 2) != 2) {
                Sleep(0);
            }
        }
    }
}

static inline int pthread_condattr_init(pthread_condattr_t* a) {
    if (a) a->clock_id = CLOCK_REALTIME;
    return 0;
}

static inline int pthread_condattr_destroy(pthread_condattr_t* a) {
    (void)a;
    return 0;
}

static inline int pthread_condattr_setclock(pthread_condattr_t* a, clockid_t clock_id) {
    if (!a) return EINVAL;
    if (clock_id != CLOCK_REALTIME && clock_id != CLOCK_MONOTONIC) return EINVAL;
    a->clock_id = clock_id;
    return 0;
}

static inline int pthread_cond_init(pthread_cond_t* c, const pthread_condattr_t* a) {
    InitializeConditionVariable(&c->cv);
    c->clock_id = a ? a->clock_id : CLOCK_REALTIME;
    InterlockedExchange(&c->state, 2);
    return 0;
}

static inline int pthread_cond_destroy(pthread_cond_t* c) {
    if (c) InterlockedExchange(&c->state, 0);
    return 0;
}

static inline int pthread_cond_signal(pthread_cond_t* c) {
    nc_msvc_cond_ensure(c);
    WakeConditionVariable(&c->cv);
    return 0;
}

static inline int pthread_cond_broadcast(pthread_cond_t* c) {
    nc_msvc_cond_ensure(c);
    WakeAllConditionVariable(&c->cv);
    return 0;
}

static inline int pthread_cond_wait(pthread_cond_t* c, pthread_mutex_t* m) {
    nc_msvc_cond_ensure(c);
    nc_msvc_mutex_ensure(m);
    struct nc_pthread* self = nc_msvc_current_thread;
    if (self) self->waiting = c;
    BOOL ok = SleepConditionVariableCS(&c->cv, &m->cs, INFINITE);
    if (self) self->waiting = NULL;
    if (!ok) {
        return GetLastError() == ERROR_TIMEOUT ? ETIMEDOUT : EINVAL;
    }
    if (self && InterlockedCompareExchange(&self->canceled, 1, 1) == 1) {
        nc_msvc_cleanup_run_all();
        nc_msvc_exit_canceled(self);
    }
    return 0;
}

static inline int nc_msvc_cond_timedwait_clock(pthread_cond_t* c, pthread_mutex_t* m,
                                               clockid_t clock_id, const struct timespec* ts) {
    nc_msvc_cond_ensure(c);
    nc_msvc_mutex_ensure(m);
    if (ts == NULL) {
        return pthread_cond_wait(c, m);
    }
    struct timespec now;
    if (clock_gettime(clock_id, &now) != 0) return EINVAL;
    int64_t sec = (int64_t)ts->tv_sec - (int64_t)now.tv_sec;
    int64_t nsec = (int64_t)ts->tv_nsec - (int64_t)now.tv_nsec;
    if (sec < 0 || (sec == 0 && nsec <= 0)) {
        return ETIMEDOUT;
    }
    DWORD timeout;
    if (sec > 2147483LL) {
        timeout = 0x7FFFFFFE;
    } else {
        int64_t total_ns = sec * 1000000000LL + nsec;
        if (total_ns <= 0) return ETIMEDOUT;
        int64_t ms = (total_ns + 999999LL) / 1000000LL;
        timeout = ms >= 0x7FFFFFFFLL ? 0x7FFFFFFE : (DWORD)ms;
    }
    struct nc_pthread* self = nc_msvc_current_thread;
    if (self) self->waiting = c;
    BOOL ok = SleepConditionVariableCS(&c->cv, &m->cs, timeout);
    if (self) self->waiting = NULL;
    if (!ok) {
        DWORD err = GetLastError();
        return err == ERROR_TIMEOUT ? ETIMEDOUT : EINVAL;
    }
    if (self && InterlockedCompareExchange(&self->canceled, 1, 1) == 1) {
        nc_msvc_cleanup_run_all();
        nc_msvc_exit_canceled(self);
    }
    return 0;
}

static inline int pthread_cond_timedwait(pthread_cond_t* c, pthread_mutex_t* m,
                                         const struct timespec* ts) {
    nc_msvc_cond_ensure(c);
    return nc_msvc_cond_timedwait_clock(c, m, c->clock_id, ts);
}

static inline int pthread_cond_clockwait(pthread_cond_t* c, pthread_mutex_t* m,
                                         clockid_t clock_id, const struct timespec* ts) {
    return nc_msvc_cond_timedwait_clock(c, m, clock_id, ts);
}

/* ------------------------------------------------------------------ */
/* threads                                                            */
/* ------------------------------------------------------------------ */
static inline unsigned __stdcall nc_pthread_tramp(void* v) {
    struct nc_pthread* p = (struct nc_pthread*)v;
    nc_msvc_current_thread = p;
    p->id = GetCurrentThreadId();
    p->result = p->fn(p->arg);
    if (InterlockedCompareExchange(&p->state, 1, 0) == 2) {
        CloseHandle(p->handle);
        free(p);
    }
    return 0;
}

static inline int pthread_create(pthread_t* out, const pthread_attr_t* attr,
                                 void* (*fn)(void*), void* arg) {
    (void)attr;
    struct nc_pthread* p = (struct nc_pthread*)calloc(1, sizeof(*p));
    if (!p) return ENOMEM;
    p->fn = fn;
    p->arg = arg;
    unsigned tid = 0;
    p->handle = (HANDLE)_beginthreadex(NULL, 0, nc_pthread_tramp, p, 0, &tid);
    if (!p->handle) {
        free(p);
        return EAGAIN;
    }
    p->id = (DWORD)tid;
    *out = p;
    return 0;
}

static inline int pthread_join(pthread_t t, void** result) {
    if (!t || !t->handle) return EINVAL;
    WaitForSingleObject(t->handle, INFINITE);
    void* r = t->canceled ? PTHREAD_CANCELED : t->result;
    if (result) *result = r;
    CloseHandle(t->handle);
    free(t);
    return 0;
}

static inline int pthread_cancel(pthread_t t) {
    if (!t || !t->handle) return EINVAL;
    DWORD code = 0;
    if (!GetExitCodeThread(t->handle, &code) || code != STILL_ACTIVE) {
        return 0;
    }
    /* Cooperative cancellation: flag the thread and wake it if it is blocked in
       a condition variable, so it can run its cleanup handlers (releasing the
       locks it holds) and exit on its own. TerminateThread() cannot unwind a
       thread and leaves its locks and CRT state corrupted, so it is only used
       as a last resort when the thread never reaches a cancellation point. */
    InterlockedExchange(&t->canceled, 1);
    pthread_cond_t* c = t->waiting;
    if (c) {
        nc_msvc_cond_ensure(c);
        WakeAllConditionVariable(&c->cv);
    }
    if (WaitForSingleObject(t->handle, 500) == WAIT_TIMEOUT) {
        TerminateThread(t->handle, 0);
    }
    return 0;
}

static inline int pthread_detach(pthread_t t) {
    if (!t || !t->handle) return EINVAL;
    if (InterlockedCompareExchange(&t->state, 2, 0) == 0) {
        return 0; /* still running; the trampoline frees it on exit */
    }
    if (InterlockedCompareExchange(&t->state, 3, 1) == 1) {
        CloseHandle(t->handle);
        free(t);
    }
    return 0;
}

static __declspec(thread) struct nc_pthread nc_msvc_self;

static inline pthread_t pthread_self(void) {
    nc_msvc_self.id = GetCurrentThreadId();
    return &nc_msvc_self;
}

static inline int pthread_equal(pthread_t a, pthread_t b) {
    if (!a || !b) return 0;
    return a->id == b->id;
}

/* ------------------------------------------------------------------ */
/* one-shot init                                                      */
/* ------------------------------------------------------------------ */
typedef INIT_ONCE pthread_once_t;
#define PTHREAD_ONCE_INIT INIT_ONCE_STATIC_INIT

typedef struct {
    void (*fn)(void);
} nc_once_ctx;

static inline BOOL CALLBACK nc_once_cb(PINIT_ONCE io, PVOID param, PVOID* ctx) {
    (void)io;
    (void)ctx;
    ((nc_once_ctx*)param)->fn();
    return TRUE;
}

static inline int pthread_once(pthread_once_t* once, void (*fn)(void)) {
    nc_once_ctx c;
    c.fn = fn;
    return InitOnceExecuteOnce(once, nc_once_cb, &c, NULL) ? 0 : -1;
}

/* ------------------------------------------------------------------ */
/* stubs for APIs that do not exist on Windows                        */
/* ------------------------------------------------------------------ */
static inline int pthread_sigmask(int how, const int* set, int* oldset) {
    (void)how;
    (void)set;
    (void)oldset;
    return 0;
}

/* A cancelled thread unwinds through these handlers (see pthread_cancel), so
   locks taken around pthread_cond_wait() are released as POSIX requires. */
#define pthread_cleanup_push(routine, arg) \
    do { nc_msvc_cleanup_push((void (*)(void*))(routine), (void*)(arg)); {
#define pthread_cleanup_pop(execute) \
    } if (execute) { nc_msvc_cleanup_pop_exec(); } else { nc_msvc_cleanup_pop(); } } while (0)

#endif /* NOTCURSES_MSVC_PTHREAD_H */
