// notcurses MSVC compatibility layer -- minimal libunistring unictype.h.
#ifndef NOTCURSES_MSVC_UNICTYPE_H
#define NOTCURSES_MSVC_UNICTYPE_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef uint32_t ucs4_t;

#define UC_CATEGORY_MASK_Z  0x00010000u
#define UC_CATEGORY_MASK_Zl 0x00020000u
#define UC_CATEGORY_MASK_Zp 0x00040000u
#define UC_CATEGORY_MASK_Zs 0x00080000u

int uc_is_general_category_withtable(uint32_t uc, uint32_t bitmask);
int uc_is_property_variation_selector(uint32_t uc);

#ifdef __cplusplus
}
#endif

#endif
