/* The two voices of the TIA, a sample every 114 colour clocks (31.4 kHz).
 * After Ron Fries' description of the chip. */
#ifndef TIASND_H
#define TIASND_H
#include <stdint.h>
static struct { uint8_t c[2], f[2], v[2], n[2], out[2], p5[2], p4[2], d3[2]; uint16_t p9[2]; } ts;
static uint8_t ts4[15], ts5[31], ts9[511]; static uint32_t ts_ph, ts_acc, ts_n;
static void ts_poly(uint8_t *b, int size, int f0, int f1) { int x = (1 << size) - 1; for (int i = 0; i < (1 << size) - 1; i++) { b[i] = x & 1; x = ((((x >> (size - f0)) ^ (x >> (size - f1))) & 1) << (size - 1)) | (x >> 1); } }
static void ts_init(void) { ts_poly(ts4, 4, 4, 3); ts_poly(ts5, 5, 5, 3); ts_poly(ts9, 9, 9, 5); }
static inline int ts_sample(void)
{
    int s = 0;
    for (int k = 0; k < 2; k++)
    {
        const uint8_t c = ts.c[k];
        if (c == 0 || c == 11) { s += ts.v[k]; continue; }
        if (ts.n[k]) ts.n[k]--;
        else
        {
            ts.n[k] = ts.f[k];
            if ((c & 12) == 12) { ts.d3[k]++; if (ts.d3[k] < 3) goto done; ts.d3[k] = 0; }
            const uint8_t prev = ts5[ts.p5[k]]; if (++ts.p5[k] == 31) ts.p5[k] = 0; const uint8_t p = ts.p5[k];
            if ((c & 2) == 0 || ((c & 1) == 0 && (p == 1 || p == 19)) || ((c & 1) == 1 && ts5[p]) || (c == 15 && ts5[p] != prev))
            {
                if (c & 4) ts.out[k] ^= 1;
                else if (c & 8) { if (c == 8) { if (++ts.p9[k] == 511) ts.p9[k] = 0; ts.out[k] = ts9[ts.p9[k]]; } else ts.out[k] = ts5[p]; }
                else { if (++ts.p4[k] == 15) ts.p4[k] = 0; ts.out[k] = ts4[ts.p4[k]]; }
            }
        }
    done:
        if (ts.out[k]) s += ts.v[k];
    }
    return s;
}
#endif
