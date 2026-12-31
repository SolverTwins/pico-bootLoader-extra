// license:LGPL-2.1+
// copyright-holders:Angelo Salese
#include "tc009xlvc.h"
DEFINE_DEVICE_TYPE(TC0090LVC, tc0090lvc_device, "tc0090lvc", "Taito TC0090LVC")
DEFINE_DEVICE_TYPE(TC0091LVC, tc0091lvc_device, "tc0091lvc", "Taito TC0091LVC")
tc0090lvc_device::tc0090lvc_device(const machine_config &mc, device_type t, const char *tag, device_t *o, u32 clk) : z80_device(mc, t, tag, o, clk), device_gfx_interface(mc, *this, nullptr) {}
tc0090lvc_device::tc0090lvc_device(const machine_config &mc, const char *tag, device_t *o, u32 clk) : tc0090lvc_device(mc, TC0090LVC, tag, o, clk) {}
tc0091lvc_device::tc0091lvc_device(const machine_config &mc, const char *tag, device_t *o, u32 clk) : tc0090lvc_device(mc, TC0091LVC, tag, o, clk) { m_eofscroll = true; }

static const gfx_layout layout_8x8 = {8, 8, RGN_FRAC(1,1), 4, {8, 12, 0, 4}, {STEP4(3,-1), STEP4(4*4+3,-1)}, {STEP8(0,4*4*2)}, 8*8*4};
static const gfx_layout layout_ram = {8, 8, 2048, 4, {8, 12, 0, 4}, {STEP4(3,-1), STEP4(4*4+3,-1)}, {STEP8(0,4*4*2)}, 8*8*4};
static const gfx_layout layout_16x16 = {16, 16, RGN_FRAC(1,1), 4, {8, 12, 0, 4}, {STEP4(3,-1), STEP4(4*4+3,-1), STEP4(8*8*4+3,-1), STEP4(8*8*4+4*4+3,-1)}, {STEP8(0,4*4*2), STEP8(8*8*4*2,4*4*2)}, 8*8*4*4};

static uint8_t (*s_rd)(z80_t *, uint16_t); static void (*s_wr)(z80_t *, uint16_t, uint8_t);
static uint8_t MM_HOTF(lvc_rd)(z80_t *c, uint16_t a) { return a >= 0xc000 && a < 0xfe00 ? static_cast<tc0090lvc_device *>(static_cast<z80_device *>(c->user))->xr(a) : s_rd(c, a); }
static void MM_HOTF(lvc_wr)(z80_t *c, uint16_t a, uint8_t d) { if (a >= 0xc000 && a < 0xfe00) static_cast<tc0090lvc_device *>(static_cast<z80_device *>(c->user))->xw(a, d); else s_wr(c, a, d); }

void tc0090lvc_device::device_start()
{
	z80_device::device_start(); s_rd = c.read; s_wr = c.write; c.read = lvc_rd; c.write = lvc_wr;
	memory_region *r = m_owner->memregion(basetag()); if (!r) { mm_fatal("no program", tag()); return; } m_rom = r->base(); m_romlen = r->bytes();
	auto mem = [](u32 n, int k) { u8 *p = static_cast<u8 *>(mm_alloc(n, k)); memset(p, 0, n); return p; };
	m_vram = mem(0x10000, MM_COLD); m_bmp = mem(0x20000, MM_COLD); m_pram = mem(0x200, MM_HOT); m_vregs = mem(0x100, MM_HOT); m_spr = mem(0x400, MM_HOT);
	m_pal = static_cast<palette_device *>(m_owner->subdevice("palette")); m_pal->m_base = m_pram; m_pal->m_basebytes = 0x200;
	char t[32]; snprintf(t, sizeof t, "%s:gfx", basetag()); memory_region *g = m_owner->memregion(t); if (!g) { mm_fatal("no graphics region", t); return; }
	{ const gfx_decode_entry q[3] = {{"", 0, &layout_8x8, 0, 16, 0}, {"", 0, &layout_16x16, 0, 16, 0}, {nullptr, 0, nullptr, 0, 0, 0}}; m_gfx[0] = mm_new_gfx(q[0], g, m_pal, false); m_gfx[1] = mm_new_gfx(q[1], g, m_pal, false); }
	ram_gfx(2, layout_ram, m_vram, 16, 0, 0);
	m_tx = &machine().tilemap().create(*this, tilemap_get_info_delegate(*this, FUNC(tc0090lvc_device::get_tx_tile_info)), TILEMAP_SCAN_ROWS, 8, 8, 64, 32);
	m_bg[0] = &machine().tilemap().create(*this, tilemap_get_info_delegate(*this, FUNC(tc0090lvc_device::get_tile_info<0x8000>)), TILEMAP_SCAN_ROWS, 8, 8, 64, 32);
	m_bg[1] = &machine().tilemap().create(*this, tilemap_get_info_delegate(*this, FUNC(tc0090lvc_device::get_tile_info<0x9000>)), TILEMAP_SCAN_ROWS, 8, 8, 64, 32);
	m_tx->set_transparent_pen(0); m_bg[0]->set_transparent_pen(0); m_bg[1]->set_transparent_pen(0);
	m_tx->set_scrolldx(-8 + m_xo, -8 + m_xof); m_bg[0]->set_scrolldx(28 + m_xo, -11 + m_xof); m_bg[1]->set_scrolldx(38 + m_xo, -21 + m_xof);
	m_tx->set_scrolldy(m_yo, m_yof); m_bg[0]->set_scrolldy(m_yo, m_yof); m_bg[1]->set_scrolldy(m_yo, m_yof);
}
void tc0090lvc_device::device_reset()
{
	memset(m_vec, 0, sizeof m_vec); m_en = 0; memset(m_rb, 0x80, sizeof m_rb); m_pb = 0; memset(m_vregs, 0, 8); pages(); z80_device::device_reset();
}
/* what is plain memory is read and written directly */
void MM_HOTF(tc0090lvc_device::pages)()
{
	for (int p = 0; p < 0x60; p++) c.rd_page[p] = m_rom + p * 256;
	for (int p = 0; p < 0x20; p++) c.rd_page[0x60 + p] = m_rom + (((u32(m_pb) << 13) + u32(p) * 256) & (m_romlen - 1));
	for (int p = 0xc0; p < 0xfe; p++)
	{
		const u32 b = m_rb[(p >> 4) & 3], o = u32(p & 15) << 8; const u8 *r = nullptr; u8 *w = nullptr;
		if (b >= 0x10 && b < 0x20) r = m_vram + ((b & 15) << 12) + o; else if (b >= 0x40 && b < 0x60) r = w = m_bmp + ((b - 0x40) << 12) + o;
		c.rd_page[p] = r; c.wr_page[p] = w;
	}
}
u8 tc0090lvc_device::xr(u16 a) { return m_rb[(a >> 12) & 3] == 0x80 ? m_pram[a & 0x1ff] : 0xff; }
void MM_HOTF(tc0090lvc_device::xw)(u16 a, u8 d)
{
	const u32 b = m_rb[(a >> 12) & 3]; if (b == 0x80) { m_pal->write8(a & 0x1ff, d); return; }
	if (b >= 0x14 && b < 0x20) { const u32 o = ((b & 15) << 12) | (a & 0xfff); if (m_vram[o] != d) { m_vram[o] = d; m_gfx[2]->mark_dirty(o / 32); } }
}
template <unsigned Offset> TILE_GET_INFO_MEMBER(tc0090lvc_device::get_tile_info)
{
	const u16 attr = m_vram[Offset + 2 * tile_index + 1]; u32 code = m_vram[Offset + 2 * tile_index] | ((attr & 3) << 8) | (u32(m_vregs[(attr >> 2) & 3]) << 10); cb(code); tileinfo.set(0, code, (attr & 0xf0) >> 4, 0);
}
TILE_GET_INFO_MEMBER(tc0090lvc_device::get_tx_tile_info) { const u16 attr = m_vram[0xa000 + 2 * tile_index + 1]; tileinfo.set(2, m_vram[0xa000 + 2 * tile_index] | ((attr & 7) << 8), (attr & 0xf0) >> 4, 0); }
void tc0090lvc_device::draw_sprites(screen_device &screen, bitmap_ind16 &bitmap, const rectangle &cliprect)
{
	for (int n = 0; n < 0x3e7; n += 8)
	{
		const u8 *s = m_spr + n; u32 code = s[0] | (s[1] << 8); int x = s[4] | ((s[5] & 1) << 8), y = s[6], fx = s[3] & 1, fy = s[3] & 2; const u32 col = s[2] & 15;
		if (x >= screen.visible_area().max_x) x -= 512; if (y >= screen.visible_area().max_y) y -= 256;
		code <<= 2; cb(code); code >>= 2; if (flip()) { x = 304 - x; y = 240 - y; fx = !fx; fy = !fy; }
		gfx(1)->prio_transpen(bitmap, cliprect, code, col, fx, fy, x, y, screen.priority(), (col & 8) ? 0xaa : 0, 0);
	}
}
u32 tc0090lvc_device::screen_update(screen_device &screen, bitmap_ind16 &bitmap, const rectangle &cliprect)
{
	if (!on()) { bitmap.fill(palette().black_pen(), cliprect); return 0; }
	if ((m_vregs[4] & 7) == 7)
	{
		for (int y = cliprect.min_y; y <= cliprect.max_y; y++) { const u8 *s = m_bmp + ((flip() ? 256 - y : y) & 255) * 512; for (int x = cliprect.min_x; x <= cliprect.max_x; x++) bitmap.pix(y, x) = palette().pen(s[(flip() ? 320 - x : x) & 511]); }
		return 0;
	}
	if (!m_eofscroll) update_scroll(m_vram + 0xb000);
	machine().tilemap().set_flip_all(flip() ? (TILEMAP_FLIPY | TILEMAP_FLIPX) : 0);
	for (int i = 0; i < 2; i++) { int dx = m_bg_scroll[i][0] | (m_bg_scroll[i][1] << 8); if (flip()) dx = ((dx & 0xfffc) | ((dx - 3) & 3)) ^ 15; m_bg[i]->set_scrollx(0, -dx); m_bg[i]->set_scrolly(0, -m_bg_scroll[i][2]); }
	screen.priority().fill(0, cliprect);
	m_bg[1]->draw(screen, bitmap, cliprect, TILEMAP_DRAW_OPAQUE, 0); m_bg[0]->draw(screen, bitmap, cliprect, 0, BIT(m_vregs[4], 3) ? 0 : 1); draw_sprites(screen, bitmap, cliprect); m_tx->draw(screen, bitmap, cliprect, 0, 0);
	return 0;
}
void tc0090lvc_device::screen_eof() { memcpy(m_spr, m_vram + 0xb000, 0x400); if (m_eofscroll) update_scroll(m_spr); }
void tc0090lvc_device::update_scroll(const u8 *r) { for (int i = 0; i < 2; i++) for (int k = 0; k < 3; k++) m_bg_scroll[i][k] = r[0x3f4 + i * 8 + k]; }
