/* the core's build glue, for the files taken from the repository of that name */
#ifndef GAL_PORT_H
#define GAL_PORT_H
#if defined(PICO_ON_DEVICE) && PICO_ON_DEVICE
#include "pico.h"
#define GAL_HOT(f) __not_in_flash_func(f)
#define GAL_RAM_DATA __not_in_flash("mm")
#define GAL_RAM_CONST __not_in_flash("mmro")
#else
#define GAL_HOT(f) f
#define GAL_RAM_DATA
#define GAL_RAM_CONST
#endif
#define GAL_RODATA GAL_RAM_CONST
#endif
