/* the core's build glue, for the files taken from the repository of that name */
#ifndef R2_PORT_H
#define R2_PORT_H
#if defined(PICO_ON_DEVICE) && PICO_ON_DEVICE
#include "pico.h"
#define R2_HOT(f) __not_in_flash_func(f)
#define R2_RAM_DATA __not_in_flash("mm")
#define R2_RAM_CONST __not_in_flash("mmro")
#else
#define R2_HOT(f) f
#define R2_RAM_DATA
#define R2_RAM_CONST
#endif
#define R2_RODATA R2_RAM_CONST
#endif
