// license:BSD-3-Clause
// copyright-holders:Aaron Giles
/* System 16's picture, a line at a time; see segas16.h */
#include "emu.h"
#include "i8255.h"
#include "segas16.h"
#include "video/resnet.h"
#include <algorithm>

static void tables();
void segas16_state::video_start()
{
	tables();
	static const int normal[6] = {3900, 2000, 1000, 1000/2, 1000/4, 0}, effect[6] = {3900, 2000, 1000, 1000/2, 1000/4, 470}; double wn[6], we[6];
	compute_resistor_weights(0, 255, -1.0, 6, normal, wn, 0, 0, 0, nullptr, nullptr, 0, 0, 0, nullptr, nullptr, 0, 0); compute_resistor_weights(0, 255, -1.0, 6, effect, we, 0, 0, 0, nullptr, nullptr, 0, 0, 0, nullptr, nullptr, 0, 0);
	for (int v = 0; v < 32; v++) { const int a = v & 1, b = (v >> 1) & 1, c = (v >> 2) & 1, d = (v >> 3) & 1, e = v >> 4; m_norm[v] = u8(combine_weights(wn, a, b, c, d, e, 0)); m_dark[v] = u8(combine_weights(we, a, b, c, d, e, 0)); m_light[v] = u8(combine_weights(we, a, b, c, d, e, 1)); }
	m_r.bank[0] = 0; m_r.bank[1] = 1; m_screen->raster(m_r); static u32 line16[320 * 16 / 2]; m_sline = reinterpret_cast<u16 *>(line16); memory_region *r = memregion("sprites"); m_srom = reinterpret_cast<const u16 *>(r->base()); m_sbanks = int(r->bytes() / (m_isa ? 0x10000 : 0x20000));
}

/* two pixels of a tile at a time: their colours side by side, and which of them are seen */
static u32 s_two[0x78]; static u16 s_seen[0x78];
static void tables() { for (u32 i = 0; i < 0x78; i++) { const u32 a = i & 7, b = (i >> 4) & 7; s_two[i] = a | (b << 16); s_seen[i] = u16((a ? 0xff : 0) | (b ? 0xff00 : 0)); } }
struct mm_unal32 { u32 v; } __attribute__((packed)); struct mm_unal16 { u16 v; } __attribute__((packed));
#define PUT32(p) reinterpret_cast<mm_unal32 *>(p)->v
#define PUT16(p) reinterpret_cast<mm_unal16 *>(p)->v

/* one line of a scrolling layer: 0 the front one, 1 the one at the back, which also gives the ground */
void MM_HOTF(segas16_state::layer)(int which, int y, int x0, int x1, u16 *d, u8 *p)
{
	const u16 *tx = &m_textram[0], *tr = &m_tileram[0]; const gfx_element &g = *m_gfxdecode->gfx(0); const int back = which; const u32 total = g.m_total;
	u32 xs, ys, pages; const u16 *col = nullptr; int colx = 0;
	if (m_isa)
	{
		pages = tx[0xe9e / 2 - which]; pages = ((pages >> 4) & 0x0707) | ((pages << 4) & 0x7070);
		xs = (m_r.rowscroll ? tx[0xf80 / 2 + (y >> 3) * 2 + which] : tx[0xff8 / 2 + which]) & 0x1ff; ys = tx[0xf24 / 2 + which] & 0xff; xs = 0xc8 - xs; if (m_r.colscroll) col = tx + 0xf30 / 2 + which;
	}
	else
	{
		const u16 row = tx[0xf80 / 2 + 0x20 * which + (y >> 3)]; const int k = row & 0x8000 ? which + 2 : which; xs = m_r.x[k]; ys = m_r.y[k]; pages = m_r.pages[k];
		if (k == which) { if (xs & 0x8000) xs = row; if (ys & 0x8000) { col = tx + 0xf16 / 2 + 0x20 * which; colx = 8; } } xs = 0xc0 - xs;
	}
	const u8 pri[2] = {u8(back ? 1 : 2), u8(back ? 2 : 4)};
	const u32 *gd = g.m_data; const u32 gw = g.m_words, gr = g.m_wpr; const u32 bk0 = m_isa ? 0 : u32(m_r.bank[0]) << 12, bk1 = m_isa ? 0 : u32(m_r.bank[1]) << 12; const int bsh = m_isa || m_alt ? 5 : 6; const bool isa = m_isa;
	const u16 *half[2] = {nullptr, nullptr}; u32 line = 0; if (!col) { const u32 sy = (ys + y) & 0x1ff; for (int h = 0; h < 2; h++) half[h] = tr + (((pages >> ((h << 2) + ((sy >> 8) << 3))) & 15) << 11) + ((sy & 0xf8) << 3); line = (sy & 7) * gr; }
	for (int x = x0; x <= x1;)
	{
		const u32 sx = (xs + x) & 0x3ff; int n = 8 - int(sx & 7); if (col) { const int c = 16 - ((x + colx) & 15); n = std::min(n, c); ys = isa ? col[(x >> 4) * 2] & 0xff : col[(x + 8) >> 4]; const u32 sy = (ys + y) & 0x1ff, h = sx >> 9; half[h] = tr + (((pages >> ((h << 2) + ((sy >> 8) << 3))) & 15) << 11) + ((sy & 0xf8) << 3); line = (sy & 7) * gr; } n = std::min(n, x1 + 1 - x);
		const u32 t = half[sx >> 9][(sx & 0x1ff) >> 3]; u32 code; u8 pr; const u32 base = ((t >> bsh) & 0x7f) << 3;
		if (isa) { code = ((t >> 1) & 0x1000) | (t & 0xfff); pr = pri[(t >> 12) & 1]; } else { code = (t & 0x1000 ? bk1 : bk0) | (t & 0xfff); pr = pri[t >> 15]; }
		if (code >= total) code %= total; u32 w = (gd[code * gw + line] & 0x77777777) >> ((sx & 7) * 4);
		if (n == 8)
		{
			const u32 b2 = base * 0x10001, p2 = pr * 0x101;
			if (back) { u32 k = w & 0xff; PUT32(d) = b2 + s_two[k]; PUT16(p) = u16(p2 & s_seen[k]); k = (w >> 8) & 0xff; PUT32(d + 2) = b2 + s_two[k]; PUT16(p + 2) = u16(p2 & s_seen[k]); k = (w >> 16) & 0xff; PUT32(d + 4) = b2 + s_two[k]; PUT16(p + 4) = u16(p2 & s_seen[k]); k = w >> 24; PUT32(d + 6) = b2 + s_two[k]; PUT16(p + 6) = u16(p2 & s_seen[k]); }
			else if (w) { u16 *dd = d; u8 *pp = p; do { const u32 k = w & 0xff; if (k) { const u32 m = s_seen[k]; if (m == 0xffff) { PUT32(dd) = b2 + s_two[k]; PUT16(pp) = u16(PUT16(pp) | p2); } else if (m & 1) { dd[0] = u16(base + k); pp[0] |= pr; } else { dd[1] = u16(base + (k >> 4)); pp[1] |= pr; } } dd += 2; pp += 2; } while (w >>= 8); }
		}
		else if (back) for (int i = 0; i < n; i++, w >>= 4) { const u32 v = w & 7; d[i] = u16(base + v); p[i] = v ? pr : 0; }
		else if (w) for (int i = 0; i < n; i++, w >>= 4) if (const u32 v = w & 7) { d[i] = u16(base + v); p[i] |= pr; }
		x += n; d += n; p += n;
	}
}
void MM_HOTF(segas16_state::text)(int y, int x0, int x1, u16 *d, u8 *p)
{
	const u16 *t = &m_textram[(y >> 3) * 64 + 24]; const gfx_element &g = *m_gfxdecode->gfx(0); const u32 total = g.m_total;
	d -= x0 & 7; p -= x0 & 7; /* the strips are of whole tiles */ for (int x = x0 >> 3; x <= x1 >> 3; x++, d += 8, p += 8)
	{
		const u32 v = t[x]; u32 code, base; int c; if (m_isa) { code = v & 0xff; base = (v >> 8) & 7; c = (v >> 11) & 1; } else { code = (u32(m_r.bank[0]) << 12) + (m_alt ? v & 0xff : v & 0x1ff); base = (m_alt ? v >> 8 : v >> 9) & 7; c = int(v >> 15); }
		if (code >= total) code %= total; u32 w = g.m_data[code * g.m_words + (y & 7) * g.m_wpr]; if (!w) continue; base <<= 3; const u8 pr = c ? 8 : 4;
		for (int i = 0; w; i++, w >>= 4) if (const u32 q = w & 15) { d[i] = u16(base + q); p[i] |= pr; }
	}
}
/* the sprites of lines y0 to y1, into m_sline; between which columns each line has some */
static s16 s_lo[256], s_hi[256]; /* a turned game is drawn in strips of all its lines */
static inline void mark(int l, int a, int b, int w) { if (a < 0) a = 0; if (b > w) b = w; if (a < s_lo[l]) s_lo[l] = s16(a); if (b > s_hi[l]) s_hi[l] = s16(b); }
#define SEEN(v) (unsigned((v) - 1) < 14)
void MM_HOTF(segas16_state::sprites_a)(int y0, int y1, int cx, int cw)
{
	for (const u16 *s = &m_spriteram[0], *e = s + 0x400; s < e; s += 8)
	{
		int bottom = s[0] >> 8; if (bottom > 0xf0) break; int top = s[0] & 0xff; const int bk = m_sbank[(s[4] >> 4) & 7]; if (top >= bottom || bk == 255) continue; const int pitch = s16(s[2]); const u16 cp = u16(((s[4] & 0x3f00) >> 4) | ((s[4] & 3) << 10));
		top++, bottom++; /* its lines are one below */ const int a = std::max(top, y0), b = std::min(bottom - 1, y1); if (a > b) continue; const u16 *rom = m_srom + 0x8000 * (m_sbanks ? bk % m_sbanks : bk); u16 adr = u16(s[3] + pitch * (a - top)); const int x0 = int(s[1] & 0x1ff) - 0xbd - cx; if (x0 >= cw) continue;
		for (int y = a; y <= b; y++)
		{
			adr = u16(adr + pitch); u16 *d = m_sline + cw * (y - y0); u16 q = adr; const bool fl = adr & 0x8000; if (!fl) q--; else q++; int xe = x0;
			for (int x = x0, n = 0; n < 128 && x < cw; n++)
			{
				const u32 w = rom[(fl ? --q : ++q) & 0x7fff]; int v = 0; if (x >= 0 && x <= cw - 4) { if (fl) { v = w & 15; if (SEEN(v)) d[x] = u16(cp | v); v = (w >> 4) & 15; if (SEEN(v)) d[x + 1] = u16(cp | v); v = (w >> 8) & 15; if (SEEN(v)) d[x + 2] = u16(cp | v); v = w >> 12; if (SEEN(v)) d[x + 3] = u16(cp | v); } else { v = w >> 12; if (SEEN(v)) d[x] = u16(cp | v); v = (w >> 8) & 15; if (SEEN(v)) d[x + 1] = u16(cp | v); v = (w >> 4) & 15; if (SEEN(v)) d[x + 2] = u16(cp | v); v = w & 15; if (SEEN(v)) d[x + 3] = u16(cp | v); } }
				else if (x > -4 && x < cw) for (int k = 0; k < 4; k++) { v = fl ? (w >> (k * 4)) & 15 : (w >> (12 - k * 4)) & 15; if (v && v != 15 && unsigned(x + k) < unsigned(cw)) d[x + k] = u16(cp | v); } else v = fl ? int(w >> 12) : int(w & 15);
				x += 4; if (v == 15 || x >= cw) { xe = x; break; } xe = x;
			}
			mark(y - y0, x0, xe, cw);
		}
	}
}
void MM_HOTF(segas16_state::sprites_b)(int y0, int y1, int cx, int cw)
{
	for (const u16 *s = &m_spriteram[0], *e = s + 0x400; s < e; s += 8)
	{
		if (s[2] & 0x8000) break; const int bottom = s[0] >> 8, top = s[0] & 0xff, bk = m_sbank[(s[4] >> 8) & 15]; if ((s[2] & 0x4000) || top >= bottom || bk == 255) continue; const int a = std::max(top, y0), b = std::min(bottom - 1, y1); if (a > b) continue;
		const int pitch = s8(s[2] & 0xff), vz = (s[5] >> 5) & 31, hz = s[5] & 31, x0 = int(s[1] & 0x1ff) - 0xb8 - cx; const bool fl = s[2] & 0x100; const u16 cp = u16(((s[4] & 0xff) << 4) | (((s[1] >> 9) & 15) << 12)); const u16 *rom = m_srom + 0x10000 * (m_sbanks ? bk % m_sbanks : bk);
		if (x0 >= cw) continue; int acc = vz * (a - top); u16 adr = u16(s[3] + pitch * (a - top + (acc >> 5))); acc &= 31;
		for (int y = a; y <= b; y++)
		{
			adr = u16(adr + pitch); acc += vz; if (acc & 32) { adr = u16(adr + pitch); acc &= 31; } u16 *d = m_sline + cw * (y - y0); u16 q = adr; if (!fl) q--; else q++; int xe = x0;
			if (!hz)
				for (int x = x0, n = 0; n < 128 && x < cw; n++)
				{
					const u32 w = rom[fl ? --q : ++q]; int v; if (!w) v = 0; else if (x >= 0 && x <= cw - 4) { if (fl) { v = w & 15; if (SEEN(v)) d[x] = u16(cp | v); v = (w >> 4) & 15; if (SEEN(v)) d[x + 1] = u16(cp | v); v = (w >> 8) & 15; if (SEEN(v)) d[x + 2] = u16(cp | v); v = w >> 12; if (SEEN(v)) d[x + 3] = u16(cp | v); } else { v = w >> 12; if (SEEN(v)) d[x] = u16(cp | v); v = (w >> 8) & 15; if (SEEN(v)) d[x + 1] = u16(cp | v); v = (w >> 4) & 15; if (SEEN(v)) d[x + 2] = u16(cp | v); v = w & 15; if (SEEN(v)) d[x + 3] = u16(cp | v); } }
					else if (x > -4 && x < cw) { v = 0; for (int k = 0; k < 4; k++) { v = fl ? (w >> (k * 4)) & 15 : (w >> (12 - k * 4)) & 15; if (v && v != 15 && unsigned(x + k) < unsigned(cw)) d[x + k] = u16(cp | v); } } else v = fl ? int(w >> 12) : int(w & 15);
					x += 4; xe = x; if (v == 15) break;
				}
			else
				for (int x = x0, xa = 4 * hz, n = 0; n < 512 && x < cw && ((x0 - x) & 0x1ff) != 1; n++)
				{
					const u32 w = rom[fl ? --q : ++q]; int v = 0; for (int k = 0; k < 4; k++) { v = fl ? (w >> (k * 4)) & 15 : (w >> (12 - k * 4)) & 15; xa = (xa & 63) + hz; if (xa < 64) { if (v && v != 15 && unsigned(x) < unsigned(cw)) d[x] = u16(cp | v); x++; } }
					xe = x; if (v == 15) break;
				}
			mark(y - y0, x0, xe, cw);
		}
	}
}
u32 MM_HOTF(segas16_state::screen_update)(screen_device &, bitmap_ind16 &bitmap, const rectangle &cliprect)
{
	if (!m_r.enable) { bitmap.fill(m_palette->black_pen(), cliprect); return 0; }
	const int y0 = cliprect.min_y, y1 = cliprect.max_y, x0 = cliprect.min_x, x1 = cliprect.max_x, w = x1 + 1 - x0; memset(m_sline, 0, u32(w * (y1 - y0 + 1) * 2)); for (int i = 0; i <= y1 - y0; i++) { s_lo[i] = 0x7fff; s_hi[i] = 0; } if (m_isa) sprites_a(y0, y1, x0, w); else sprites_b(y0, y1, x0, w);
	u32 pb[80]; u8 *p = reinterpret_cast<u8 *>(pb);
	for (int y = y0; y <= y1; y++)
	{
		u16 *d = &bitmap.pix(y, x0); layer(1, y, x0, x1, d, p); layer(0, y, x0, x1, d, p); text(y, x0, x1, d, p); const u32 *q = reinterpret_cast<const u32 *>(m_sline + w * (y - y0));
		for (int x = s_lo[y - y0] & ~1, xe = s_hi[y - y0]; x < xe; x += 2) if (const u32 two = q[x >> 1]) for (int i = 0; i < 2; i++) if (const u32 s = u16(two >> (16 * i))) if ((1 << ((s >> 10) & 3)) > p[x + i]) { if ((s & 0x3f0) == 0x3f0) d[x + i] = u16(d[x + i] + 2048); else d[x + i] = u16(0x400 | (s & 0x3ff)); }
	}
	return 0;
}
