/* V9938 / V9958 (and as much of a TMS9918A as the MSX1 needs) */
#ifndef MSX_VDP_H
#define MSX_VDP_H
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
typedef struct
{
    uint8_t reg[64], stat[10], latch, second, readahead, palsecond, pallatch;
    uint16_t ptr;          /* the low 14 bits of the address */
    uint16_t pal[16];      /* 0GRB, 3 bits each */
    uint8_t type;          /* 0 TMS9918A, 1 V9938, 2 V9958 */
    uint8_t field;
    uint8_t blink, blinkcnt;
    int line;              /* the display line now, from the first one shown */
    /* the command in hand, for those the CPU feeds */
    uint8_t cmd, ce, tr;
    int sx, sy, dx, dy, nx, ny, ax, ay;
    uint32_t busy;         /* until this T state */
} vdp_t;
extern vdp_t vdp;
extern uint8_t vram[0x20000];
extern uint16_t vdp_pal16[16], vdp_avgmask; /* framebuffer colours */
extern uint16_t vdp_rgb332[256];
extern uint16_t (*vdp_rgb)(uint8_t, uint8_t, uint8_t);

void vdp_reset(int type);
void vdp_colours(void); /* everything the framebuffer colours are made from */
void vdp_write(int port, uint8_t v, uint32_t now, int hr);
uint8_t vdp_read(int port, uint32_t now, int hr);
int vdp_irq(void);
int vdp_lines(void); /* of the picture: 192 or 212 */
void vdp_hblank(void); /* at the end of the display line vdp.line */
void vdp_vblank(void);
void vdp_draw(uint16_t *fb, int line); /* a row of 320 pixels; line outside the picture: border */
#ifdef __cplusplus
}
#endif
#endif
