/* Build glue: what goes to SRAM on the board. */
#ifndef MM_PORT_H
#define MM_PORT_H
#if defined(PICO_ON_DEVICE) && PICO_ON_DEVICE
#include "pico.h"
#define MM_HOTF(f) __attribute__((noinline)) __not_in_flash_func(f)
#define MM_RAM_DATA __not_in_flash("mm")
#define MM_RAM_CONST __not_in_flash("mmro")
#else
#define MM_HOTF(f) f
#define MM_RAM_DATA
#define MM_RAM_CONST
#endif
#endif
