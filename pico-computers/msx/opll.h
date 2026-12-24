/* YM2413: Mitsutaka Okazaki's emu2413 */
#ifndef MSX_OPLL_H
#define MSX_OPLL_H
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
void opll_reset(void);
void opll_write(uint8_t reg, uint8_t v);
int opll_sample(void); /* at 44100 Hz */
void *opll_state(uint32_t *size);
#ifdef __cplusplus
}
#endif
#endif
