// license:LGPL-2.1+
// copyright-holders:Angelo Salese
/* Taito's TC0090LVC: a Z80 and the L system's video in one. After MAME's
 * tc009xlvc.cpp; its RAM banks reach the Z80 as pages. */
#pragma once
#include "emu.h"
class tc0090lvc_device : public z80_device, public device_gfx_interface
{
public:
	tc0090lvc_device(const machine_config &mc, const char *tag, device_t *o, u32 clk);
	tc0090lvc_device(const machine_config &mc, device_type t, const char *tag, device_t *o, u32 clk);
	template <class D, class C> void set_tile_callback(D &d, void (C::*f)(u32 &), const char *) { m_co = static_cast<C *>(&d); memcpy(m_cm, (const void *)&f, sizeof f); m_cc = [](void *o, void *const *m, u32 &c) { void (C::*g)(u32 &); memcpy((void *)&g, m, sizeof g); (static_cast<C *>(o)->*g)(c); }; }
	template <class C> void set_tile_callback(void (C::*f)(u32 &), const char *n) { set_tile_callback(*static_cast<C *>(m_owner), f, n); }
	void set_tilemap_xoffs(int x, int f) { m_xo = x; m_xof = f; } void set_tilemap_yoffs(int y, int f) { m_yo = y; m_yof = f; }
	u8 vregs_r(offs_t o) { return m_vregs[o]; } void vregs_w(offs_t o, u8 d) { m_vregs[o] = d; }
	u8 irq_vector_r(offs_t o) { return m_vec[o]; } void irq_vector_w(offs_t o, u8 d) { m_vec[o] = d; } u8 irq_vector(offs_t o) { return m_vec[o]; }
	u8 irq_enable_r() { return m_en; } void irq_enable_w(u8 d) { m_en = d; } u8 irq_enable() { return m_en; }
	u8 ram_bank_r(offs_t o) { return m_rb[o]; } void ram_bank_w(offs_t o, u8 d) { m_rb[o] = d; pages(); }
	u8 rom_bank_r() { return m_pb; } void rom_bank_w(u8 d) { m_pb = d; pages(); }
	void mark_all_layer_dirty() {}
	u32 screen_update(screen_device &screen, bitmap_ind16 &bitmap, const rectangle &cliprect); void screen_eof();
	void device_start() override; void device_reset() override; void pages(); u8 xr(u16 a); void xw(u16 a, u8 d);
	template <unsigned Offset> TILE_GET_INFO_MEMBER(get_tile_info); TILE_GET_INFO_MEMBER(get_tx_tile_info);
	void draw_sprites(screen_device &screen, bitmap_ind16 &bitmap, const rectangle &cliprect); void update_scroll(const u8 *ram);
	bool on() const { return BIT(m_vregs[4], 5); } bool flip() const { return BIT(m_vregs[4], 4); }
	u8 m_bg_scroll[2][4] = {}, m_vec[3] = {}, m_en = 0, m_rb[4] = {}, m_pb = 0, *m_vregs = nullptr, *m_spr = nullptr, *m_vram = nullptr, *m_bmp = nullptr, *m_pram = nullptr; const u8 *m_rom = nullptr; u32 m_romlen = 0;
	int m_xo = 0, m_yo = 0, m_xof = 0, m_yof = 0; tilemap_t *m_bg[2] = {}, *m_tx = nullptr; bool m_eofscroll = false;
	void *m_co = nullptr, *m_cm[2]; void (*m_cc)(void *, void *const *, u32 &) = nullptr; void cb(u32 &c) { if (m_cc) m_cc(m_co, m_cm, c); }
};
extern const device_creator<tc0090lvc_device> TC0090LVC;
class tc0091lvc_device : public tc0090lvc_device { public: tc0091lvc_device(const machine_config &mc, const char *tag, device_t *o, u32 clk); };
extern const device_creator<tc0091lvc_device> TC0091LVC;
