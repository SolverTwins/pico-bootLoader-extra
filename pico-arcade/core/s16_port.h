/* the core's build glue, for the files taken from the repository of that name */
#ifndef S16_PORT_H
#define S16_PORT_H
#if defined(PICO_ON_DEVICE) && PICO_ON_DEVICE
#include "pico.h"
#define S16_HOT(f) f
#define S16_RAM_DATA __not_in_flash("mm")
#define S16_RAM_CONST 
#else
#define S16_HOT(f) f
#define S16_RAM_DATA
#define S16_RAM_CONST
#endif
#define S16_RODATA S16_RAM_CONST
#endif
