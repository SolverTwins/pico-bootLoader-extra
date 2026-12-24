/* SN76496 */
#ifndef PSG_H
#define PSG_H
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
typedef struct
{
    uint16_t period[3], count[3];
    uint8_t vol[4], out[4], noise, latch;
    uint16_t ncount;
    uint32_t lfsr, frac, step;
} psg_t;
void psg_reset(psg_t *p, uint32_t clock, uint32_t rate);
void psg_write(psg_t *p, uint8_t v);
void psg_render(psg_t *p, int16_t *out, int n, int level); /* added to out */
#ifdef __cplusplus
}
#endif
#endif
