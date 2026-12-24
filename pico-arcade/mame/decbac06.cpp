// license:BSD-3-Clause
// copyright-holders:Bryan McPhail, David Haywood
/*
 Deco BAC06 tilemap generator:

 this a direct relative of the later chip implemented in deco16ic.cpp
 we could implement this as either an 8-bit or a 16-bit chip, for now
 I'm using the 16-bit implementation from dec0.cpp

 used by:

 actfancr.cpp
 dec0.cpp
 dec8.cpp (oscar, cobracom, ghostb)
 madmotor.cpp
 stadhero.cpp
 pcktgal.cpp
 thedeep.cpp

 Notes (from dec0.cpp)

 All games contain three BAC06 background generator chips, usual (software)
configuration is 2 chips of 16*16 tiles, 1 of 8*8.

 Playfield control registers:
   bank 0:
   0:
        bit 0 (0x1) set = 8*8 tiles, else 16*16 tiles
        Bit 1 (0x2) set = row major tile layout, else column major*
        bit 2 (0x4) set enables rowscroll
        bit 3 (0x8) set enables colscroll
        bit 7 (0x80) set in playfield 1 is reverse screen (set via dip-switch)
        bit 7 (0x80) in other playfields unknown
   2: unknown (00 in bg, 03 in fg+text - maybe controls pf transparency?)
   4: unknown (always 00) [Used to access 2nd bank of tiles in Stadium Hero)
   6: playfield shape: 00 = 4x1, 01 = 2x2, 02 = 1x4 (low 4 bits only)

   bank 1:
   0: horizontal scroll
   2: vertical scroll
   4: colscroll shifter (low 4 bits, top 4 bits do nothing)
   6: rowscroll shifter (low 4 bits, top 4 bits do nothing)

   Row & column scroll can be applied simultaneously or by themselves.
   The shift register controls the granularity of the scroll offsets
   (more details given later).

   * Bandit is the only game known to use column major tile layout, when in this
   mode X scrolling is also inverted, and tile character data is flipped on X.

Playfield priority (Bad Dudes, etc):
    In the bottommost playfield, pens 8-15 can have priority over the next playfield.
    In that next playfield, pens 8-15 can have priority over sprites.

Bit 0:  Playfield inversion
Bit 1:  Enable playfield mixing (for palettes 8-15 only)
Bit 2:  Enable playfield/sprite mixing (for palettes 8-15 only)

Priority word (Midres):
    Bit 0 set = Playfield 3 drawn over Playfield 2
            ~ = Playfield 2 drawn over Playfield 3
    Bit 1 set = Sprites are drawn inbetween playfields
            ~ = Sprites are on top of playfields
    Bit 2
    Bit 3 set = ...

    Note that priority mixing is handled outside of the BAC-06 chip.

*/

#include "emu.h"
#include "decbac06.h"

#include <algorithm>

DEFINE_DEVICE_TYPE(DECO_BAC06, deco_bac06_device, "deco_bac06", "DECO BAC06 Tilemap")

deco_bac06_device::deco_bac06_device(const machine_config &mconfig, const char *tag, device_t *owner, u32 clock)
	: device_t(mconfig, DECO_BAC06, tag, owner, clock)
	, m_pf_data(nullptr)
	, m_pf_rowscroll(nullptr)
	, m_pf_colscroll(nullptr)
	, m_tile_region_8(0)
	, m_tile_region_16(0)
	, m_supports_8x8(true)
	, m_supports_16x16(true)
	, m_supports_rc_scroll(true)
	, m_rambank(0)
	, m_gfxregion8x8(0)
	, m_gfxregion16x16(0)
	, m_wide(0)
	, m_gfxdecode(*this, finder_base::DUMMY_TAG)
	, m_tile_cb(*this)
	, m_thedeep_kludge(0)
{
	std::fill(std::begin(m_pf_control_0), std::end(m_pf_control_0), 0);
	std::fill(std::begin(m_pf_control_1), std::end(m_pf_control_1), 0);
}

void deco_bac06_device::device_start()
{
	m_tile_cb.resolve();

	m_pf_data = make_unique_clear<u16[]>(0x4000 / 2); // 0x2000 is the maximum needed, some games / chip setups map less and mirror - stadium hero banks this to 0x4000?!
	m_pf_rowscroll = make_unique_clear<u16[]>(0x2000 / 2);
	m_pf_colscroll = make_unique_clear<u16[]>(0x2000 / 2);

	create_tilemaps(m_gfxregion8x8, m_gfxregion16x16);

	m_rambank = 0;
	m_flip_screen = false;

	save_pointer(NAME(m_pf_data), 0x4000 / 2);
	save_pointer(NAME(m_pf_rowscroll), 0x2000 / 2);
	save_pointer(NAME(m_pf_colscroll), 0x2000 / 2);
	save_item(NAME(m_pf_control_0));
	save_item(NAME(m_pf_control_1));
	save_item(NAME(m_rambank));
	save_item(NAME(m_flip_screen));
}

void deco_bac06_device::device_reset()
{
}

void deco_bac06_device::set_flip_screen(bool flip) { m_flip_screen = flip; }

void deco_bac06_device::create_tilemaps(int region8x8, int region16x16)
{
	m_tile_region_8 = region8x8; m_tile_region_16 = region16x16; if (m_wide > 2) m_wide = 2;
	set_transmask(0, 1, ~0u); set_transmask(1, 1, ~0u);
}
void deco_bac06_device::set_transmask(int group, u32 fgmask, u32 bgmask) { m_mask[group & 1][0] = fgmask; m_mask[group & 1][1] = bgmask; }

typedef u32 __attribute__((aligned(1), may_alias)) u32_2;
/* The playfield, straight from its RAM: runs of a tile's row at a time.
 * is8: its tiles are 8x8; dim: 4x1, 2x2 or 1x4 screens. */
void MM_HOTF(deco_bac06_device::custom_tilemap_draw)(bitmap_ind16 &bitmap, bitmap_ind8 &primap, const rectangle &clip0, bool is8, int dim, u32 flags, u8 pri, u8 pmask)
{
	rectangle cliprect = clip0; cliprect &= bitmap.m_win; gfx_element &g = *m_gfxdecode->gfx(is8 ? m_tile_region_8 : m_tile_region_16);
	const u16 *const c0 = m_pf_control_0, *const c1 = m_pf_control_1, *const rows = m_pf_rowscroll.get(), *const cols = m_pf_colscroll.get(), *const vram = m_pf_data.get() + ((m_rambank & 1) ? 0x1000 : 0);
	const u32 scrollx = (c0[0] & 2) ? c1[0] : u32(-c1[0] - 0x100), scrolly = c1[1]; const bool rs = m_supports_rc_scroll && (c0[0] & 4), cs = m_supports_rc_scroll && (c0[0] & 8);
	const int w = is8 ? (dim == 0 ? 1024 : dim == 1 ? 512 : 256) : (dim == 0 ? 1024 : dim == 1 ? 512 : 256) << m_wide, h = dim == 0 ? 256 : dim == 1 ? 512 : 1024;
	const int sh = is8 ? 3 : 4, tw = 1 << sh, cshift = 3 + (c1[2] & 15), cmask = 0x3f >> (c1[2] & 15), rshift = c1[3] & 15, rmask = 0x1ff >> rshift; const bool major = !(c0[0] & 2), flipx = is8 ? major : bool(((c0[0] >> 1) & 1) ^ m_thedeep_kludge) == false;
	const bool opaque = flags & TILEMAP_DRAW_OPAQUE; if (!(flags & (TILEMAP_DRAW_LAYER0 | TILEMAP_DRAW_LAYER1))) flags |= TILEMAP_DRAW_LAYER0;
	u32 tms[2]; for (int k = 0; k < 2; k++) tms[k] = opaque ? 0 : ((flags & TILEMAP_DRAW_LAYER0) ? m_mask[k][0] : ~0u) & ((flags & TILEMAP_DRAW_LAYER1) ? m_mask[k][1] : ~0u);
	const u32 pen0 = g.m_palbase + g.m_colorbase, total = g.m_total; const bool cb = !m_tile_cb.isnull(); const u32 *const data = g.m_data; const int words = int(g.m_words), wpr = g.m_wpr; const u32 *const usage = g.m_usage;
	const bool mark = pri || pmask != 0xff; /* else the priorities stay as they are */
	int src_y = (m_flip_screen ? h - 256 - int(scrolly) : int(scrolly)) + cliprect.min_y;
	for (int y = cliprect.min_y; y <= cliprect.max_y; y++, src_y++)
	{
		u16 *d = &bitmap.pix(y, cliprect.min_x); u8 *q = &primap.pix(y, cliprect.min_x);
		int src_x = int(scrollx) + (rs ? rows[(src_y >> rshift) & rmask] : 0); if (m_flip_screen) src_x = w - 256 - src_x; src_x += cliprect.min_x;
		for (int n = cliprect.width(); n > 0;)
		{
			int k = tw - (src_x & (tw - 1)); int sy = src_y;
			if (cs) { const int m = 8 - (src_x & 7); if (m < k) k = m; sy += cols[(src_x >> cshift) & cmask]; }
			if (k > n) k = n; int px = src_x & (w - 1), py = sy & (h - 1); int step = 1; if (m_flip_screen) { px = w - 1 - px; py = h - 1 - py; step = -1; }
			const int col = px >> sh, row = py >> sh; u32 at;
			if (is8) at = dim == 0 ? (col & 0x1f) + ((row & 0x1f) << 5) + ((col & 0x60) << 5) : dim == 1 ? (col & 0x1f) + ((row & 0x1f) << 5) + ((row & 0x20) << 5) + ((col & 0x20) << 6) : (col & 0x1f) + ((row & 0x7f) << 5);
			else if (dim == 0) { if (major) { const int cm = (w >> 4) - 1; at = (row & 0xf) + ((cm - (col & cm)) << 4); } else at = (col & 0xf) + ((row & 0xf) << 4) + ((col & 0x1f0) << 4); }
			else at = dim == 1 ? (col & 0xf) + ((row & 0x1f) << 4) + ((col & 0xf0) << 5) : (col & 0xf) + ((row & 0x3f) << 4) + ((col & 0x70) << 6);
			const u32 t = vram[at]; u32 code = t & 0xfff; u32 colour = t >> 12; if (code >= total) code %= total; const u32 tm = tms[cb ? (colour >> 3) & 1 : 0]; if (cb) colour &= m_cmask;
			src_x += k; n -= k;
			if (!(usage[code] & ~tm)) { d += k; q += k; continue; }
			const bool solid = !(usage[code] & tm);
			const u32 *r = data + code * words + (py & (tw - 1)) * wpr; const u32 base = pen0 + (colour << 4); int fx = px & (tw - 1); if (flipx) { fx = tw - 1 - fx; step = -step; }
			if (step > 0)
			{
				while (k > 0)
				{
					int m = 8 - (fx & 7); if (m > k) m = k; u32 v = r[fx >> 3] >> ((fx & 7) * 4); fx += m; k -= m;
					if (v == 0 && (tm & 1)) { d += m; q += m; continue; }
					if (m == 8 && solid)
					{
						u32_2 *o = reinterpret_cast<u32_2 *>(d); const u32 b2 = base * 0x10001; o[0] = b2 + ((v & 15) | ((v & 0xf0) << 12)); v >>= 8; o[1] = b2 + ((v & 15) | ((v & 0xf0) << 12)); v >>= 8; o[2] = b2 + ((v & 15) | ((v & 0xf0) << 12)); v >>= 8; o[3] = b2 + ((v & 15) | ((v >> 4) << 16)); d += 8;
						if (mark) { if (pmask == 0) { reinterpret_cast<u32_2 *>(q)[0] = reinterpret_cast<u32_2 *>(q)[1] = pri * 0x01010101u; } else for (int i = 0; i < 8; i++) q[i] = u8((q[i] & pmask) | pri); } q += 8; continue;
					}
					if (!mark) { do { const u32 p = v & 15; if (!((tm >> p) & 1)) *d = u16(base + p); d++; v >>= 4; } while (--m); continue; }
					do { const u32 p = v & 15; if (!((tm >> p) & 1)) { *d = u16(base + p); *q = u8((*q & pmask) | pri); } d++; q++; v >>= 4; } while (--m);
				}
			}
			else for (; k > 0; k--, fx--, d++, q++) { const u32 p = (r[fx >> 3] >> ((fx & 7) * 4)) & 15; if (!((tm >> p) & 1)) { *d = u16(base + p); *q = u8((*q & pmask) | pri); } }
		}
	}
}

void deco_bac06_device::deco_bac06_pf_draw(screen_device &screen,bitmap_ind16 &bitmap,const rectangle &cliprect,u32 flags, u8 pri, u8 primask)
{
	int dim = m_pf_control_0[3] & 0x3;
	if (dim == 3) dim = 1; // 3 is invalid / the same as 1?
	const bool is8 = (m_pf_control_0[0] & 1) ? m_supports_8x8 : !m_supports_16x16;
	custom_tilemap_draw(bitmap, screen.priority(), cliprect, is8, dim, flags, pri, primask);
}

void deco_bac06_device::pf_control_0_w(offs_t offset, u16 data, u16 mem_mask)
{
	offset &= 3;

	COMBINE_DATA(&m_pf_control_0[offset]);

	if (offset == 2) m_rambank = m_pf_control_0[offset] & 1;
}

u16 deco_bac06_device::pf_control_1_r(offs_t offset)
{
	offset &= 7;
	return m_pf_control_1[offset];
}

void deco_bac06_device::pf_control_1_w(offs_t offset, u16 data, u16 mem_mask)
{
	offset &= 7;
	COMBINE_DATA(&m_pf_control_1[offset]);
}

void deco_bac06_device::pf_data_w(offs_t offset, u16 data, u16 mem_mask)
{
	if (m_rambank & 1) offset += 0x1000;

	COMBINE_DATA(&m_pf_data[offset]);
}

u16 deco_bac06_device::pf_data_r(offs_t offset)
{
	if (m_rambank & 1) offset += 0x1000;

	return m_pf_data[offset];
}

void deco_bac06_device::pf_data_8bit_w(offs_t offset, u8 data)
{
	if (offset & 1)
		pf_data_w(offset / 2, data, 0x00ff);
	else
		pf_data_w(offset / 2, data << 8, 0xff00);
}

u8 deco_bac06_device::pf_data_8bit_r(offs_t offset)
{
	if (offset & 1) /* MSB */
		return pf_data_r(offset / 2);
	else
		return pf_data_r(offset / 2)>>8;
}

void deco_bac06_device::pf_rowscroll_w(offs_t offset, u16 data, u16 mem_mask)
{
	COMBINE_DATA(&m_pf_rowscroll[offset]);
}

void deco_bac06_device::pf_colscroll_w(offs_t offset, u16 data, u16 mem_mask)
{
	COMBINE_DATA(&m_pf_colscroll[offset]);
}

u16 deco_bac06_device::pf_rowscroll_r(offs_t offset)
{
	return m_pf_rowscroll[offset];
}

u16 deco_bac06_device::pf_colscroll_r(offs_t offset)
{
	return m_pf_colscroll[offset];
}

/* used by dec8.cpp */
void deco_bac06_device::pf_control0_8bit_w(offs_t offset, u8 data)
{
	if (offset & 1)
		pf_control_0_w(offset / 2, data, 0x00ff); // oscar (mirrors?)
	else
		pf_control_0_w(offset / 2, data, 0x00ff);
}

/* used by dec8.cpp */
u8 deco_bac06_device::pf_control1_8bit_r(offs_t offset)
{
	if (offset & 1)
		return pf_control_1_r(offset / 2);
	else
		return pf_control_1_r(offset / 2)>>8;
}

/* used by dec8.cpp */
void deco_bac06_device::pf_control1_8bit_w(offs_t offset, u8 data)
{
	if (offset<4) // these registers are 16-bit?
	{
		if (offset & 1)
			pf_control_1_w(offset / 2, data, 0x00ff);
		else
			pf_control_1_w(offset / 2, data << 8, 0xff00);
	}
	else // these registers are 8-bit and mirror? (triothep vs actfancr)
	{
		if (offset & 1)
			pf_control_1_w(offset / 2, data, 0x00ff);
		else
			pf_control_1_w(offset / 2, data, 0x00ff);
	}
}

u8 deco_bac06_device::pf_rowscroll_8bit_r(offs_t offset)
{
	if (offset & 1)
		return pf_rowscroll_r(offset / 2);
	else
		return pf_rowscroll_r(offset / 2)>>8;
}


void deco_bac06_device::pf_rowscroll_8bit_w(offs_t offset, u8 data)
{
	if (offset & 1)
		pf_rowscroll_w(offset / 2, data, 0x00ff);
	else
		pf_rowscroll_w(offset / 2, data << 8, 0xff00);
}

u8 deco_bac06_device::pf_rowscroll_8bit_swap_r(offs_t offset)
{
	if (offset & 1)
		return pf_rowscroll_r(offset / 2)>>8;
	else
		return pf_rowscroll_r(offset / 2);
}

void deco_bac06_device::pf_rowscroll_8bit_swap_w(offs_t offset, u8 data)
{
	if (offset & 1)
		pf_rowscroll_w(offset / 2, data << 8, 0xff00);
	else
		pf_rowscroll_w(offset / 2, data, 0x00ff);
}

// used by thedeep
u8 deco_bac06_device::pf_colscroll_8bit_swap_r(offs_t offset)
{
	if (offset & 1)
		return pf_colscroll_r(offset / 2)>>8;
	else
		return pf_colscroll_r(offset / 2);
}

void deco_bac06_device::pf_colscroll_8bit_swap_w(offs_t offset, u8 data)
{
	if (offset & 1)
		pf_colscroll_w(offset / 2, data << 8, 0xff00);
	else
		pf_colscroll_w(offset / 2, data, 0x00ff);
}

/* used by hippodrm */
void deco_bac06_device::pf_control0_8bit_packed_w(offs_t offset, u8 data)
{
	if (offset & 1)
		pf_control_0_w(offset / 2, data << 8, 0xff00);
	else
		pf_control_0_w(offset / 2, data, 0x00ff);
}

/* used by hippodrm */
void deco_bac06_device::pf_control1_8bit_swap_w(offs_t offset, u8 data)
{
	pf_control1_8bit_w(offset ^ 1, data);
}

/* used by hippodrm */
u8 deco_bac06_device::pf_data_8bit_swap_r(offs_t offset)
{
	return pf_data_8bit_r(offset ^ 1);
}

/* used by hippodrm */
void deco_bac06_device::pf_data_8bit_swap_w(offs_t offset, u8 data)
{
	pf_data_8bit_w(offset ^ 1, data);
}
