/* General Instrument SP0250: speech from a train of pulses or noise through
 * six resonators. After MAME's sp0250.cpp (BSD-3-Clause, Olivier Galibert). */
#ifndef SP0250_H
#define SP0250_H
#include <stdbool.h>
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
typedef struct
{
    uint8_t fifo[15], pos, voiced;
    uint16_t amp, lfsr;
    uint8_t pitch, pcount, repeat, rcount;
    struct { int16_t f, b, z1, z2; } filter[6];
} sp0250_t;
void sp0250_init(sp0250_t *s);
void sp0250_reset(sp0250_t *s);
void sp0250_write(sp0250_t *s, uint8_t v);
static inline bool sp0250_drq(const sp0250_t *s) { return s->pos != 15; } /* it wants bytes */
int sp0250_next(sp0250_t *s); /* a sample, -64 to 63, at clock / 312 */
#ifdef __cplusplus
}
#endif
#endif
