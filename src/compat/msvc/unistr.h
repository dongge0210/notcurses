// notcurses MSVC compatibility layer -- minimal libunistring unistr.h.
#ifndef NOTCURSES_MSVC_UNISTR_H
#define NOTCURSES_MSVC_UNISTR_H

#include <stdint.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

uint8_t* u32_to_u8(const uint32_t* s, size_t n, uint8_t* resultbuf, size_t* lengthp);

#ifdef __cplusplus
}
#endif

#endif
