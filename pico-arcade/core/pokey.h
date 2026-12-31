/* POKEY: four voices, keyboard, pots, random numbers and timers. Stepped in
 * cycles of 1.79 MHz; k is the chip (a 7800 cartridge has one, the 5200 one). */
#ifndef POKEY_H
#define POKEY_H
#include <stdint.h>
#include <string.h>
typedef struct { uint8_t f[4], c[4], ctl, skctl, irqen, irqst, kbcode, skstat, out[4], pot[8]; int32_t n[4]; uint32_t cyc, pot0; } pokey_t;
static uint8_t *pk17, pk4[15], pk5[31], pk9[511]; static void *pk_ready;
static inline int pk_bit17(uint32_t i) { return pk17[i >> 3] >> (i & 7) & 1; }
static void pokey_init(void)
{
    if (pk_ready) return; pk17 = (uint8_t *)mm_alloc(16384 + 4, MM_HOT); pk_ready = pk17; uint32_t r = 0x1ffff; memset(pk17, 0, 16384 + 4);
    for (uint32_t i = 0; i < 131071; i++) { if (r & 1) pk17[i >> 3] |= 1 << (i & 7); r = r >> 1 | (((r >> 0) ^ (r >> 5)) & 1) << 16; }
    r = 15; for (int i = 0; i < 15; i++) { pk4[i] = r & 1; r = r >> 1 | ((r ^ r >> 1) & 1) << 3; }
    r = 31; for (int i = 0; i < 31; i++) { pk5[i] = r & 1; r = r >> 1 | ((r ^ r >> 2) & 1) << 4; }
    r = 511; for (int i = 0; i < 511; i++) { pk9[i] = r & 1; r = r >> 1 | ((r ^ r >> 4) & 1) << 8; }
}
static void pokey_reset(pokey_t *p) { memset(p, 0, sizeof *p); p->irqst = 0xff; p->skstat = 0xff; for (int i = 0; i < 8; i++) p->pot[i] = 114; }
static inline int32_t pk_period(const pokey_t *p, int k)
{
    const int b = (p->ctl & 1) ? 114 : 28;
    if (k == 1 && (p->ctl & 0x10)) { const int32_t v = p->f[0] | p->f[1] << 8; return (p->ctl & 0x40) ? v + 7 : (v + 1) * b; }
    if (k == 3 && (p->ctl & 8)) { const int32_t v = p->f[2] | p->f[3] << 8; return (p->ctl & 0x20) ? v + 7 : (v + 1) * b; }
    if ((k == 0 && (p->ctl & 0x40)) || (k == 2 && (p->ctl & 0x20))) return p->f[k] + 4;
    return (p->f[k] + 1) * b;
}
static uint8_t pokey_random(const pokey_t *p) { if (!(p->skctl & 3)) return 0xff; uint8_t v = 0; if (p->ctl & 0x80) { uint32_t i = p->cyc % 511; for (int k = 0; k < 8; k++) v = (uint8_t)(v << 1 | pk9[(i + k) % 511]); } else { uint32_t i = p->cyc % 131071; for (int k = 0; k < 8; k++) v = (uint8_t)(v << 1 | pk_bit17((i + k) % 131071)); } return v; }
/* n cycles; returns the timers (bits 0, 1, 2 = 1, 2, 4) that ran out, and adds the sound to *sum (level x cycles) */
static int GR_HOT(pokey_run)(pokey_t *p, int n, int32_t *sum)
{
    int t = 0; const uint32_t c0 = p->cyc; p->cyc += (uint32_t)n;
    for (int k = 0; k < 4; k++)
    {
        const uint8_t c = p->c[k]; const int vol = c & 15; if (c & 0x10) { *sum += vol * n; if (!(p->irqen & 7)) continue; }
        const int joined = (k == 0 && (p->ctl & 0x10)) || (k == 2 && (p->ctl & 8)); if (joined) continue;
        const int32_t per = pk_period(p, k); int32_t left = p->n[k], at = 0; int out = p->out[k], acc = 0;
        if (left > per) left = per;
        if (per < 8 && !(p->irqen & 7)) { if (!(c & 0x10)) *sum += vol * n / 2; continue; } /* beyond hearing */
        while (at + left <= n)
        {
            if (out) acc += left; at += left; left = per; t |= k == 0 ? 1 : k == 1 ? 2 : k == 3 ? 4 : 0;
            const uint32_t w = c0 + (uint32_t)at;
            if ((c & 0x80) || pk5[w % 31]) out = (c & 0x20) ? !out : (c & 0x40) ? pk4[w % 15] : (p->ctl & 0x80) ? pk9[w % 511] : pk_bit17(w % 131071);
        }
        if (out) acc += n - at; left -= n - at; p->n[k] = left; p->out[k] = (uint8_t)out; if (!(c & 0x10)) *sum += acc * vol;
    }
    return t;
}
static void pokey_w(pokey_t *p, int a, uint8_t d)
{
    a &= 15; if (a < 8) { if (a & 1) p->c[a >> 1] = d; else p->f[a >> 1] = d; return; }
    switch (a) { case 8: p->ctl = d; break; case 9: for (int k = 0; k < 4; k++) p->n[k] = pk_period(p, k); break; case 0x0b: p->pot0 = p->cyc; break; case 0x0e: p->irqen = d; p->irqst |= (uint8_t)~d; break; case 0x0f: p->skctl = d; break; }
}
static uint8_t pokey_r(pokey_t *p, int a)
{
    a &= 15; if (a < 8) { const uint32_t e = (p->cyc - p->pot0) / ((p->skctl & 4) ? 1 : 114); return e > p->pot[a] ? p->pot[a] : (uint8_t)e; }
    switch (a) { case 8: { const uint32_t e = (p->cyc - p->pot0) / ((p->skctl & 4) ? 1 : 114); uint8_t v = 0; for (int i = 0; i < 8; i++) if (e <= p->pot[i]) v |= 1 << i; return v; } case 9: return p->kbcode; case 0x0a: return pokey_random(p); case 0x0e: return p->irqst; case 0x0f: return p->skstat; } return 0xff;
}
#endif
