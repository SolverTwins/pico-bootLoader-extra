/* Votrax SC-01: the speech chip. What its die does, as MAME 0.264 has it
 * (src/devices/sound/votrax.cpp, by Olivier Galibert, BSD-3-Clause), in single
 * precision and with its output taken at our rate. Its filters are made of
 * switched capacitors, so their shape follows the clock and only the pace of
 * the samples changes with it. Its table of phonemes is its own ROM. */
#pragma once
#include <stdint.h>
#include <string.h>
#include <math.h>
typedef struct { float x[3], y[3], a[4], b[4]; } votrax_f3;
typedef struct
{
	const uint8_t *rom; uint32_t clock, acc, step; float held;
	uint8_t inflection, phone, dur, vd, cld, fa, fc, va, f1, f2, f2q, f3, rclosure, pause;
	uint8_t cfa, cfc, cva, cf1, cf2, cf2q, cf3, tfa, tfc, tva, tf1, tf2, tf2q, tf3;
	uint16_t phonetick, noise; uint8_t ticks, pitch, closure, upd, cur_closure, cur_noise; uint32_t n;
	votrax_f3 v1, v2, v3, v4, ns; float fxa, fxb0, fxb1, fxy;
} votrax_t;
static inline uint8_t votrax_b(uint64_t v, int a, int b, int c, int d) { return (uint8_t)(((v >> a) & 1) << 3 | ((v >> b) & 1) << 2 | ((v >> c) & 1) << 1 | ((v >> d) & 1)); }
static inline uint64_t votrax_row(const uint8_t *rom, int phone) { for (int i = 0; i < 64; i++) { uint64_t v = 0; for (int k = 7; k >= 0; k--) v = v << 8 | rom[i * 8 + k]; if (((v >> 56) & 0x3f) == (uint64_t)phone) return v; } return 0; }
static inline int votrax_duration(uint64_t v) { v = ~v; return (int)(((v >> 37) & 1) << 6 | ((v >> 38) & 1) << 5 | ((v >> 39) & 1) << 4 | ((v >> 40) & 1) << 3 | ((v >> 41) & 1) << 2 | ((v >> 42) & 1) << 1 | ((v >> 43) & 1)); }
static inline float votrax_caps(int v, const uint16_t *c, int n) { float t = 0; for (int i = 0; i < n; i++) if (v >> i & 1) t += c[i]; return t; }
/* the unit of time is the chip's sample, so the capacitors' clock is one half */
static void votrax_std(votrax_f3 *f, float c1t, float c1b, float c2t, float c2b, float c3, float c4)
{
	const float cc = 0.5f, k0 = c1t / (cc * c1b), k1 = c4 * c2t / (cc * c1b * c3), k2 = c4 * c2b / (cc * cc * c1b * c3), pi = 3.14159265f;
	const float fp = sqrtf(fabsf(k0 * k1 - k2)) / (2 * pi * k2), zc = 2 * pi * fp / tanf(pi * fp), m0 = zc * k0, m1 = zc * k1, m2 = zc * zc * k2, q = 1 / (1 + m1 + m2);
	f->a[0] = (1 + m0) * q; f->a[1] = (3 + m0) * q; f->a[2] = (3 - m0) * q; f->a[3] = (1 - m0) * q; f->b[1] = (3 + m1 - m2) * q; f->b[2] = (3 - m1 - m2) * q; f->b[3] = (1 - m1 + m2) * q;
}
static inline float votrax_go(votrax_f3 *f, float v)
{
	const float y = v * f->a[0] + f->x[0] * f->a[1] + f->x[1] * f->a[2] + f->x[2] * f->a[3] - f->y[0] * f->b[1] - f->y[1] * f->b[2] - f->y[2] * f->b[3];
	f->x[2] = f->x[1]; f->x[1] = f->x[0]; f->x[0] = v; f->y[2] = f->y[1]; f->y[1] = f->y[0]; f->y[0] = y; return y;
}
static void votrax_filters(votrax_t *c, int force)
{
	static const uint16_t C1[4] = {2546, 4973, 9861, 19724}, CQ[4] = {1390, 2965, 5875, 11297}, C2[5] = {833, 1663, 3164, 6327, 12654}, C3[4] = {2226, 4485, 9056, 18111};
	c->tfa = c->cfa >> 4; c->tfc = c->cfc >> 4; c->tva = c->cva >> 4;
	if (force || c->tf1 != c->cf1 >> 4) { c->tf1 = c->cf1 >> 4; votrax_std(&c->v1, 11247, 11797, 949, 52067, 2280 + votrax_caps(c->tf1, C1, 4), 166272); }
	if (force || c->tf2 != c->cf2 >> 3 || c->tf2q != c->cf2q >> 4) { c->tf2 = c->cf2 >> 3; c->tf2q = c->cf2q >> 4; votrax_std(&c->v2, 24840, 29154, 829 + votrax_caps(c->tf2q, CQ, 4), 38180, 2352 + votrax_caps(c->tf2, C2, 5), 34270); }
	if (force || c->tf3 != c->cf3 >> 4) { c->tf3 = c->cf3 >> 4; votrax_std(&c->v3, 0, 17594, 868, 18828, 8480 + votrax_caps(c->tf3, C3, 4), 50019); }
	if (!force) return;
	votrax_std(&c->v4, 0, 28810, 1165, 21457, 8558, 7289);
	{ const float cc = 0.5f, pi = 3.14159265f, k = 23131 / (cc * 1122) * (150.0f / 4000.0f), fp = 1 / (2 * pi * k), zc = 2 * pi * fp / tanf(pi * fp), m = zc * k; c->fxa = 1 / (1 + m); c->fxb1 = (1 - m) / (1 + m); }
	{
		const float cc = c->clock / 36.0f, fs = c->clock / 18.0f, pi = 3.14159265f, c1 = 15500, c2t = 14854, c2b = 8450, c3 = 9523, c4 = 14083, k0 = c2t * c3 * c2b / c4, k1 = c2t * (cc * c2b), k2 = c1 * c2t * c3 / (cc * c4);
		const float fp = sqrtf(1 / k2) / (2 * pi), zc = 2 * pi * fp / tanf(pi * fp / fs), m0 = zc * k0, m1 = zc * k1, m2 = zc * zc * k2, q = 1 / (1 + m1 + m2); /* this one does follow the clock */
		memset(c->ns.a, 0, sizeof c->ns.a); memset(c->ns.b, 0, sizeof c->ns.b); c->ns.a[0] = m0 * q; c->ns.a[2] = -m0 * q; c->ns.b[1] = (2 - 2 * m2) * q; c->ns.b[2] = (1 - m1 + m2) * q;
	}
}
static void votrax_phone(votrax_t *c, int phone)
{
	c->phone = (uint8_t)phone; c->phonetick = 0; c->ticks = 0; const uint64_t v = votrax_row(c->rom, phone);
	c->f1 = votrax_b(v, 0, 7, 14, 21); c->va = votrax_b(v, 1, 8, 15, 22); c->f2 = votrax_b(v, 2, 9, 16, 23); c->fc = votrax_b(v, 3, 10, 17, 24); c->f2q = votrax_b(v, 4, 11, 18, 25); c->f3 = votrax_b(v, 5, 12, 19, 26); c->fa = votrax_b(v, 6, 13, 20, 27);
	c->cld = votrax_b(v, 34, 32, 30, 28); c->vd = votrax_b(v, 35, 33, 31, 29); c->rclosure = v >> 36 & 1; c->dur = (uint8_t)votrax_duration(v); c->pause = phone == 0x03 || phone == 0x3e;
	if (c->cld == 0) c->cur_closure = c->rclosure;
}
static inline void votrax_clock(votrax_t *c, uint32_t clk, uint32_t rate) { c->clock = clk; c->step = (uint32_t)(((uint64_t)(clk / 18) << 16) / rate); if (c->rom) votrax_filters(c, 1); }
static void votrax_reset(votrax_t *c) { const uint8_t *r = c->rom; const uint32_t k = c->clock, s = c->step; memset(c, 0, sizeof *c); c->rom = r; c->clock = k; c->step = s; votrax_phone(c, 0x3f); votrax_filters(c, 1); c->cur_closure = 1; }
static inline void votrax_ip(uint8_t *r, int t) { *r = (uint8_t)(*r - (*r >> 3) + (t << 1)); }
static void votrax_chip(votrax_t *c)
{
	if (c->ticks != 0x10 && ++c->phonetick == ((c->dur << 2) | 1)) { c->phonetick = 0; if (++c->ticks == c->cld) c->cur_closure = c->rclosure; }
	if (++c->upd == 0x30) c->upd = 0;
	if (c->upd == 0x28 && (!c->pause || !(c->tfa || c->tva))) { votrax_ip(&c->cfc, c->fc); votrax_ip(&c->cf1, c->f1); votrax_ip(&c->cf2, c->f2); votrax_ip(&c->cf2q, c->f2q); votrax_ip(&c->cf3, c->f3); }
	if (!(c->upd & 15)) { if (c->ticks >= c->vd) votrax_ip(&c->cfa, c->fa); if (c->ticks >= c->cld) votrax_ip(&c->cva, c->va); }
	if (!c->cur_closure && (c->tfa || c->tva)) c->closure = 0; else if (c->closure != 7 << 2) c->closure++;
	c->pitch++; if (c->pitch == (uint8_t)((0xe0 ^ (c->inflection << 5) ^ (c->tf1 << 1)) + 2)) c->pitch = 0;
	if ((c->pitch & 0xf9) == 0x08) votrax_filters(c, 0);
	const int in = c->cur_noise && c->noise != 0x7fff; c->noise = (uint16_t)(((c->noise << 1) & 0x7ffe) | in); c->cur_noise = !(((c->noise >> 14) ^ (c->noise >> 13)) & 1);
}
static float votrax_sample(votrax_t *c)
{
	static const float W[9] = {0, -4 / 7.0f, 7 / 7.0f, 6 / 7.0f, 5 / 7.0f, 4 / 7.0f, 3 / 7.0f, 2 / 7.0f, 1 / 7.0f};
	if (++c->n & 1) votrax_chip(c);
	float v = c->pitch >= (9 << 3) ? 0 : W[c->pitch >> 3]; v = votrax_go(&c->v1, v * c->tva * (1 / 15.0f)); v = votrax_go(&c->v2, v);
	const float n = votrax_go(&c->ns, ((c->pitch & 0x40) && c->cur_noise ? 1e4f : -1e4f) * c->tfa * (1 / 15.0f));
	v = votrax_go(&c->v3, v); v += n * (float)(5 + (15 ^ c->tfc)) * (1 / 20.0f); v = votrax_go(&c->v4, v); v = v * (float)(7 ^ (c->closure >> 2)) * (1 / 7.0f);
	c->fxy = v * c->fxa - c->fxy * c->fxb1; return c->fxy * 0.35f;
}
/* one of our samples, 1.0 = 32768 */
static inline int32_t votrax_out(votrax_t *c) { c->acc += c->step; int k = c->acc >> 16; c->acc &= 0xffff; if (k) { float t = 0; for (int i = 0; i < k; i++) t += votrax_sample(c); c->held = t / k; } return (int32_t)(c->held * 32768.0f); }
