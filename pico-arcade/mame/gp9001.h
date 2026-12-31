// license:BSD-3-Clause
// copyright-holders:Quench, David Haywood
/* Toaplan's GP9001: three layers of 16x16 tiles and the sprites, each with 16
 * priorities. From MAME 0.264's src/mame/toaplan/gp9001.cpp, drawn strip by
 * strip and without the bootlegs' ways in. */
#ifndef MAME_TOAPLAN_GP9001_H
#define MAME_TOAPLAN_GP9001_H
#pragma once
class gp9001vdp_device : public device_t, public device_gfx_interface, public device_video_interface
{
public:
	gp9001vdp_device(const machine_config &mconfig, const char *tag, device_t *owner, u32 clock);
	auto &vint_out_cb() { return m_vint_out_cb; }
	void render_vdp(bitmap_ind16 &bitmap, const rectangle &cliprect);
	void screen_eof();
	u16 read(offs_t offset, u16 mem_mask = ~0);
	void write(offs_t offset, u16 data, u16 mem_mask = ~0);
	int hsync_r(); int vsync_r(); int fblank_r();
protected:
	virtual void device_start() override;
	virtual void device_reset() override;
private:
	void raise_irq(s32 param);
	void scroll_reg_data_w(u16 data, u16 mem_mask);
	struct layer { u16 x, y; u8 flip; };
	struct spr { s16 x, y; u32 code; u16 color; u8 w, h, prio, flip; };
	devcb m_vint_out_cb;
	u16 *m_ram = nullptr; /* 0-7ff, 800-fff, 1000-17ff: the layers; 1800-1bff: the sprites */
	u16 *m_buf = nullptr; spr *m_list = nullptr; int m_n = 0; u8 m_wait = 0;
	void list();
	u16 m_voffs = 0, m_scroll_reg = 0; layer m_l[4] = {}; /* the fourth, the sprites */
	emu_timer *m_raise_irq_timer = nullptr;
};
DECLARE_DEVICE_TYPE(GP9001_VDP, gp9001vdp_device)
#endif
