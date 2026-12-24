/* in the place of pico-robocop's: what Musashi's files want of it */
#ifndef RC_INTERNAL_H
#define RC_INTERNAL_H
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#if defined(PICO_ON_DEVICE) && PICO_ON_DEVICE
#include "pico.h"
#ifndef RC_HOT
#define RC_HOT(f) __not_in_flash_func(f)
#endif
#ifndef RC_RAM_DATA
#define RC_RAM_DATA __not_in_flash("ra")
#endif
#ifndef RC_RAM_CONST
#define RC_RAM_CONST __not_in_flash("raro")
#endif
#define RC_INLINE_HOT __attribute__((section(".time_critical.rc_inline")))
#else
#ifndef RC_HOT
#define RC_HOT(f) f
#endif
#ifndef RC_RAM_DATA
#define RC_RAM_DATA
#endif
#ifndef RC_RAM_CONST
#define RC_RAM_CONST
#endif
#define RC_INLINE_HOT
#endif
#endif
