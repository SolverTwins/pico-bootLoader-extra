/* TMS9128 (TMS9918A family) as an overlay: colour 0 lets the picture through. */
#ifndef TMS9128_H
#define TMS9128_H
#include <stdbool.h>
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
typedef struct
{
    uint8_t *vram; /* 16 KB */
    uint8_t reg[8], status, latch, ahead, second;
    uint16_t addr;
    uint32_t serial; /* changes with what is on the screen */
} tms9128_t;
void tms_reset(tms9128_t *t, uint8_t *vram);
void tms_data_w(tms9128_t *t, uint8_t v);
uint8_t tms_data_r(tms9128_t *t);
void tms_ctrl_w(tms9128_t *t, uint8_t v);
uint8_t tms_status_r(tms9128_t *t);
void tms_vblank(tms9128_t *t);
static inline bool tms_int(const tms9128_t *t) { return (t->status & 0x80) && (t->reg[1] & 0x20); }
/* a row of 320 colours 0..15, line 0 the first of the 192 of the picture, the
 * border around them; false when it is all 0, where the disc's picture shows */
bool tms_line(const tms9128_t *t, int line, uint8_t *out);
extern const uint8_t tms_rgb[16][3];
#ifdef __cplusplus
}
#endif
#endif
