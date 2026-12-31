// license:MIT
/* The sound of the 2A03, written for pico-arcade: two pulses, a triangle, a
 * noise and the delta channel, stepped once an output sample; its frame counter
 * runs by itself at 240 Hz. */
#pragma once
#include <stdint.h>
typedef struct {
	const uint8_t *rom; uint32_t step, seq; int seqn; uint8_t r[24], en;
	struct { uint32_t ph, inc; int len, env, envdiv, sweepdiv; int per; bool start, reload, mute; uint8_t s; } p[2];
	struct { uint32_t ph, inc; int len, lin, per; bool reload; int out; uint8_t s; } t;
	struct { uint32_t ph, inc; int len, env, envdiv; bool start; uint32_t sr; } n;
	struct { uint32_t ph, inc; uint32_t addr, left; int bits, out; uint8_t sh; } d;
	uint32_t clk, rate;
} nes_t;
static const uint8_t nes_len[32] = {10, 254, 20, 2, 40, 4, 80, 6, 160, 8, 60, 10, 14, 12, 26, 14, 12, 16, 24, 18, 48, 20, 96, 22, 192, 24, 72, 26, 16, 28, 32, 30};
static const uint16_t nes_noise[16] = {4, 8, 16, 32, 64, 96, 128, 160, 202, 254, 380, 508, 762, 1016, 2034, 4068};
static const uint16_t nes_dmc[16] = {428, 380, 340, 320, 286, 254, 226, 214, 190, 160, 142, 128, 106, 84, 72, 54};
/* 16.16 of steps a sample for a period in CPU clocks */
static inline uint32_t nes_inc(const nes_t *a, uint32_t per) { return (uint32_t)((((uint64_t)a->clk << 16) / per) / a->rate); }
static inline void nes_reset(nes_t *a) { const uint32_t c = a->clk, r = a->rate; const uint8_t *m = a->rom; __builtin_memset(a, 0, sizeof *a); a->clk = c; a->rate = r; a->rom = m; a->n.sr = 1; a->seq = 0; }
static inline void nes_pper(nes_t *a, int i) { const int per = a->p[i].per; a->p[i].mute = per < 8 || (!(a->r[i * 4 + 1] & 8) && per + (per >> (a->r[i * 4 + 1] & 7)) > 0x7ff); a->p[i].inc = nes_inc(a, 16u * (uint32_t)(per + 1)); }
static inline void nes_write(nes_t *a, int o, uint8_t d)
{
	if (o >= 24) return; a->r[o] = d;
	switch (o)
	{
	case 1: case 5: a->p[o >> 2].reload = true; nes_pper(a, o >> 2); break;
	case 2: case 6: a->p[o >> 2].per = (a->p[o >> 2].per & 0x700) | d; nes_pper(a, o >> 2); break;
	case 3: case 7: a->p[o >> 2].per = (a->p[o >> 2].per & 0xff) | ((d & 7) << 8); a->p[o >> 2].s = 0; a->p[o >> 2].start = true; if (a->en & (1 << (o >> 2))) a->p[o >> 2].len = nes_len[d >> 3]; nes_pper(a, o >> 2); break;
	case 10: a->t.per = (a->t.per & 0x700) | d; a->t.inc = nes_inc(a, (uint32_t)a->t.per + 1); break;
	case 11: a->t.per = (a->t.per & 0xff) | ((d & 7) << 8); a->t.inc = nes_inc(a, (uint32_t)a->t.per + 1); a->t.reload = true; if (a->en & 4) a->t.len = nes_len[d >> 3]; break;
	case 14: a->n.inc = nes_inc(a, nes_noise[d & 15]); break;
	case 15: a->n.start = true; if (a->en & 8) a->n.len = nes_len[d >> 3]; break;
	case 16: a->d.inc = nes_inc(a, nes_dmc[d & 15]); break;
	case 17: a->d.out = d & 0x7f; break;
	case 21: a->en = d; if (!(d & 1)) a->p[0].len = 0; if (!(d & 2)) a->p[1].len = 0; if (!(d & 4)) a->t.len = 0; if (!(d & 8)) a->n.len = 0; if (!(d & 16)) a->d.left = 0; else if (!a->d.left) { a->d.addr = 0xc000u + a->r[18] * 64u; a->d.left = a->r[19] * 16u + 1; } break;
	}
}
static inline void nes_envelope(uint8_t ctl, int *env, int *div, bool *start) { if (*start) { *start = false; *env = 15; *div = ctl & 15; } else if (--*div < 0) { *div = ctl & 15; if (*env) --*env; else if (ctl & 0x20) *env = 15; } }
static inline void nes_frame(nes_t *a)
{
	for (int i = 0; i < 2; i++) nes_envelope(a->r[i * 4], &a->p[i].env, &a->p[i].envdiv, &a->p[i].start);
	nes_envelope(a->r[12], &a->n.env, &a->n.envdiv, &a->n.start);
	if (a->t.reload) a->t.lin = a->r[8] & 0x7f; else if (a->t.lin) a->t.lin--; if (!(a->r[8] & 0x80)) a->t.reload = false;
	if (++a->seqn & 1) return;
	for (int i = 0; i < 2; i++)
	{
		if (a->p[i].len && !(a->r[i * 4] & 0x20)) a->p[i].len--;
		const uint8_t s = a->r[i * 4 + 1]; if (--a->p[i].sweepdiv < 0) { a->p[i].sweepdiv = s >> 4 & 7; if ((s & 0x80) && (s & 7) && !a->p[i].mute) { const int c = a->p[i].per >> (s & 7); a->p[i].per += s & 8 ? -c - (i ? 0 : 1) : c; if (a->p[i].per < 0) a->p[i].per = 0; nes_pper(a, i); } }
		if (a->p[i].reload) { a->p[i].reload = false; a->p[i].sweepdiv = s >> 4 & 7; }
	}
	if (a->t.len && !(a->r[8] & 0x80)) a->t.len--; if (a->n.len && !(a->r[12] & 0x20)) a->n.len--;
}
static inline int nes_out(nes_t *a)
{
	static const uint8_t duty[4] = {0x02, 0x06, 0x1e, 0xf9}; int pu = 0, tnd = 0;
	a->seq += (240u << 16) / a->rate + 1; if (a->seq >= 65536) { a->seq -= 65536; nes_frame(a); }
	for (int i = 0; i < 2; i++)
	{
		a->p[i].ph += a->p[i].inc; a->p[i].s = (a->p[i].s + (a->p[i].ph >> 16)) & 7; a->p[i].ph &= 0xffff;
		if (a->p[i].len && !a->p[i].mute && (duty[a->r[i * 4] >> 6] >> a->p[i].s & 1)) pu += a->r[i * 4] & 0x10 ? a->r[i * 4] & 15 : a->p[i].env;
	}
	if (a->t.len && a->t.lin && a->t.per > 1) { a->t.ph += a->t.inc; a->t.s = (a->t.s + (a->t.ph >> 16)) & 31; a->t.ph &= 0xffff; a->t.out = a->t.s < 16 ? 15 - a->t.s : a->t.s - 16; }
	tnd = a->t.out * 851;
	a->n.ph += a->n.inc; for (uint32_t k = a->n.ph >> 16; k; k--) { const uint32_t s = a->n.sr; a->n.sr = (s >> 1) | (((s ^ (s >> (a->r[14] & 0x80 ? 6 : 1))) & 1) << 14); } a->n.ph &= 0xffff;
	if (a->n.len && !(a->n.sr & 1)) tnd += (a->r[12] & 0x10 ? a->r[12] & 15 : a->n.env) * 494;
	if (a->d.left || a->d.bits) { a->d.ph += a->d.inc; for (uint32_t k = a->d.ph >> 16; k; k--) {
		if (!a->d.bits) { if (!a->d.left) break; a->d.sh = a->rom ? a->rom[a->d.addr & 0xffff] : 0; a->d.bits = 8; a->d.addr = ((a->d.addr + 1) & 0xffff) | 0x8000; if (!--a->d.left && (a->r[16] & 0x40)) { a->d.addr = 0xc000u + a->r[18] * 64u; a->d.left = a->r[19] * 16u + 1; } }
		const int v = a->d.out + (a->d.sh & 1 ? 2 : -2); if (v >= 0 && v < 128) a->d.out = v; a->d.sh >>= 1; a->d.bits--; } a->d.ph &= 0xffff; }
	tnd += a->d.out * 335;
	return (pu * 752 + tnd) * 32 / 100; /* of 100000 at full scale */
}
