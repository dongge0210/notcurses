// notcurses MSVC compatibility layer -- <stdatomic.h> subset.
//
// Covers the atomics used by notcurses-core: pointer CAS/load/store and
// integer fetch-add. Implemented with MSVC's _Interlocked intrinsics.
#ifndef NOTCURSES_MSVC_STDATOMIC_H
#define NOTCURSES_MSVC_STDATOMIC_H

#include <intrin.h>

#define _Atomic

typedef volatile long atomic_int;
typedef volatile long atomic_uint_fast32_t;

static __inline void* nc_msvc_atomic_load_ptr(void* volatile* obj) {
    return _InterlockedCompareExchangePointer((void* volatile*)obj, (void*)0, (void*)0);
}

static __inline void nc_msvc_atomic_store_ptr(void* volatile* obj, void* val) {
    _InterlockedExchangePointer((void* volatile*)obj, val);
}

static __inline int nc_msvc_atomic_cas_ptr(void* volatile* obj, void** expected, void* desired) {
    void* prev = _InterlockedCompareExchangePointer((void* volatile*)obj, desired, *expected);
    if (prev == *expected) {
        return 1;
    }
    *expected = prev;
    return 0;
}

#define atomic_load(obj) nc_msvc_atomic_load_ptr((void* volatile*)(obj))
#define atomic_store(obj, val) nc_msvc_atomic_store_ptr((void* volatile*)(obj), (void*)(val))
#define atomic_compare_exchange_strong(obj, exp, des) \
    nc_msvc_atomic_cas_ptr((void* volatile*)(obj), (exp), (void*)(des))

static __inline long atomic_fetch_add(volatile long* obj, long val) {
    return _InterlockedExchangeAdd(obj, val);
}

#endif /* NOTCURSES_MSVC_STDATOMIC_H */
