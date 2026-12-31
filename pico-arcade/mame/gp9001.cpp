// license:BSD-3-Clause
// copyright-holders:Quench, David Haywood
#include "emu.h"
#include "gp9001.h"
#include "screen.h"

DEFINE_DEVICE_TYPE(GP9001_VDP, gp9001vdp_device, "gp9001vdp", "GP9001 VDP")

static const gfx_layout layout_8x8 =
{
	8,8,            /* 8x8: a tile of the layers is four of them */
	RGN_FRAC(1,2),
	4,
	{ RGN_FRAC(1,2)+8, RGN_FRAC(1,2), 8, 0 },
	{ STEP8(0,1) },
	{ STEP8(0,8*2) },
	8*8*2
};

gp9001vdp_device::gp9001vdp_device(const machine_config &mconfig, const char *tag, device_t *owner, u32 clock)
	: device_t(mconfig, GP9001_VDP, tag, owner, clock), device_gfx_interface(mconfig, *this), device_video_interface(mconfig, *this), m_vint_out_cb(*this) {}

void gp9001vdp_device::device_start()
{
	m_vint_out_cb.resolve();
	rom_gfx(0, layout_8x8, m_owner->memregion(basetag()), 0x80, 0);
	m_ram = static_cast<u16 *>(mm_alloc(0x2000 * 2, MM_HOT)); memset(m_ram, 0, 0x4000);
	m_buf = static_cast<u16 *>(mm_alloc(0x400 * 2, MM_COLD)); memset(m_buf, 0, 0x800);
	m_list = static_cast<spr *>(mm_alloc(256 * sizeof(spr), MM_HOT));
	m_raise_irq_timer = timer_alloc(FUNC(gp9001vdp_device::raise_irq), this);
}
void gp9001vdp_device::device_reset() { m_voffs = m_scroll_reg = 0; memset(m_l, 0, sizeof m_l); m_n = 0; m_vint_out_cb(0); m_raise_irq_timer->adjust(attotime::never); }

u16 gp9001vdp_device::read(offs_t offset, u16 mem_mask)
{
	switch (offset & 6)
	{
	case 2: { const u32 o = m_voffs++ & 0x1fff; return m_ram[o >= 0x1800 ? 0x1800 | (o & 0x3ff) : o]; }
	case 6: return ((screen().vpos() + 15) % 262) >= 245;
	default: return 0xffff;
	}
}
void gp9001vdp_device::write(offs_t offset, u16 data, u16 mem_mask)
{
	switch (offset & 6)
	{
	case 0: COMBINE_DATA(&m_voffs); break;
	case 2: { const u32 o = m_voffs++ & 0x1fff; COMBINE_DATA(&m_ram[o >= 0x1800 ? 0x1800 | (o & 0x3ff) : o]); break; }
	case 4: if (ACCESSING_BITS_0_7) m_scroll_reg = data & 0x8f; break;
	default: scroll_reg_data_w(data, mem_mask); break;
	}
}
void gp9001vdp_device::scroll_reg_data_w(u16 data, u16 mem_mask)
{
	const int r = m_scroll_reg & 0x7f; if (r == 0x0f) { m_vint_out_cb(0); return; } if (r > 7) return;
	layer &l = m_l[r >> 1]; const u8 bit = 1 << (r & 1); if (m_scroll_reg & 0x80) l.flip |= bit; else l.flip &= ~bit;
	if (r & 1) COMBINE_DATA(&l.y); else COMBINE_DATA(&l.x);
}
int gp9001vdp_device::hsync_r() { const int hpos = screen().hpos(); return (hpos > 325) && (hpos < 380) ? 0 : 1; }
int gp9001vdp_device::vsync_r() { const int vpos = screen().vpos(); return (vpos >= 232) && (vpos <= 245) ? 0 : 1; }
int gp9001vdp_device::fblank_r() { return (hsync_r() == 0 || vsync_r() == 0) ? 0 : 1; }
void gp9001vdp_device::screen_eof()
{
	/* the sprites are seen a picture later */
	list(); memcpy(m_buf, m_ram + 0x1800, 0x800);
	m_raise_irq_timer->adjust(screen().time_until_pos(0xe6));
}
void gp9001vdp_device::raise_irq(s32 param) { m_vint_out_cb(1); }

/* the sprites of a picture, once for all its strips */
void gp9001vdp_device::list()
{
	const u16 *source = m_buf; const layer &sp = m_l[3]; int n = 0, clk = 0; const int clk_max = 432 * 262;
	/* what the registers hold and where the layer begins; MAME adds it as it is written */
	const int scrollx = (sp.x + ((sp.flip & 1) ? -0x17b : -0x1cc)) & 0xffff, scrolly = (sp.y + ((sp.flip & 2) ? -0x108 : -0x1ef)) & 0xffff;
	int old_x = -scrollx & 0x1ff, old_y = -scrolly & 0x1ff;
	for (int offs = 0; offs < 0x400; offs += 4)
	{
		const u16 attrib = source[offs]; if (!(attrib & 0x8000)) continue;
		int sx, sy;
		if (!(attrib & 0x4000)) { sx = ((source[offs + 2] >> 7) - scrollx) & 0x1ff; sy = ((source[offs + 3] >> 7) - scrolly) & 0x1ff; }
		else { sx = (old_x + (source[offs + 2] >> 7)) & 0x1ff; sy = (old_y + (source[offs + 3] >> 7)) & 0x1ff; }
		old_x = sx; old_y = sy;
		int flipx = BIT(attrib, 12), flipy = BIT(attrib, 13);
		if (flipx) { sx -= 7; if (sx >= 0x1c0) sx -= 0x200; } else if (sx >= 0x180) sx -= 0x200;
		if (flipy) { sy -= 7; if (sy >= 0x1c0) sy -= 0x200; } else if (sy >= 0x180) sy -= 0x200;
		if (sp.flip & 1) { sx = 320 - sx; flipx ^= 1; }
		if (sp.flip & 2) { sy = 240 - sy; flipy ^= 1; }
		spr &s = m_list[n]; s.x = sx; s.y = sy; s.code = ((attrib & 3) << 16) | source[offs + 1]; s.color = ((attrib >> 2) & 0x3f) * 16; s.w = (source[offs + 2] & 15) + 1; s.h = (source[offs + 3] & 15) + 1; s.prio = (attrib >> 8) & 15; s.flip = flipx | flipy << 1;
		clk += 8 + 32 * s.w * s.h; if (clk > clk_max) break;
		n++;
	}
	m_n = n;
}

/* For each pixel the one with the highest priority is seen, and of two that are
 * the same the one that comes later: layer 0, 1, 2 and the sprites. So one pass
 * for each of the priorities that there are in the strip says the same. */
void gp9001vdp_device::render_vdp(bitmap_ind16 &bitmap, const rectangle &cliprect)
{
	static const s16 ex[3][2] = {{-0x1d6, -0x229}, {-0x1d8, -0x227}, {-0x1da, -0x225}}, ey[2] = {-0x1ef, -0x210};
	gfx_element *g = gfx(0); u32 there = 0; int ox[3], oy[3];
	const int nx = cliprect.width() / 16 + 2, ny = cliprect.height() / 16 + 2;
	for (int l = 0; l < 3; l++)
	{
		const bool fx = m_l[l].flip & 1, fy = m_l[l].flip & 2;
		ox[l] = fx ? -(m_l[l].x + ex[l][1]) : m_l[l].x + ex[l][0]; oy[l] = fy ? -(m_l[l].y + ey[1]) : m_l[l].y + ey[0];
		if (fx) ox[l] += 512 - 320; if (fy) oy[l] += 512 - 240;
		const u16 *v = m_ram + l * 0x800; const int c0 = (cliprect.min_x + ox[l]) >> 4, r0 = (cliprect.min_y + oy[l]) >> 4;
		for (int r = 0; r < ny; r++) for (int c = 0; c < nx; c++) { const int tc = (fx ? 31 - (c0 + c) : c0 + c) & 31, tr = (fy ? 31 - (r0 + r) : r0 + r) & 31; there |= 1u << (v[(tr * 32 + tc) * 2] >> 8 & 14); }
	}
	const spr *in[256]; int n = 0;
	for (int i = 0; i < m_n; i++)
	{
		const spr &s = m_list[i]; const int x0 = (s.flip & 1) ? s.x - 8 * (s.w - 1) : s.x, y0 = (s.flip & 2) ? s.y - 8 * (s.h - 1) : s.y;
		if (x0 > cliprect.max_x || y0 > cliprect.max_y || x0 + 8 * s.w <= cliprect.min_x || y0 + 8 * s.h <= cliprect.min_y) continue;
		in[n++] = &s; there |= 1u << s.prio;
	}
	for (int p = 0; p < 16; p++)
	{
		if (!(there >> p & 1)) continue;
		if (!(p & 1)) for (int l = 0; l < 3; l++)
		{
			const bool fx = m_l[l].flip & 1, fy = m_l[l].flip & 2; const u16 *v = m_ram + l * 0x800; const int c0 = (cliprect.min_x + ox[l]) >> 4, r0 = (cliprect.min_y + oy[l]) >> 4;
			for (int r = 0; r < ny; r++) for (int c = 0; c < nx; c++)
			{
				const int tc = (fx ? 31 - (c0 + c) : c0 + c) & 31, tr = (fy ? 31 - (r0 + r) : r0 + r) & 31; const u16 *t = v + (tr * 32 + tc) * 2; if ((t[0] >> 8 & 14) != p) continue;
				const int x = (c0 + c) * 16 - ox[l], y = (r0 + r) * 16 - oy[l]; const u32 code = u32(t[1]) << 2, pen = (t[0] & 0x7f) * 16;
				for (int q = 0; q < 4; q++) g->transpen_raw(bitmap, cliprect, code + q, pen, fx, fy, x + (((q & 1) != fx) ? 8 : 0), y + (((q >> 1) != fy) ? 8 : 0), 0);
			}
		}
		for (int i = 0; i < n; i++) if (in[i]->prio == p)
		{
			const spr &s = *in[i]; const int dx = (s.flip & 1) ? -8 : 8, dy = (s.flip & 2) ? -8 : 8; u32 code = s.code;
			for (int r = 0, y = s.y; r < s.h; r++, y += dy, code += s.w)
			{
				if (y > cliprect.max_y || y + 7 < cliprect.min_y) continue;
				for (int c = 0, x = s.x; c < s.w; c++, x += dx) if (x <= cliprect.max_x && x + 7 >= cliprect.min_x) g->transpen_raw(bitmap, cliprect, code + c, s.color, s.flip & 1, s.flip & 2, x, y, 0);
			}
		}
	}
}
