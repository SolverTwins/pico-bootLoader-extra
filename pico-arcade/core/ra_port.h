/* the core's build glue, for the files taken from the repository of that name */
#ifndef RA_PORT_H
#define RA_PORT_H
#if defined(PICO_ON_DEVICE) && PICO_ON_DEVICE
#include "pico.h"
#define RA_HOT(f) __not_in_flash_func(f)
#define RA_RAM_DATA __not_in_flash("mm")
#define RA_RAM_CONST __not_in_flash("mmro")
#else
#define RA_HOT(f) f
#define RA_RAM_DATA
#define RA_RAM_CONST
#endif
#define RA_RODATA RA_RAM_CONST
#endif
