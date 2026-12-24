/* the core's build glue, for the files taken from the repository of that name */
#ifndef GR_PORT_H
#define GR_PORT_H
#if defined(PICO_ON_DEVICE) && PICO_ON_DEVICE
#include "pico.h"
#define GR_HOT(f) __not_in_flash_func(f)
#define GR_RAM_DATA __not_in_flash("mm")
#define GR_RAM_CONST __not_in_flash("mmro")
#else
#define GR_HOT(f) f
#define GR_RAM_DATA
#define GR_RAM_CONST
#endif
#if GR_Z80_IN_FLASH /* a Z80 that only plays the sound, where the SRAM is needed for the main CPU */
#define GR_Z80_HOT(f) f
#else
#define GR_Z80_HOT(f) GR_HOT(f)
#endif
#define GR_RODATA GR_RAM_CONST
#endif
