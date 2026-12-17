// notcurses MSVC compatibility layer -- minimal libunistring unigbrk.h.
#ifndef NOTCURSES_MSVC_UNIGBRK_H
#define NOTCURSES_MSVC_UNIGBRK_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

int uc_is_grapheme_break(uint32_t a, uint32_t b);

#ifdef __cplusplus
}
#endif

#endif
