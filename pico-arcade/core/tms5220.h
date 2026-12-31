// license:BSD-3-Clause
// copyright-holders:Frank Palazzolo, Aaron Giles, Jonathan Gevaryahu, Raphael Nabet, Couriersud, Michael Zapf
/* The voice of a TMS5220, after MAME's tms5220.cpp: the lattice filter, fed one
 * frame at a time (the frames are read by the device, that knows the time). */
#pragma once
#include <stdint.h>
static const uint8_t tms_energy[16] = { 0, 1, 2, 3, 4, 6, 8, 11, 16, 23, 33, 47, 63, 85,114, 0 };
static const uint8_t tms_pitch[64] = { 0, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31, 32, 33, 34, 35, 36, 37, 38, 39, 40, 41, 42, 44, 46, 48, 50, 52, 53, 56, 58, 60, 62, 65, 68, 70, 72, 76, 78, 80, 84, 86, 91, 94, 98, 101, 105, 109, 114, 118, 122, 127, 132, 137, 142, 148, 153, 159};
static const int16_t tms_k[10][32] = { { -501, -498, -497, -495, -493, -491, -488, -482, -478, -474, -469, -464, -459, -452, -445, -437, -412, -380, -339, -288, -227, -158, -81, -1, 80, 157, 226, 287, 337, 379, 411, 436 }, { -328, -303, -274, -244, -211, -175, -138, -99, -59, -18, 24, 64, 105, 143, 180, 215, 248, 278, 306, 331, 354, 374, 392, 408, 422, 435, 445, 455, 463, 470, 476, 506 }, { -441, -387, -333, -279, -225, -171, -117, -63, -9, 45, 98, 152, 206, 260, 314, 368 }, { -328, -273, -217, -161, -106, -50, 5, 61, 116, 172, 228, 283, 339, 394, 450, 506 }, { -328, -282, -235, -189, -142, -96, -50, -3, 43, 90, 136, 182, 229, 275, 322, 368 }, { -256, -212, -168, -123, -79, -35, 10, 54, 98, 143, 187, 232, 276, 320, 365, 409 }, { -308, -260, -212, -164, -117, -69, -21, 27, 75, 122, 170, 218, 266, 314, 361, 409 }, { -256, -161, -66, 29, 124, 219, 314, 409 }, { -256, -176, -96, -15, 65, 146, 226, 307 }, { -205, -132, -59, 14, 87, 160, 234, 307 } };
static const int8_t tms_chirp[52] = { 0x00, 0x03, 0x0f, 0x28, 0x4c, 0x6c, 0x71, 0x50, 0x25, 0x26, 0x4c, 0x44, 0x1a, 0x32, 0x3b, 0x13, 0x37, 0x1a, 0x25, 0x1f, 0x1d, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 };
typedef struct { int32_t en, pi, k[10], ten, tpi, tk[10], u[11], x[10]; uint32_t rng; int pc, n, ip; bool inh, talk, oldz, oldv; int last, cur; uint32_t step, frac; uint8_t in[13]; } tms_t;
static inline int32_t tms_mul(int32_t a, int32_t b) { while (a > 511) a -= 1024; while (a < -512) a += 1024; while (b > 16383) b -= 32768; while (b < -16384) b += 32768; return (a * b) >> 9; }
static inline void tms_clock(tms_t *t, uint32_t clk, uint32_t rate) { t->step = (uint32_t)(((uint64_t)(clk / 80) << 16) / rate); }
static inline void tms_reset(tms_t *t) { const uint32_t s = t->step; __builtin_memset(t, 0, sizeof *t); t->step = s; t->rng = 0x1fff; }
/* in: energy, pitch, k1..k10 as indexes; in[12] 1 talks */
static inline void tms_frame(tms_t *t)
{
	const bool z = t->in[0] == 0 || !t->in[12], v = t->in[1] != 0; t->en = t->ten; t->pi = t->tpi; for (int i = 0; i < 10; i++) t->k[i] = t->tk[i];
	t->ten = z ? 0 : tms_energy[t->in[0] & 15]; t->tpi = z ? t->tpi : tms_pitch[t->in[1] & 63]; for (int i = 0; i < 10; i++) t->tk[i] = z || (!v && i > 3) ? 0 : tms_k[i][t->in[2 + i] & 31];
	t->inh = (t->oldv && !v) || (!t->oldv && v) || (t->oldz && !z); if (z) t->inh = false; else t->oldv = v; t->oldz = z; t->n = 0; t->ip = 1; t->talk = t->in[12];
}
static inline int tms_sample(tms_t *t)
{
	static const uint8_t sh[8] = {0, 3, 3, 3, 2, 2, 1, 1};
	if (t->ip && ++t->n >= 25) { t->n = 0; if (!t->inh && t->ip < 8) { const int s = sh[t->ip & 7]; t->en += (t->ten - t->en) >> s; t->pi += (t->tpi - t->pi) >> s; for (int i = 0; i < 10; i++) t->k[i] += (t->tk[i] - t->k[i]) >> s; } if (++t->ip == 8) { t->ip = 0; t->en = t->ten; t->pi = t->tpi; for (int i = 0; i < 10; i++) t->k[i] = t->tk[i]; } }
	int ex; if (t->oldv) { ex = tms_chirp[t->pc > 51 ? 51 : t->pc]; } else ex = t->rng & 1 ? -64 : 64;
	for (int i = 0; i < 20; i++) { const uint32_t r = t->rng; t->rng = (r << 1) | (((r >> 12) ^ (r >> 3) ^ (r >> 2) ^ r) & 1); }
	if (++t->pc >= t->pi) t->pc = 0;
	int32_t *u = t->u, *x = t->x; u[10] = tms_mul(t->en, ex << 6); for (int i = 9; i >= 0; i--) u[i] = u[i + 1] - tms_mul(t->k[i], x[i]);
	for (int i = 9; i > 0; i--) x[i] = x[i - 1] + tms_mul(t->k[i - 1], u[i - 1]);
	x[0] = u[0]; int o = u[0]; while (o > 16383) o -= 32768; while (o < -16384) o += 32768; if (o > 2047) o = 2047; if (o < -2048) o = -2048; return o << 4;
}
static inline int tms_out(tms_t *t) { t->frac += t->step; while (t->frac >= 65536) { t->frac -= 65536; t->last = t->cur; t->cur = tms_sample(t); } return t->last + (int)(((int64_t)(t->cur - t->last) * t->frac) >> 16); }
