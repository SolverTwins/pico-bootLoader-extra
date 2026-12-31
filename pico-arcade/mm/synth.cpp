#include <math.h>
/*
 * Playing the sound chips. The machine (core0) only lists the writes, each a
 * word: the output sample it comes at (10 bits), the chip (4), a register (10)
 * and the value (8). mm_sound_frame() plays a frame's list, on whichever core.
 */
#include "emu.h"
#include "synth.h"
#include "mm_internal.h"
extern "C" {
#include "ym2203.h"
#include "ym2151.h"
#include "ym_ssg.h"
#include "oki6295.h"
#include "vlm5030.h"
#include "upd7759.h"
#include "k007232.h"
#include "emu8950.h"
}
#include "gr_port.h"
#include "pokey.h"
#include "votrax.h"
#include "tms5220.h"
#include "nesapu.h"
/* The chips that none of the program's games has (tools/programs.py): their code is left out, for its SRAM */
#ifndef MM_WITHOUT
#define MM_WITHOUT 0
#endif
#define MM_NOT(k) if (((unsigned long long)MM_WITHOUT >> k) & 1) break;

int mm_rate = 44100;
#define FRAME_N 735
#define CHUNK 64
struct sn_t { u32 fb, t1, t2; int vol[4], per[4], cnt[4]; u8 out[4]; u16 reg[8]; u8 last; u32 rng, step, phase; int voltab[16]; bool neg; };
struct opn_t { ym2203_t c; int32_t prev, cur; u8 half; };
struct x1_t { u8 r[0x80]; u32 so[16], eo[16], step, acc; int l, rr; };
struct wsg_t { struct { u32 pos, f; u8 vol, wave, r[3]; } v[8]; u32 k; bool on; };
/* YM2610: two halves of FM, SSG, six ADPCM-A and one ADPCM-B */
struct opnb_t { ym2203_t a, b; int32_t pl, pr, cl, cr; u8 half, pan[6], mask, tl, bpan, blev, bctl; u16 breg[8];
	struct { u32 at, end; int acc, idx; u16 start, stop; u8 lev, cur; bool nib, on; } s[6]; u32 astep, apos; int ab, abr;
	bool bon, bnib; u32 baddr, bend, bpos, bstep; int bacc, bprev, bst; u8 bcur; };
/* the ADPCM-B part of the Y8950 */
struct adb_t { u8 r[32]; bool on; u32 addr, end, pos; int acc, prev, st, nib; u8 cur; };
struct opl_t { OPL *c; u32 step, pos; int32_t prev, cur; u32 rate; adb_t *a; };
struct msm_t { int signal, step; };
struct cus_t { u8 ram[0x140]; struct { u64 pos; u32 step, freq; u8 noise, nstate; u32 nseed, ncount; int nhold; } v[8]; u32 ratio; bool on; };
struct drum_t { u8 last; float bd, bdp, sd, sdp, hh, hhk; u32 rng; float lp; };
struct x63_t { struct { const u8 *base; u32 pos; int vol, sil, cur; bool on; } v[2]; u32 step, acc; u8 sel[2]; };
struct pcm_slot_t { const s16 *p; u32 n, step; bool loop; }; static pcm_slot_t s_pcm[16];
struct pcm_t { struct { pcm_slot_t s; u32 pos, frac; } v[4]; };
void syn_pcm_slot(int k, const int16_t *p, uint32_t n, uint32_t rate, bool loop) { s_pcm[k & 15] = {p, n, u32((u64(rate) << 16) / u32(mm_rate)), loop}; }
struct scc_t { struct { u32 pos; u16 freq; u8 vol; bool key; s8 w[32]; } v[5]; u32 step; };
struct k53_t { struct { u32 pos, start, acc; u16 len, pitch; s32 out; int pl, pr; u8 vol, pan; bool on, loop, ad, rev; } v[4]; u32 step; u8 key, mode; };
/* MSM5232: eight organ voices of four feet, their envelopes on capacitors */
struct org_t { struct { u32 ph, step; float eg, ar, dr, rr; s8 sect; u8 n, arm, noise, pitch; } v[8]; u8 en[2]; int vol[2]; u32 rng, ncnt, nstep; u8 nclk; float clk; };
struct chip_t { u8 kind; u32 clock; int gl[8], gr[8]; /* Q12 */ void *p; int32_t level; const u8 *rom; u32 len; int opt; int32_t dcx, dcy; const u8 *rom2; u32 len2; };
static chip_t s_c[15]; static int s_n; static bool s_on = true; static int32_t s_acc[FRAME_N * 2 + 8];

static u32 s_ev[MM_MAX_EVENTS]; static int s_nev; static u32 s_dropped; static double s_t2s;
uint32_t mm_dropped_events(void) { return s_dropped; }
void syn_begin(void) { s_n = 0; syn_lowpass(0); s_nev = 0; s_on = true; }
void syn_frame_begin(void) { s_nev = 0; s_t2s = double(FRAME_N) / double(g_machine->m_screen->m_refresh_ps); if (g_machine->m_mute) s_ev[s_nev++] = (15u << 18) | (0x3ffu << 8); }
void MM_HOTF(syn_put)(int chip, u32 reg, u32 data)
{
	if (chip < 0) return;
	int t = int(float(g_machine->time().ps - g_machine->m_frame_start) * float(s_t2s)); if (t < 0) t = 0; if (t > FRAME_N - 1) t = FRAME_N - 1;
	const u32 at = (u32(t) << 4) | u32(chip), e = (at << 18) | ((reg & 0x3ff) << 8) | (data & 0xff);
	if (s_nev && s_ev[s_nev - 1] >> 18 == at && s_c[chip].kind == SYN_DAC) { s_ev[s_nev - 1] = e; return; } /* only the last level within a sample is heard */
	if (s_nev >= MM_MAX_EVENTS) { s_dropped++; return; }
	s_ev[s_nev++] = e;
}
int mm_take_events(const uint32_t **e) { *e = s_ev; return s_nev; }

static void chip_reset(chip_t &c);
void syn_rom(int k, const uint8_t *r, uint32_t n) { if (k >= 0) { s_c[k].rom = r; s_c[k].len = n; } }
void syn_rom2(int k, const uint8_t *r, uint32_t n) { if (k >= 0) { s_c[k].rom2 = r; s_c[k].len2 = n; } }
void syn_gain(int k, int o, float l, float r) { if (k >= 0 && o < 8) { s_c[k].gl[o] = int(l * 4096 + 0.5f); s_c[k].gr[o] = int(r * 4096 + 0.5f); } }
int syn_add(int kind, uint32_t clock, const float *gl, const float *gr, const uint8_t *rom, uint32_t len, int opt)
{
	if (s_n >= 15) return -1;
	chip_t &c = s_c[s_n]; memset(&c, 0, sizeof c); c.kind = u8(kind); c.clock = clock; c.rom = rom; c.len = len; c.opt = opt; for (int i = 0; i < 4; i++) syn_gain(s_n, i, gl[i], gr[i]);
	switch (kind)
	{
	case SYN_OPN: { opn_t *p = static_cast<opn_t *>(mm_alloc(sizeof(opn_t), MM_HOT)); c.p = p; ym2203_init(&p->c, clock, mm_rate / 2, mm_rate); break; }
	case SYN_NES: MM_NOT(SYN_NES) { nes_t *p = static_cast<nes_t *>(mm_alloc(sizeof(nes_t), MM_HOT)); memset(p, 0, sizeof *p); c.p = p; p->rom = rom; p->clk = clock; p->rate = u32(mm_rate); nes_reset(p); break; }
	case SYN_TMS5220: MM_NOT(SYN_TMS5220) { tms_t *p = static_cast<tms_t *>(mm_alloc(sizeof(tms_t), MM_HOT)); memset(p, 0, sizeof *p); c.p = p; tms_clock(p, clock, u32(mm_rate)); tms_reset(p); break; }
	case SYN_VOTRAX: MM_NOT(SYN_VOTRAX) { votrax_t *p = static_cast<votrax_t *>(mm_alloc(sizeof(votrax_t), MM_HOT)); memset(p, 0, sizeof *p); c.p = p; p->rom = rom; votrax_clock(p, clock, u32(mm_rate)); votrax_reset(p); break; }
	case SYN_X1: MM_NOT(SYN_X1) { x1_t *p = static_cast<x1_t *>(mm_alloc(sizeof(x1_t), MM_HOT)); c.p = p; p->step = u32((u64(clock / 512) << 16) / u32(mm_rate)); break; }
	case SYN_POKEY: MM_NOT(SYN_POKEY) { c.p = mm_alloc(sizeof(pokey_t) + 8, MM_HOT); pokey_init(); c.opt = int((u64(clock) << 12) / u32(mm_rate)); break; }
	case SYN_WSG: MM_NOT(SYN_WSG) { wsg_t *p = static_cast<wsg_t *>(mm_alloc(sizeof(wsg_t), MM_HOT)); c.p = p; p->k = u32((u64(clock) << 20) / u32(mm_rate)); break; }
	case SYN_OPNB: MM_NOT(SYN_OPNB) { opnb_t *p = static_cast<opnb_t *>(mm_alloc(sizeof(opnb_t), MM_HOT)); c.p = p; ym2610_half_init(&p->a, clock, mm_rate / 2, mm_rate); ym2610_half_init(&p->b, clock, mm_rate / 2, mm_rate); p->mask = opt ? 7 : 6; p->astep = u32((u64(clock) << 16) / (432u * u32(mm_rate))); p->bstep = u32((u64(clock) << 16) / (144u * u32(mm_rate))); break; }
	case SYN_OPM: MM_NOT(SYN_OPM) c.p = mm_alloc(sizeof(ym2151_t), MM_HOT); ym2151_init(static_cast<ym2151_t *>(c.p), clock, mm_rate); break;
	case SYN_OPL: MM_NOT(SYN_OPL) { opl_t *p = static_cast<opl_t *>(mm_alloc(sizeof(opl_t), MM_HOT)); c.p = p; p->rate = clock / 72; p->a = nullptr; if (opt) { p->a = static_cast<adb_t *>(mm_alloc(sizeof(adb_t), MM_HOT)); memset(p->a, 0, sizeof(adb_t)); } p->c = OPL_new(clock, p->rate); p->step = u32((u64(p->rate) << 16) / u32(mm_rate)); break; }
	case SYN_SSG: c.p = mm_alloc(sizeof(ym_ssg_t), MM_HOT); ym_ssg_set_clock(static_cast<ym_ssg_t *>(c.p), clock, mm_rate); break;
	case SYN_SN:
	{ sn_t *s = static_cast<sn_t *>(mm_alloc(sizeof(sn_t), MM_HOT)); c.p = s; const bool a = opt; s->fb = a ? 0x10000 : 0x4000; s->t1 = a ? 4 : 1; s->t2 = a ? 8 : 2; s->neg = !a; double v = 32767.0 / 4; for (int i = 0; i < 15; i++, v /= 1.258925412) s->voltab[i] = int(v); s->step = u32((u64(clock) << 16) / 16 / u32(mm_rate)); break; }
	case SYN_MSM: c.p = mm_alloc(sizeof(msm_t), MM_HOT); break;
	case SYN_OKI: MM_NOT(SYN_OKI) c.p = mm_alloc(sizeof(oki6295_t), MM_HOT); oki6295_init(static_cast<oki6295_t *>(c.p), rom, len, clock, opt, mm_rate); break;
	case SYN_VLM: MM_NOT(SYN_VLM) c.p = mm_alloc(sizeof(vlm5030_t), MM_HOT); vlm5030_init(static_cast<vlm5030_t *>(c.p), rom, len, clock, mm_rate); break;
	case SYN_UPD: MM_NOT(SYN_UPD) c.p = mm_alloc(sizeof(upd7759_t), MM_HOT); upd7759_init(static_cast<upd7759_t *>(c.p), rom, len, clock, u32(mm_rate)); break;
	case SYN_K007232: MM_NOT(SYN_K007232) c.p = mm_alloc(sizeof(k007232_t), MM_HOT); k007232_init(static_cast<k007232_t *>(c.p), rom, len, clock, u32(mm_rate)); break;
	case SYN_K053260: MM_NOT(SYN_K053260) { k53_t *p = static_cast<k53_t *>(mm_alloc(sizeof(k53_t), MM_HOT)); c.p = p; p->step = u32((u64(clock) << 8) / u32(mm_rate)); break; }
	case SYN_SCC: MM_NOT(SYN_SCC) { scc_t *p = static_cast<scc_t *>(mm_alloc(sizeof(scc_t), MM_HOT)); c.p = p; p->step = u32((u64(clock) << 6) / u32(mm_rate)); break; }
	case SYN_CUS30: MM_NOT(SYN_CUS30) { cus_t *p = static_cast<cus_t *>(mm_alloc(sizeof(cus_t), MM_HOT)); c.p = p; p->ratio = u32((192000ull << 16) / u32(mm_rate)); break; }
	case SYN_DRUMS: MM_NOT(SYN_DRUMS) c.p = mm_alloc(sizeof(drum_t), MM_HOT); static_cast<drum_t *>(c.p)->rng = 1; break;
	case SYN_5232: MM_NOT(SYN_5232) { org_t *p = static_cast<org_t *>(mm_alloc(sizeof(org_t), MM_HOT)); c.p = p; p->clk = float(clock); break; }
	case SYN_PCM: c.p = mm_alloc(sizeof(pcm_t), MM_HOT); memset(c.p, 0, sizeof(pcm_t)); break;
	case SYN_63701X: MM_NOT(SYN_63701X) { x63_t *p = static_cast<x63_t *>(mm_alloc(sizeof(x63_t), MM_HOT)); c.p = p; p->step = u32((u64(clock / 1000) << 16) / u32(mm_rate)); break; }
	}
	chip_reset(c); return s_n++;
}
static float org_rate(const org_t *p, float r, int i) { const int duty = 1 << ((i & 4) ? (i & ~2) : i); return p->clk / 2119040.0f / (float(duty) * r * 1e-6f * float(mm_rate)); }
static const u16 org_n[12] = {478, 451, 426, 402, 379, 358, 338, 319, 301, 284, 268, 253};
static void org_w(org_t *p, u32 r, u8 d)
{
	if (r < 8)
	{
		auto &v = p->v[r]; if (!(d & 0x80)) { v.sect = v.arm ? 1 : 2; return; }
		v.sect = 0; if (d >= 0xd8) { v.noise = 1; return; } v.noise = 0; d &= 0x7f; if (v.pitch == d) return; v.pitch = d;
		int per, n; if (!d) { per = 506; n = 7; } else if (d == 0x57) { per = 13; n = 7; } else { const int k = d > 0x54 ? 0x53 : d - 1; per = org_n[k % 12]; n = 7 - k / 12; }
		v.n = u8(n); v.step = u32(p->clk / float(per) * 2 / float(mm_rate) * 65536 + 0.5f); return;
	}
	const int g = r & 1; 
	if (r < 10) for (int i = 0; i < 4; i++) p->v[g * 4 + i].ar = org_rate(p, 870, d & 7);
	else if (r < 12) for (int i = 0; i < 4; i++) p->v[g * 4 + i].dr = org_rate(p, d & 8 ? 101000 : 17400, d & 7);
	else if (r < 14) { for (int i = 0; i < 4; i++) { auto &v = p->v[g * 4 + i]; if ((d & 0x10) && v.sect == 1) v.sect = 0; v.arm = d & 0x10; } p->en[g] = d & 15; }
	else if (r >= 0x20) p->vol[g] = d;
}
static void chip_reset(chip_t &c)
{
	c.level = 0;
	switch (c.kind)
	{
	case SYN_OPN: { opn_t *p = static_cast<opn_t *>(c.p); ym2203_reset(&p->c); p->prev = p->cur = 0; break; }
	case SYN_NES: MM_NOT(SYN_NES) nes_reset(static_cast<nes_t *>(c.p)); break;
	case SYN_TMS5220: MM_NOT(SYN_TMS5220) tms_reset(static_cast<tms_t *>(c.p)); break;
	case SYN_VOTRAX: MM_NOT(SYN_VOTRAX) votrax_reset(static_cast<votrax_t *>(c.p)); break;
	case SYN_X1: MM_NOT(SYN_X1) { x1_t *p = static_cast<x1_t *>(c.p); memset(p->r, 0, sizeof p->r); break; }
	case SYN_POKEY: MM_NOT(SYN_POKEY) pokey_reset(static_cast<pokey_t *>(c.p)); c.level = 0; break;
	case SYN_WSG: MM_NOT(SYN_WSG) { wsg_t *p = static_cast<wsg_t *>(c.p); memset(p->v, 0, sizeof p->v); p->on = true; break; }
	case SYN_OPNB: MM_NOT(SYN_OPNB) { opnb_t *p = static_cast<opnb_t *>(c.p); ym2203_reset(&p->a); ym2203_reset(&p->b); p->pl = p->pr = p->cl = p->cr = 0; for (u8 &x : p->pan) x = 3; for (auto &v : p->s) { v.on = false; v.lev = 0; v.start = v.stop = 0; } p->tl = 0; p->bon = false; p->bpan = p->blev = p->bctl = 0; memset(p->breg, 0, sizeof p->breg); break; }
	case SYN_OPM: MM_NOT(SYN_OPM) ym2151_reset(static_cast<ym2151_t *>(c.p)); break; case SYN_OPL: MM_NOT(SYN_OPL) OPL_reset(static_cast<opl_t *>(c.p)->c); break; case SYN_SSG: ym_ssg_reset(static_cast<ym_ssg_t *>(c.p)); break;
	case SYN_SN: { sn_t *s = static_cast<sn_t *>(c.p); for (int i = 0; i < 4; i++) { s->vol[i] = 0; s->per[i] = i == 3 ? 0 : 0x400; s->cnt[i] = 0; s->out[i] = 0; } memset(s->reg, 0, sizeof s->reg); s->last = 0; s->rng = s->fb; s->out[3] = u8(s->rng & 1); break; }
	case SYN_MSM: { msm_t *m = static_cast<msm_t *>(c.p); m->signal = -2; m->step = 0; break; } case SYN_OKI: MM_NOT(SYN_OKI) oki6295_reset(static_cast<oki6295_t *>(c.p)); break; case SYN_VLM: MM_NOT(SYN_VLM) vlm5030_reset(static_cast<vlm5030_t *>(c.p)); break;
	case SYN_CUS30: MM_NOT(SYN_CUS30) { cus_t *p = static_cast<cus_t *>(c.p); memset(p->ram, 0, sizeof p->ram); memset(p->v, 0, sizeof p->v); for (auto &v : p->v) { v.nstate = 1; v.nseed = 1; } p->on = true; break; }
	case SYN_UPD: MM_NOT(SYN_UPD) upd7759_reset(static_cast<upd7759_t *>(c.p)); break; case SYN_K007232: MM_NOT(SYN_K007232) k007232_reset(static_cast<k007232_t *>(c.p)); break;
	case SYN_K053260: MM_NOT(SYN_K053260) { k53_t *p = static_cast<k53_t *>(c.p); memset(p->v, 0, sizeof p->v); p->key = p->mode = 0; break; } case SYN_SCC: MM_NOT(SYN_SCC) { scc_t *p = static_cast<scc_t *>(c.p); for (auto &v : p->v) { v.pos = 0; v.freq = 0; v.vol = 15; v.key = false; } break; }
	case SYN_5232: MM_NOT(SYN_5232) { org_t *p = static_cast<org_t *>(c.p); const float k = p->clk; memset(p, 0, sizeof *p); p->clk = k; p->vol[0] = p->vol[1] = 255; p->rng = 1; p->nstep = u32(k / 128 / float(mm_rate) * 65536); for (int i = 0; i < 8; i++) { auto &v = p->v[i]; v.sect = -1; v.pitch = 0xff; v.ar = org_rate(p, 870, 0); v.dr = v.rr = org_rate(p, 17400, 0); } break; }
	case SYN_PCM: memset(c.p, 0, sizeof(pcm_t)); break;
	case SYN_63701X: MM_NOT(SYN_63701X) memset(static_cast<x63_t *>(c.p)->v, 0, sizeof static_cast<x63_t *>(c.p)->v); break;
	}
}
void mm_sound_reset(void) { for (int i = 0; i < s_n; i++) chip_reset(s_c[i]); s_on = true; }

static void MM_HOTF(sn_w)(sn_t *c, u8 d)
{
	int r; if (d & 0x80) { r = (d >> 4) & 7; c->last = u8(r); c->reg[r] = u16((c->reg[r] & 0x3f0) | (d & 15)); } else r = c->last;
	const int ch = r >> 1;
	if (r == 6) { if (!(d & 0x80)) c->reg[6] = u16((c->reg[6] & 0x3f0) | (d & 15)); const int n = c->reg[6]; c->per[3] = (n & 3) == 3 ? c->per[2] << 1 : 1 << (5 + (n & 3)); c->rng = c->fb; }
	else if (r & 1) { c->vol[ch] = c->voltab[d & 15]; if (!(d & 0x80)) c->reg[r] = u16((c->reg[r] & 0x3f0) | (d & 15)); }
	else { if (!(d & 0x80)) c->reg[r] = u16((c->reg[r] & 15) | ((d & 0x3f) << 4)); c->per[ch] = c->reg[r] ? c->reg[r] : 0x400; if (r == 4 && (c->reg[6] & 3) == 3) c->per[3] = c->per[2] << 1; }
}
static inline int sn_out(const sn_t *c) { return (c->out[0] ? c->vol[0] : 0) + (c->out[1] ? c->vol[1] : 0) + (c->out[2] ? c->vol[2] : 0) + (c->out[3] ? c->vol[3] : 0); }
static inline int sn_tick(sn_t *c)
{
	for (int i = 0; i < 3; i++) if (--c->cnt[i] <= 0) { c->out[i] ^= 1; c->cnt[i] = c->per[i]; }
	if (--c->cnt[3] <= 0) { const bool a = c->rng & c->t1, b = (c->rng & c->t2) && (c->reg[6] & 4); c->rng >>= 1; if (a != b) c->rng |= c->fb; c->out[3] = u8(c->rng & 1); c->cnt[3] = c->per[3]; }
	return sn_out(c);
}
static const s16 MM_RAM_CONST msm_step[49] = {16, 17, 19, 21, 23, 25, 28, 31, 34, 37, 41, 45, 50, 55, 60, 66, 73, 80, 88, 97, 107, 118, 130, 143, 157, 173, 190, 209, 230, 253, 279, 307, 337, 371, 408, 449, 494, 544, 598, 658, 724, 796, 876, 963, 1060, 1166, 1282, 1411, 1552};
static const s8 MM_RAM_CONST msm_idx[8] = {-1, -1, -1, -1, 2, 4, 6, 8};
static void MM_HOTF(cus_reg)(cus_t *c, int o, u8 d)
{
	if (o < 0x100) { c->ram[o] = d; return; }
	if (o == 0x3ff) { c->on = d; return; }
	o -= 0x100; if (o > 63) return; u8 *r = &c->ram[0x100]; r[o] = d; const int ch = o / 8; auto &v = c->v[ch];
	switch (o & 7) { case 1: case 2: case 3: v.freq = u32((r[ch * 8 + 1] & 15) << 16) | u32(r[ch * 8 + 2] << 8) | r[ch * 8 + 3]; v.step = v.freq; break; case 4: { const int n = (ch + 1) & 7; c->v[n].noise = d >> 7; break; } default: break; }
}
static void k53_w(k53_t *p, u32 r, u8 d)
{
	static const int pan[8][2] = {{0, 0}, {65536, 0}, {59870, 26656}, {53684, 37950}, {46341, 46341}, {37950, 53684}, {26656, 59870}, {0, 65536}};
	auto vol = [](auto &v) { v.pl = v.vol * pan[v.pan][0]; v.pr = v.vol * pan[v.pan][1]; };
	if (r >= 8 && r <= 0x27)
	{
		auto &v = p->v[(r - 8) >> 3];
		switch (r & 7) { case 0: v.pitch = u16((v.pitch & 0xf00) | d); break; case 1: v.pitch = u16((v.pitch & 0xff) | ((d & 15) << 8)); break; case 2: v.len = u16((v.len & 0xff00) | d); break; case 3: v.len = u16((v.len & 0xff) | (d << 8)); break;
		case 4: v.start = (v.start & 0x1fff00) | d; break; case 5: v.start = (v.start & 0x1f00ff) | u32(d << 8); break; case 6: v.start = (v.start & 0xffff) | u32((d & 31) << 16); break; default: v.vol = d & 127; vol(v); }
		return;
	}
	switch (r)
	{
	case 0x28: { const u8 up = d & u8(~p->key); for (int i = 0; i < 4; i++) { auto &v = p->v[i]; v.rev = (d >> (i | 4)) & 1; if ((up >> i) & 1) { v.pos = v.ad ? 1 : 0; v.acc = 0x1000 << 2; v.out = 0; v.on = true; } else if (!((d >> i) & 1)) { v.on = false; v.pos = 0; v.out = 0; } } p->key = d; break; }
	case 0x2a: for (int i = 0; i < 4; i++) { p->v[i].loop = (d >> i) & 1; p->v[i].ad = (d >> (i | 4)) & 1; } break;
	case 0x2c: p->v[0].pan = d & 7; p->v[1].pan = (d >> 3) & 7; vol(p->v[0]); vol(p->v[1]); break; case 0x2d: p->v[2].pan = d & 7; p->v[3].pan = (d >> 3) & 7; vol(p->v[2]); vol(p->v[3]); break;
	case 0x2f: p->mode = d; break;
	}
}
static void MM_HOTF(k53_play)(chip_t &c, k53_t *p, int32_t *l, int32_t *r, int n)
{
	static const s8 tab[16] = {0, 1, 2, 4, 8, 16, 32, 64, -128, -64, -32, -16, -8, -4, -2, -1};
	for (int i = 0; i < n; i++) l[i] = r[i] = 0;
	if (!(p->mode & 2)) return;
	for (auto &v : p->v) if (v.on) for (int i = 0; i < n; i++) /* clocks, 8 bits of fraction */
	{
		v.acc += p->step; const u32 per = u32(0x1000 - v.pitch) << 8;
		while (v.acc >= per)
		{
			v.acc -= per; u32 at = ++v.pos >> (v.ad ? 1 : 0);
			if (at > v.len) { if (v.loop) { v.pos = at = 0; v.out = 0; } else { v.on = false; break; } }
			const u32 a = v.rev ? v.start - at : v.start + at; u8 q = a < c.len ? c.rom[a] : 0;
			if (v.ad) { if (v.pos & 1) q >>= 4; v.out = s8(v.out + tab[q & 15]); } else v.out = s8(q);
		}
		if (!v.on) break;
		l[i] += (v.out * v.pl) >> 15; r[i] += (v.out * v.pr) >> 15;
	}
}
/* as ymfm's */
static void MM_HOTF(opnb_w)(opnb_t *p, u32 r, u8 d)
{
	if (r < 0x100)
	{
		if (r < 0x10) { if (r < 14) ym_ssg_write(&p->a.ssg, u8(r), d); return; }
		if (r < 0x1c)
		{
			switch (r & 15)
			{
			case 0: p->bctl = d; if (d & 0x80) { p->bon = true; p->baddr = u32(p->breg[0]) << 8; p->bend = (u32(p->breg[1]) + 1) << 8; p->bnib = false; p->bpos = 0; p->bacc = p->bprev = 0; p->bst = 127; } else p->bon = false; if (d & 1) p->bon = false; break;
			case 1: p->bpan = u8(((d >> 7) & 1) | ((d >> 5) & 2)); break;
			case 2: p->breg[0] = u16((p->breg[0] & 0xff00) | d); break; case 3: p->breg[0] = u16((p->breg[0] & 0xff) | (d << 8)); break;
			case 4: p->breg[1] = u16((p->breg[1] & 0xff00) | d); p->bend = (u32(p->breg[1]) + 1) << 8; break; case 5: p->breg[1] = u16((p->breg[1] & 0xff) | (d << 8)); p->bend = (u32(p->breg[1]) + 1) << 8; break;
			case 9: p->breg[2] = u16((p->breg[2] & 0xff00) | d); break; case 10: p->breg[2] = u16((p->breg[2] & 0xff) | (d << 8)); break;
			case 11: p->blev = d; break; default: break;
			}
			return;
		}
		if (r < 0x20) return;
		if (r == 0x28) { ym2203_t *y = d & 4 ? &p->b : &p->a; ym2203_write(y, 0, 0x28); ym2203_write(y, 1, u8(d & ~4)); return; }
		if (r >= 0xb4 && r <= 0xb6) { p->pan[r - 0xb4] = u8(((d >> 7) & 1) | ((d >> 5) & 2)); return; }
		if (r >= 0x2d && r <= 0x2f) return;
		ym2203_write(&p->a, 0, u8(r)); ym2203_write(&p->a, 1, d); return;
	}
	r &= 0xff;
	if (r >= 0x30) { if (r >= 0xb4 && r <= 0xb6) { p->pan[3 + r - 0xb4] = u8(((d >> 7) & 1) | ((d >> 5) & 2)); return; } ym2203_write(&p->b, 0, u8(r)); ym2203_write(&p->b, 1, d); return; }
	if (r == 0) { for (int i = 0; i < 6; i++) if ((d >> i) & 1) { auto &v = p->s[i]; v.on = !(d & 0x80); if (v.on) { v.at = u32(v.start) << 8; v.end = (u32(v.stop) + 1) << 8; v.nib = false; v.acc = v.idx = 0; } } return; }
	if (r == 1) { p->tl = d & 63; return; }
	const int c = r & 7; if (c > 5) return; auto &v = p->s[c];
	switch (r & 0x38) { case 8: v.lev = d; break; case 16: v.start = u16((v.start & 0xff00) | d); break; case 24: v.start = u16((v.start & 0xff) | (d << 8)); break; case 32: v.stop = u16((v.stop & 0xff00) | d); break; case 40: v.stop = u16((v.stop & 0xff) | (d << 8)); break; default: break; }
	v.end = (u32(v.stop) + 1) << 8;
}
static void MM_HOTF(opnb_play)(chip_t &c, opnb_t *p, int32_t *L, int32_t *R, int k)
{
	/* FM at half the rate */
	int32_t fl[CHUNK], fr[CHUNK]; const int need = (k + (p->half ? 0 : 1)) / 2; for (int i = 0; i < need; i++) fl[i] = fr[i] = 0;
	if (need) { ym2610_half_render(&p->a, fl, fr, need, p->mask, p->pan); ym2610_half_render(&p->b, fl, fr, need, p->mask, p->pan + 3); }
	int j = 0;
	for (int i = 0; i < k; i++) { if (!p->half) { p->pl = p->cl; p->cl = fl[j]; p->pr = p->cr; p->cr = fr[j++]; L[i] = (p->pl + p->cl) >> 1; R[i] = (p->pr + p->cr) >> 1; } else { L[i] = p->cl; R[i] = p->cr; } p->half ^= 1; }
	/* ADPCM-A */
	static const s8 inc[8] = {-1, -1, -1, -1, 2, 5, 7, 9}; const u32 pos0 = p->apos; u32 pos = pos0;
	for (auto &v : p->s) if (v.on)
	{
		const int att = ((v.lev & 31) ^ 31) + (p->tl ^ 63), mul = 15 - (att & 7), sh = 5 + (att >> 3); const bool hear = att < 63; pos = pos0;
		int out = hear ? ((s16(u16(v.acc << 4)) * mul) >> sh) & ~3 : 0;
		for (int i = 0; i < k; i++)
		{
			pos += p->astep;
			if (pos >= 0x10000)
			{
				pos -= 0x10000; int q;
				if (!v.nib) { if (!((v.at ^ v.end) & 0xfffff)) { v.on = false; break; } v.cur = v.at < c.len ? c.rom[v.at] : 0; v.at++; q = v.cur >> 4; v.nib = true; } else { q = v.cur & 15; v.nib = false; }
				int dl = (2 * (q & 7) + 1) * msm_step[v.idx] / 8; if (q & 8) dl = -dl; v.acc = (v.acc + dl) & 0xfff; v.idx += inc[q & 7]; if (v.idx < 0) v.idx = 0; else if (v.idx > 48) v.idx = 48;
				if (hear) out = ((s16(u16(v.acc << 4)) * mul) >> sh) & ~3;
			}
			if (v.lev & 0x80) L[i] += out;
			if (v.lev & 0x40) R[i] += out;
		}
	}
	p->apos = u32((pos0 + u64(p->astep) * u32(k)) & 0xffff);
	/* ADPCM-B */
	if (p->bon)
	{
		static const u8 sc[8] = {57, 57, 57, 57, 77, 102, 128, 153}; const u32 dn = u32((u64(p->breg[2]) * p->bstep) >> 16);
		for (int i = 0; i < k && p->bon; i++)
		{
			p->bpos += dn;
			while (p->bpos >= 0x10000)
			{
				p->bpos -= 0x10000; if (!p->bnib) p->bcur = p->baddr < c.len2 ? c.rom2[p->baddr] : 0; const int q = p->bnib ? p->bcur & 15 : p->bcur >> 4; p->bnib = !p->bnib;
				if (!p->bnib) { p->baddr++; if (p->baddr == p->bend) { if (p->bctl & 0x10) { p->baddr = u32(p->breg[0]) << 8; p->bacc = p->bprev = 0; p->bst = 127; } else { p->bon = false; p->bacc = p->bprev = 0; break; } } }
				p->bprev = p->bacc; int dl = (2 * (q & 7) + 1) * p->bst / 8; if (q & 8) dl = -dl; p->bacc = std::max(-32768, std::min(32767, p->bacc + dl)); p->bst = std::max(127, std::min(24576, p->bst * sc[q & 7] / 64));
			}
			const int o = ((p->bprev + int((s64(p->bacc - p->bprev) * p->bpos) >> 16)) * p->blev) >> 9; if (p->bpan & 1) L[i] += o; if (p->bpan & 2) R[i] += o;
		}
	}
	for (int i = 0; i < k; i++) { L[i] = std::max(-32768, std::min(32767, int(L[i]))); R[i] = std::max(-32768, std::min(32767, int(R[i]))); }
}
/* at our rate: each voice's step is stretched */
static void MM_HOTF(x1_play)(chip_t &c, x1_t *p, int32_t *L, int32_t *R, int k)
{
	for (int i = 0; i < k; i++) L[i] = R[i] = 0;
	for (int ch = 0; ch < 16; ch++)
	{
		u8 *g = p->r + ch * 8; if (!(g[0] & 1)) continue; const int dv = g[0] >> 7;
		if (!(g[0] & 2))
		{
			const u32 start = u32(g[4]) << 12, end = (0x100u - g[5]) << 12; const int vl = g[1] >> 4, vr = g[1] & 15; u32 f = u32(g[2] >> dv); if (!f) f = 4; const u32 st = (f * p->step) >> 4; /* 16.16 of a sample, by 16 already */ u32 o = p->so[ch];
			for (int i = 0; i < k; i++) { const u32 a = start + (o >> 16); if (a >= end) { g[0] &= 0xfe; break; } const int d = a < c.len ? s8(c.rom[a]) : 0; L[i] += d * vl; R[i] += d * vr; o += st; }
			p->so[ch] = o;
		}
		else
		{
			const u8 *w = c.rom2 + ((u32(g[1]) << 7) + 0x1000 & 0x1fff), *env = c.rom2 + (u32(g[5]) << 7 & 0x1fff); const u32 st = u32((u64(((g[3] << 8) | g[2]) >> dv) * p->step) >> 12), es = u32((u64(g[4]) * p->step) >> 12); u32 o = p->so[ch], e = p->eo[ch]; /* 14 bits below the point */
			for (int i = 0; i < k; i++) { if ((g[0] & 4) && (e >> 14) >= 0x80) { g[0] &= 0xfe; break; } const u8 v = env[(e >> 14) & 127]; const int d = s8(w[(o >> 14) & 127]); L[i] += d * (v >> 4); R[i] += d * (v & 15); o += st; e += es; if (!(g[0] & 4)) e &= 0x1fffff; }
			p->so[ch] = o; p->eo[ch] = e;
		}
	}
	for (int i = 0; i < k; i++) { L[i] = std::max(-32768, std::min(32767, int(L[i]) * 546 >> 8)); R[i] = std::max(-32768, std::min(32767, int(R[i]) * 546 >> 8)); }
}
static void MM_HOTF(chip_write)(chip_t &c, u32 reg, u8 d)
{
	switch (c.kind)
	{
	case SYN_OPN: { ym2203_t *y = &static_cast<opn_t *>(c.p)->c; ym2203_write(y, 0, u8(reg)); ym2203_write(y, 1, d); break; }
	case SYN_OPM: MM_NOT(SYN_OPM) { ym2151_t *y = static_cast<ym2151_t *>(c.p); ym2151_write(y, 0, u8(reg)); ym2151_write(y, 1, d); break; }
	case SYN_OPL: MM_NOT(SYN_OPL)
		if (reg < 0x100) { OPL_writeReg(static_cast<opl_t *>(c.p)->c, reg, d); break; }
		if (adb_t *a = static_cast<opl_t *>(c.p)->a)
		{
			reg &= 31; a->r[reg] = d; if (reg != 7) break; const int sh = (a->r[8] & 3) ? 5 : 2; a->on = false;
			if ((d & 0xa0) == 0xa0 && !(d & 0x41)) { a->on = true; a->addr = u32(a->r[9] | (a->r[10] << 8)) << sh; a->end = ((u32(a->r[11] | (a->r[12] << 8)) + 1) << sh) - 1; a->pos = 0; a->acc = a->prev = 0; a->st = 127; a->nib = 0; }
		}
		break;
	case SYN_SSG: if (reg & 0x100) { static_cast<ym_ssg_t *>(c.p)->cut[reg & 3] = u16(256 - (d > 100 ? 100 : d) * 256 / 100); break; } ym_ssg_write(static_cast<ym_ssg_t *>(c.p), u8(reg), d); break;
	case SYN_SN: sn_w(static_cast<sn_t *>(c.p), d); break;
	case SYN_DAC: if (reg & 0x100) { c.level = s16(u16(((reg & 0xff) << 8) | d)); break; } c.level = ((2 * int(d) - 255) * 32767) / 255; break;
	case SYN_MSM:
	{
		msm_t *m = static_cast<msm_t *>(c.p); if (reg == 1) { m->signal = 0; m->step = 0; c.level = 0; break; }
		const int st = msm_step[m->step]; int v = st / 8; if (d & 1) v += st / 4; if (d & 2) v += st / 2; if (d & 4) v += st; if (d & 8) v = -v;
		m->signal += v; if (m->signal > 2047) m->signal = 2047; if (m->signal < -2048) m->signal = -2048; m->step += msm_idx[d & 7]; if (m->step > 48) m->step = 48; if (m->step < 0) m->step = 0; c.level = m->signal * 8; break;
	}
	case SYN_DRUMS: MM_NOT(SYN_DRUMS) { drum_t *t = static_cast<drum_t *>(c.p); const u8 on = d & u8(~t->last); t->last = d; if (on & 1) { t->bd = 1; t->bdp = 0; } if (on & 2) { t->sd = 1; t->sdp = 0; } if (on & 4) { t->hh = 1; t->hhk = 0.99985f; } if (on & 8) { t->hh = 1; t->hhk = 0.9988f; } break; }
	case SYN_OKI: MM_NOT(SYN_OKI) { oki6295_t *p = static_cast<oki6295_t *>(c.p); if (reg == 0) oki6295_write(p, u8(d)); else { p->bank_lo = u32(reg & 0xff) << 16; p->bank_add = (u32(d) << 16) - p->bank_lo; } break; }
	case SYN_VLM: MM_NOT(SYN_VLM) { vlm5030_t *v = static_cast<vlm5030_t *>(c.p); if (reg == 0) vlm5030_data_w(v, d); else if (reg == 1) vlm5030_rst_w(v, d); else if (reg == 2) vlm5030_st_w(v, d); else { v->pin_vcu = d; } break; }
	case SYN_UPD: MM_NOT(SYN_UPD) { upd7759_t *u = static_cast<upd7759_t *>(c.p); if (reg == 0) upd7759_port_w(u, d); else if (reg == 1) upd7759_start_w(u, d); else if (reg == 2) upd7759_reset_w(u, d); else { u->rom = c.rom + ((u32(d) << 17) & (c.len - 1)); } break; }
	case SYN_K007232: MM_NOT(SYN_K007232)
	{
		k007232_t *k = static_cast<k007232_t *>(c.p); if (reg < 14) k007232_write(k, int(reg), d); else if (reg == 0x10) k007232_set_bank(k, d & 15, d >> 4);
		else if (reg >= 0x20 && reg < 0x24) { const int ch = (reg >> 1) & 1; if (reg & 1) k->ch[ch].vol[1] = d; else k->ch[ch].vol[0] = d; } break;
	}
	case SYN_NES: MM_NOT(SYN_NES) nes_write(static_cast<nes_t *>(c.p), int(reg), u8(d)); break;
	case SYN_TMS5220: MM_NOT(SYN_TMS5220) { tms_t *p = static_cast<tms_t *>(c.p); if (reg < 12) p->in[reg] = d; else if (reg == 12) { p->in[12] = d; tms_frame(p); } else tms_clock(p, u32(d) * 5000, u32(mm_rate)); break; }
	case SYN_VOTRAX: MM_NOT(SYN_VOTRAX) { votrax_t *p = static_cast<votrax_t *>(c.p); if (reg == 0) votrax_phone(p, d & 63); else if (reg == 1) p->inflection = d & 3; else votrax_clock(p, u32(d) * 5500 + 950000 - 0xa0 * 5500, u32(mm_rate)); break; } /* its clock as a level: Gottlieb's */
	case SYN_X1: MM_NOT(SYN_X1) { x1_t *p = static_cast<x1_t *>(c.p); reg &= 0x7f; if (!(reg & 7) && !(p->r[reg] & 1) && (d & 1)) p->so[reg >> 3] = p->eo[reg >> 3] = 0; p->r[reg] = d; break; }
	case SYN_POKEY: MM_NOT(SYN_POKEY) pokey_w(static_cast<pokey_t *>(c.p), int(reg), d); break;
	case SYN_WSG: MM_NOT(SYN_WSG)
	{
		wsg_t *p = static_cast<wsg_t *>(c.p); if (reg == 0x3ff) { p->on = d; break; } auto &v = p->v[(reg >> 3) & 7];
		switch (reg & 7) { case 2: v.pos = (v.pos & 0x7ffffff) | (u32(d & 31) << 27); break; case 3: v.vol = d & 15; break; case 6: v.wave = (d >> 4) & 7; [[fallthrough]]; case 4: case 5: v.r[(reg & 7) - 4] = d; v.f = v.r[0] | u32(v.r[1] << 8) | (u32(v.r[2] & 15) << 16); break; }
		break;
	}
	case SYN_OPNB: MM_NOT(SYN_OPNB) opnb_w(static_cast<opnb_t *>(c.p), reg, d); break;
	case SYN_K053260: MM_NOT(SYN_K053260) k53_w(static_cast<k53_t *>(c.p), reg, d); break;
	case SYN_SCC: MM_NOT(SYN_SCC)
	{
		scc_t *p = static_cast<scc_t *>(c.p); if (reg < 0x100) { if (reg < 0xa0) p->v[reg >> 5].w[reg & 31] = s8(d); break; }
		if (reg < 0x110) { auto &v = p->v[(reg & 15) >> 1]; if (reg & 1) v.freq = u16((v.freq & 0xff) | ((d & 15) << 8)); else v.freq = u16((v.freq & 0xf00) | d); } else if (reg < 0x118) p->v[reg & 7].vol = d & 15; else if (reg == 0x118) for (int i = 0; i < 5; i++) p->v[i].key = (d >> i) & 1;
		break;
	}
	case SYN_5232: MM_NOT(SYN_5232) org_w(static_cast<org_t *>(c.p), reg, d); break;
	case SYN_CUS30: MM_NOT(SYN_CUS30) cus_reg(static_cast<cus_t *>(c.p), int(reg), d); break;
	case SYN_PCM: { auto &v = static_cast<pcm_t *>(c.p)->v[reg & 3]; if (d == 255) v.s.p = nullptr; else { v.s = s_pcm[d & 15]; v.pos = v.frac = 0; } break; }
	case SYN_63701X: MM_NOT(SYN_63701X)
	{
		x63_t *x = static_cast<x63_t *>(c.p); const int ch = (reg >> 1) & 1; if (reg & 1) { x->sel[ch] = d; break; }
		if (x->sel[ch] & 31) { static const s16 vt[4] = {26, 84, 200, 258}; const u32 b = 0x10000u * (x->sel[ch] >> 5); if (b >= c.len) break; const u8 *r = c.rom + b; const u32 o = 2u * ((x->sel[ch] & 31) - 1); auto &v = x->v[ch]; v.base = r; v.pos = u32(r[o] << 8) + r[o + 1]; v.vol = vt[d >> 6]; v.sil = 0; v.cur = 0; v.on = true; }
		break;
	}
	}
}
static inline void mixin(int32_t *a, const int32_t *m, int n, int gl, int gr) { for (int i = 0; i < n; i++, a += 2) { a[0] += (m[i] * gl) >> 12; a[1] += (m[i] * gr) >> 12; } }
static void MM_HOTF(chip_play)(chip_t &c, int32_t *a, int n)
{
	int32_t b[CHUNK];
	while (n > 0)
	{
		const int k = n < CHUNK ? n : CHUNK; int gl = c.gl[0], gr = c.gr[0];
		switch (c.kind)
		{
		case SYN_OPN:
		{
			opn_t *p = static_cast<opn_t *>(c.p); const int gs = (c.gl[0] + c.gl[1] + c.gl[2]) / 3, gsr = (c.gr[0] + c.gr[1] + c.gr[2]) / 3; s16 s[CHUNK]; for (int i = 0; i < k; i++) s[i] = 0;
			const int top = gs > gsr ? gs : gsr; ym2203_render_ssg(&p->c, s, k, std::min(top * 8, 32767)); /* the louder side's gain, the other from it */
			const int rl = top ? gs * 256 / top : 0, rr = top ? gsr * 256 / top : 0; for (int i = 0; i < k; i++) { a[2 * i] += (s[i] * rl) >> 8; a[2 * i + 1] += (s[i] * rr) >> 8; }
			int32_t f[CHUNK]; const int need = (k + (p->half ? 0 : 1)) / 2; for (int i = 0; i < need; i++) f[i] = 0; if (need) ym2203_render_fm(&p->c, f, need, 256); int j = 0;
			for (int i = 0; i < k; i++) { if (!p->half) { p->prev = p->cur; p->cur = f[j++]; b[i] = (p->prev + p->cur) >> 1; } else b[i] = p->cur; p->half ^= 1; }
			gl = c.gl[3]; gr = c.gr[3]; break;
		}
		case SYN_NES: MM_NOT(SYN_NES) { nes_t *p = static_cast<nes_t *>(c.p); for (int i = 0; i < k; i++) b[i] = nes_out(p); break; }
		case SYN_TMS5220: MM_NOT(SYN_TMS5220) { tms_t *p = static_cast<tms_t *>(c.p); for (int i = 0; i < k; i++) b[i] = tms_out(p); break; }
		case SYN_VOTRAX: MM_NOT(SYN_VOTRAX) { votrax_t *p = static_cast<votrax_t *>(c.p); for (int i = 0; i < k; i++) b[i] = votrax_out(p); break; }
		case SYN_X1: MM_NOT(SYN_X1) { int32_t r[CHUNK]; x1_play(c, static_cast<x1_t *>(c.p), b, r, k); mixin(a, b, k, c.gl[0], c.gr[0]); for (int i = 0; i < k; i++) b[i] = r[i]; gl = c.gl[1]; gr = c.gr[1]; break; }
		case SYN_POKEY: MM_NOT(SYN_POKEY)
			/* so many of its cycles a sample; its four voices of 15 levels, without the steady part */
			for (int i = 0; i < k; i++) { c.level += c.opt; const int n = c.level >> 12; c.level &= 4095; int32_t v = 0; pokey_run(static_cast<pokey_t *>(c.p), n, &v); v = n ? v * 480 / n : 0; const int y = v - c.dcx + ((c.dcy * 1019) >> 10); c.dcx = v; c.dcy = y; b[i] = y; }
			break;
		case SYN_WSG: MM_NOT(SYN_WSG)
		{
			wsg_t *p = static_cast<wsg_t *>(c.p); for (int i = 0; i < k; i++) b[i] = 0; const int lev = 256 / (c.opt ? c.opt : 8);
			for (auto &v : p->v) { const u32 st = u32((u64(v.f) * p->k) >> 8); if (!p->on || !v.vol || (u32(v.wave) + 1) * 32 > c.len) { v.pos += st * u32(k); continue; } const u8 *w = c.rom + v.wave * 32; const int g = v.vol * lev; for (int i = 0; i < k; i++) { b[i] += ((w[v.pos >> 27] & 15) - 8) * g; v.pos += st; } }
			break;
		}
		case SYN_OPNB: MM_NOT(SYN_OPNB)
		{
			opnb_t *p = static_cast<opnb_t *>(c.p); s16 s[CHUNK]; for (int i = 0; i < k; i++) s[i] = 0; ym_ssg_render(&p->a.ssg, s, k, 21845); for (int i = 0; i < k; i++) { a[2 * i] += (s[i] * c.gl[0]) >> 12; a[2 * i + 1] += (s[i] * c.gr[0]) >> 12; }
			int32_t r[CHUNK]; opnb_play(c, p, b, r, k); mixin(a, b, k, c.gl[1], c.gr[1]); for (int i = 0; i < k; i++) b[i] = r[i]; gl = c.gl[2]; gr = c.gr[2]; break;
		}
		case SYN_OPM: MM_NOT(SYN_OPM) { int32_t r[CHUNK]; for (int i = 0; i < k; i++) b[i] = r[i] = 0; ym2151_render(static_cast<ym2151_t *>(c.p), b, r, k); mixin(a, b, k, c.gl[0], c.gr[0]); for (int i = 0; i < k; i++) b[i] = r[i]; gl = c.gl[1]; gr = c.gr[1]; break; }
		case SYN_OPL: MM_NOT(SYN_OPL)
		{
			opl_t *p = static_cast<opl_t *>(c.p); int need = 0; u32 pos = p->pos; for (int i = 0; i < k; i++) { while (pos >= 0x10000) { pos -= 0x10000; need++; } pos += p->step; }
			int32_t ch[2 * CHUNK + 4]; if (need) OPL_calc_buffer_stereo(p->c, ch, u32(need)); int q = 0;
			for (int i = 0; i < k; i++) { while (p->pos >= 0x10000) { p->pos -= 0x10000; p->prev = p->cur; p->cur = s16(ch[q++] & 0xffff); } b[i] = 2 * (p->prev + (((p->cur - p->prev) * int(p->pos >> 4)) >> 12)); p->pos += p->step; }
			if (adb_t *a = p->a) if (a->on)
			{
				static const u8 sc[8] = {57, 57, 57, 57, 77, 102, 128, 153}; const u32 dn = u32((u64(a->r[0x10] | (a->r[0x11] << 8)) * p->step) >> 16); const int lv = a->r[0x12];
				for (int i = 0; i < k && a->on; i++)
				{
					a->pos += dn;
					while (a->pos >= 0x10000)
					{
						a->pos -= 0x10000; if (!a->nib) a->cur = a->addr < c.len ? c.rom[a->addr] : 0; const int v = a->nib ? a->cur & 15 : a->cur >> 4; a->nib ^= 1;
						if (!a->nib) { if (a->addr == a->end) { if (a->r[7] & 0x10) { a->addr = u32(a->r[9] | (a->r[10] << 8)) << ((a->r[8] & 3) ? 5 : 2); a->acc = 0; a->st = 127; } else { a->on = false; a->acc = a->prev = 0; break; } } else a->addr++; }
						a->prev = a->acc; int dl = (2 * (v & 7) + 1) * a->st / 8; if (v & 8) dl = -dl; a->acc = std::max(-32768, std::min(32767, a->acc + dl)); a->st = std::max(127, std::min(24576, a->st * sc[v & 7] / 64));
					}
					b[i] += (a->prev + int((s64(a->acc - a->prev) * a->pos) >> 16)) * lv >> 11;
				}
			}
			break;
		}
		case SYN_SSG: { s16 s[CHUNK]; for (int i = 0; i < k; i++) s[i] = 0; ym_ssg_render(static_cast<ym_ssg_t *>(c.p), s, k, 32767); for (int i = 0; i < k; i++) b[i] = (s[i] * 318) >> 8; if (c.opt) { gl = (c.gl[0] + c.gl[1] + c.gl[2]) / 3; gr = (c.gr[0] + c.gr[1] + c.gr[2]) / 3; } break; }
		case SYN_SN:
		{
			sn_t *s = static_cast<sn_t *>(c.p);
			for (int i = 0; i < k; i++) { s->phase += s->step; int t = int(s->phase >> 16); s->phase &= 0xffff; int v = 0; if (t) { const int m = t; while (t--) v += sn_tick(s); v /= m; } else v = sn_out(s); if (s->neg) v = -v; const int y = v - c.dcx + ((c.dcy * 255) >> 8); c.dcx = v; c.dcy = y; b[i] = y; }
			break;
		}
		case SYN_DAC: for (int i = 0; i < k; i++) { const int v = c.level; const int y = v - c.dcx + ((c.dcy * 1023) >> 10); c.dcx = v; c.dcy = y; b[i] = y; } break;
		case SYN_MSM: for (int i = 0; i < k; i++) b[i] = c.level; break;
		case SYN_DRUMS: MM_NOT(SYN_DRUMS)
		{
			/* two decaying sines (parabolas) and noise */
			drum_t *t = static_cast<drum_t *>(c.p);
			for (int i = 0; i < k; i++)
			{
				float v = 0; if (t->bd > 0.001f || t->sd > 0.001f || t->hh > 0.001f)
				{
					auto wave = [](float p) { p = p * 2 - 1; return 4 * p * (1 - (p < 0 ? -p : p)); };
					t->rng = (t->rng >> 1) ^ (-(t->rng & 1) & 0xa3000000u); const float n = float(int(t->rng & 0xffff) - 32768) / 32768.0f; const float hp = n - t->lp; t->lp += hp * 0.6f;
					t->bdp += 70.0f / 44100; if (t->bdp >= 1) t->bdp -= 1; t->sdp += 220.0f / 44100; if (t->sdp >= 1) t->sdp -= 1;
					v = wave(t->bdp) * t->bd + (wave(t->sdp) * 0.4f + n * 0.4f) * t->sd + hp * 0.35f * t->hh; t->bd *= 0.99965f; t->sd *= 0.9992f; t->hh *= t->hhk;
				}
				b[i] = int(v * 16000);
			}
			break;
		}
		case SYN_OKI: MM_NOT(SYN_OKI) for (int i = 0; i < k; i++) b[i] = 0; oki6295_render(static_cast<oki6295_t *>(c.p), b, k); break;
		case SYN_VLM: MM_NOT(SYN_VLM) for (int i = 0; i < k; i++) b[i] = 0; vlm5030_render(static_cast<vlm5030_t *>(c.p), b, k); for (int i = 0; i < k; i++) b[i] *= 64; break;
		case SYN_UPD: MM_NOT(SYN_UPD) for (int i = 0; i < k; i++) b[i] = 0; upd7759_render(static_cast<upd7759_t *>(c.p), b, k); for (int i = 0; i < k; i++) b[i] *= 128; break;
		case SYN_K007232: MM_NOT(SYN_K007232) { int32_t r[CHUNK]; for (int i = 0; i < k; i++) b[i] = r[i] = 0; k007232_render(static_cast<k007232_t *>(c.p), b, r, k); mixin(a, b, k, c.gl[0], c.gr[0]); for (int i = 0; i < k; i++) b[i] = r[i]; gl = c.gl[1]; gr = c.gr[1]; break; }
		case SYN_K053260: MM_NOT(SYN_K053260) { int32_t r[CHUNK]; k53_play(c, static_cast<k53_t *>(c.p), b, r, k); mixin(a, b, k, c.gl[0], c.gr[0]); for (int i = 0; i < k; i++) b[i] = r[i]; gl = c.gl[1]; gr = c.gr[1]; break; }
		case SYN_SCC: MM_NOT(SYN_SCC)
		{
			scc_t *p = static_cast<scc_t *>(c.p); for (int i = 0; i < k; i++) b[i] = 0;
			for (auto &v : p->v) if (v.freq > 8) { const u32 st = u32((u64(p->step) << 15) / (u32(v.freq) + 1)); const int g = v.key ? v.vol * 2 : 0; if (!g) { v.pos += st * u32(k); continue; } for (int i = 0; i < k; i++) { b[i] += v.w[(v.pos >> 21) & 31] * g; v.pos += st; } }
			break;
		}
		case SYN_CUS30: MM_NOT(SYN_CUS30)
		{
			cus_t *p = static_cast<cus_t *>(c.p); for (int i = 0; i < k; i++) b[i] = 0;
			if (p->on) for (int v = 0; v < 8; v++)
			{
				auto &o = p->v[v]; const u8 *r = &p->ram[0x100 + v * 8]; const int vol = r[0] & 15;
				if (o.noise)
				{
					if (vol && (o.freq & 0xff)) { const u32 delta = (o.freq & 0xff) << 4; const int nd = 0x07 * (vol >> 1);
						for (int i = 0; i < k; i++) { b[i] += (o.nstate ? nd : -nd) * 32; o.nhold += 38400; while (o.nhold >= mm_rate) { o.nhold -= mm_rate; o.ncount += delta; const u32 cnt = o.ncount >> 12; o.ncount &= 0xfff; for (u32 q = 0; q < cnt; q++) { if ((o.nseed + 1) & 2) o.nstate ^= 1; if (o.nseed & 1) o.nseed ^= 0x28000; o.nseed >>= 1; } } } }
				}
				else if (vol && o.freq) { const int w = (r[1] >> 4) * 16; const u64 st = u64(o.step) * p->ratio; for (int i = 0; i < k; i++) { const u32 q = u32(o.pos >> 34) & 31; const u8 z = p->ram[w + (q >> 1)]; b[i] += (((q & 1) ? z & 15 : z >> 4) - 8) * vol * 32; o.pos += st; } }
			}
			break;
		}
		case SYN_5232: MM_NOT(SYN_5232)
		{
			org_t *p = static_cast<org_t *>(c.p); for (int i = 0; i < k; i++) b[i] = 0;
			for (int q = 0; q < 8; q++)
			{
				auto &v = p->v[q]; if (v.sect < 0) continue; const int en = p->en[q >> 2]; const int f8 = v.n > 0 ? v.n - 1 : 0, f4 = v.n > 1 ? v.n - 2 : 0, f2 = v.n > 2 ? v.n - 3 : 0;
				/* the envelope moves once in eight samples */
				for (int i = 0; i < k; i += 8)
				{
					if (v.sect == 0) { v.eg += (32768 - v.eg) * std::min(1.0f, v.ar * 8); if (!v.arm && v.eg >= 26214) v.sect = 1; } else { v.eg -= v.eg * std::min(1.0f, (v.sect == 1 ? v.dr : v.rr) * 8); if (v.eg < 24) { v.eg = 0; v.sect = -1; break; } }
					const int a = (int(v.eg) >> 5) * p->vol[q >> 2] >> 8; const int e = std::min(i + 8, k); if (!en) { v.ph += v.step * 8; continue; }
					
					for (int j = i; j < e; j++)
					{
						v.ph += v.step; int s1 = 0;
						if (v.noise) { const int z = p->nclk + (j >> 3); if (en & 1) s1 += z & 8 ? a : -a; if (en & 2) s1 += z & 4 ? a : -a; if (en & 4) s1 += z & 2 ? a : -a; if (en & 8) s1 += z & 1 ? a : -a; }
						else { const u32 t = v.ph >> 16; if (en & 1) s1 += (t >> v.n) & 1 ? a : -a; if (en & 2) s1 += (t >> f8) & 1 ? a : -a; if (en & 4) s1 += (t >> f4) & 1 ? a : -a; if (en & 8) s1 += (t >> f2) & 1 ? a : -a; }
						b[j] += s1;
					}
				}
			}
			for (int i = 0; i < k; i++) { p->ncnt += p->nstep; while (p->ncnt >= 65536) { p->ncnt -= 65536; const u32 was = p->rng & 0x10000; if (p->rng & 1) p->rng ^= 0x24000; p->rng >>= 1; if ((p->rng & 0x10000) != was) p->nclk++; } }
			break;
		}
		case SYN_PCM:
			memset(b, 0, sizeof(*b) * size_t(k)); for (auto &v : static_cast<pcm_t *>(c.p)->v) if (v.s.p) for (int i = 0; i < k; i++) { b[i] += v.s.p[v.pos]; v.frac += v.s.step; v.pos += v.frac >> 16; v.frac &= 0xffff; if (v.pos >= v.s.n) { if (v.s.loop) v.pos -= v.s.n; else { v.s.p = nullptr; break; } } }
			break;
		case SYN_63701X: MM_NOT(SYN_63701X)
		{
			x63_t *x = static_cast<x63_t *>(c.p);
			for (int i = 0; i < k; i++)
			{
				x->acc += x->step;
				while (x->acc >= 0x10000) { x->acc -= 0x10000; for (auto &v : x->v) if (v.on) { if (v.sil) { v.sil--; v.cur = 0; } else { const int d = v.base[(v.pos++) & 0xffff]; if (d == 0xff) { v.on = false; v.cur = 0; } else if (!d) { v.sil = v.base[(v.pos++) & 0xffff]; v.cur = 0; } else v.cur = v.vol * (d - 0x80); } } }
				b[i] = x->v[0].cur; a[2 * i] += (x->v[1].cur * c.gl[1]) >> 12; a[2 * i + 1] += (x->v[1].cur * c.gr[1]) >> 12;
			}
			break;
		}
		default: for (int i = 0; i < k; i++) b[i] = 0;
		}
		mixin(a, b, k, gl, gr); a += 2 * k; n -= k;
	}
}
/* a low-pass for the boards whose mixer has one (Hz; Butterworth, 2nd order) */
static float s_lb0, s_la1, s_la2, s_lz[2][2]; static bool s_lpf;
void syn_lowpass(float hz)
{
	s_lpf = hz > 0; for (auto &z : s_lz) z[0] = z[1] = 0; if (!s_lpf) return;
	const float k = tanf(3.14159265f * hz / mm_rate), q = 0.70710678f, n = 1 / (1 + k / q + k * k); s_lb0 = k * k * n; s_la1 = 2 * (k * k - 1) * n; s_la2 = (1 - k / q + k * k) * n;
}
int mm_snd_only = -1; /* the host harness: one chip */
void MM_HOTF(mm_sound_frame)(const uint32_t *ev, int ne, int16_t *out, int n)
{
	if (n > FRAME_N) n = FRAME_N;
	for (int i = 0; i < 2 * n; i++) s_acc[i] = 0;
	for (int k = 0; k < s_n; k++)
	{
		chip_t &c = s_c[k]; int pos = 0; if (mm_snd_only >= 0 && mm_snd_only != k) c.gl[0] = c.gl[1] = c.gl[2] = c.gl[3] = c.gr[0] = c.gr[1] = c.gr[2] = c.gr[3] = 0; const bool fine = c.kind == SYN_DAC || c.kind == SYN_MSM || c.kind == SYN_SN;
		for (int e = 0; e < ne; e++)
		{
			const u32 w = ev[e]; if (int((w >> 18) & 15) != k) continue;
			int t = int(w >> 22); if (!fine) t &= ~7; if (t > n) t = n; if (t > pos) { chip_play(c, s_acc + 2 * pos, t - pos); pos = t; }
			chip_write(c, (w >> 8) & 0x3ff, u8(w));
		}
		chip_play(c, s_acc + 2 * pos, n - pos);
	}
	for (int e = 0; e < ne; e++) if (((ev[e] >> 18) & 15) == 15) s_on = ev[e] & 1;
	if (s_lpf) for (int i = 0; i < 2 * n; i++) { auto &z = s_lz[i & 1]; const float x = float(s_acc[i]), y = s_lb0 * x + z[0]; z[0] = 2 * s_lb0 * x - s_la1 * y + z[1]; z[1] = s_lb0 * x - s_la2 * y; s_acc[i] = int(y); }
	for (int i = 0; i < 2 * n; i++) { int v = s_on ? s_acc[i] : 0; if (v > 32767) v = 32767; if (v < -32768) v = -32768; out[i] = s16(v); }
}
