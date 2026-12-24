/* the core's build glue, for the files taken from the repository of that name */
#ifndef RC_PORT_H
#define RC_PORT_H
#if defined(PICO_ON_DEVICE) && PICO_ON_DEVICE
#include "pico.h"
#define RC_HOT(f) __not_in_flash_func(f)
#define RC_RAM_DATA __not_in_flash("mm")
#define RC_RAM_CONST __not_in_flash("mmro")
#else
#define RC_HOT(f) f
#define RC_RAM_DATA
#define RC_RAM_CONST
#endif
#define RC_RODATA RC_RAM_CONST
#endif
#ifndef H6280_HOT
#define H6280_HOT(f) RC_HOT(f)
#define H6280_RODATA
#endif
