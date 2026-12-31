// license:BSD-3-Clause
// copyright-holders:smf, Nicola Salmoria, Couriersud
// thanks-to: Marc Lafontaine
#ifndef MAME_NINTENDO_POPEYE_H
#define MAME_NINTENDO_POPEYE_H

#pragma once

#include "cpu/z80/z80.h"
#include "sound/ay8910.h"
#include "video/resnet.h"

#include "emupal.h"
#include "screen.h"
#include "tilemap.h"

#include <array>

class tnx1_state : public driver_device
{
public:
	tnx1_state(const machine_config &mconfig, device_type type, const char *tag) :
		driver_device(mconfig, type, tag),
		m_maincpu(*this, "maincpu"),
		m_aysnd(*this, "aysnd"),
		m_gfxdecode(*this, "gfxdecode"),
		m_palette(*this, "palette"),
		m_screen(*this, "screen"),
		m_dmasource(*this, "dmasource"),
		m_videoram(*this, "videoram"),
		m_colorram(*this, "colorram"),
		m_color_prom(*this, "proms"),
		m_color_prom_spr(*this, "sprpal"),
		m_io_mconf(*this, "MCONF"),
		m_io_dsw1(*this, "DSW1"),
		m_gfx1(*this, "gfx1"), m_gfx2(*this, "gfx2"),
		m_background_scroll{0,0,0},
		m_palette_bank(0),
		m_palette_bank_cache(0),
		m_prot0(0),
		m_prot1(0),
		m_prot_shift(0),
		m_dswbit(0),
		m_nmi_enabled(false),
		m_field(0)
	{ }

	DECLARE_INPUT_CHANGED_MEMBER(change_il);
	int dsw1_read();

	virtual void config(machine_config &config);

protected:
	required_device<z80_device> m_maincpu;
	required_device<ay8910_device> m_aysnd;
	required_device<gfxdecode_device> m_gfxdecode;
	required_device<palette_device> m_palette;
	required_device<screen_device> m_screen;
	required_shared_ptr<uint8_t> m_dmasource;
	required_shared_ptr<uint8_t> m_videoram;
	required_shared_ptr<uint8_t> m_colorram;
	required_region_ptr<uint8_t> m_color_prom;
	required_region_ptr<uint8_t> m_color_prom_spr;
	required_ioport m_io_mconf;
	required_ioport m_io_dsw1;

	static const res_net_decode_info mb7051_decode_info;
	static const res_net_decode_info mb7052_decode_info;
	static const res_net_info txt_mb7051_net_info;
	static const res_net_info tnx1_bak_mb7051_net_info;
	static const res_net_info obj_mb7052_net_info;
	virtual const res_net_info bak_mb7051_net_info() { return tnx1_bak_mb7051_net_info; }

	uint8_t *m_sprite_ram = nullptr;
	uint8_t *m_background_ram = nullptr;
	required_region_ptr<uint8_t> m_gfx1, m_gfx2;
	uint8_t m_background_scroll[3];
	uint8_t m_palette_bank;
	uint8_t m_palette_bank_cache;
	uint8_t m_prot0;
	uint8_t m_prot1;
	uint8_t m_prot_shift;
	uint8_t m_dswbit;
	bool m_nmi_enabled;
	int   m_field;

	virtual void refresh_w(offs_t offset, uint8_t data);
	uint8_t protection_r(offs_t offset);
	void protection_w(offs_t offset, uint8_t data);
	void popeye_videoram_w(offs_t offset, uint8_t data);
	void popeye_colorram_w(offs_t offset, uint8_t data);
	virtual void background_w(offs_t offset, uint8_t data);
	void popeye_portB_w(uint8_t data);
	virtual void driver_start() override;
	virtual void video_start() override;
	virtual void tnx1_palette(palette_device &palette);
	uint32_t screen_update(screen_device &screen, bitmap_rgb32 &bitmap, const rectangle &cliprect);
	virtual void screen_vblank(int state);
	void update_palette();
	virtual void decrypt_rom();
	void sprite_line(uint8_t *line, int y);
	virtual void background_line(uint8_t *line, int y);

	void maincpu_common_map(address_map &map);
	virtual void maincpu_program_map(address_map &map);
	void maincpu_io_map(address_map &map);

	virtual bool bootleg_sprites() const { return false; }
};

class tpp1_state : public tnx1_state
{
	using tnx1_state::tnx1_state;

public:
	int pop_field_r();

protected:
	virtual void tnx1_palette(palette_device &palette) override;
	virtual void background_line(uint8_t *line, int y) override;

	static const res_net_info tpp1_bak_mb7051_net_info;
	virtual const res_net_info bak_mb7051_net_info() override { return tpp1_bak_mb7051_net_info; }
};

class popeyebl_state : public tpp1_state
{
	using tpp1_state::tpp1_state;

public:
	virtual void config(machine_config& config) override;

protected:
	virtual void decrypt_rom() override;
	virtual void maincpu_program_map(address_map &map) override;
	void decrypted_opcodes_map(address_map& map);

	virtual bool bootleg_sprites() const override { return true; }
};

class tpp2_state : public tpp1_state
{
	using tpp1_state::tpp1_state;

public:
	virtual void config(machine_config &config) override;

protected:
	bool m_watchdog_enabled = false;
	uint8_t m_watchdog_counter = 0;

	virtual void driver_start() override;
	virtual void refresh_w(offs_t offset, uint8_t data) override;
	virtual void screen_vblank(int state) override;
	virtual void maincpu_program_map(address_map &map) override;
	virtual void decrypt_rom() override;
	virtual void background_line(uint8_t *line, int y) override;
	virtual void background_w(offs_t offset, uint8_t data) override;
};

class tpp2_noalu_state : public tpp2_state
{
	using tpp2_state::tpp2_state;

protected:
	virtual void maincpu_program_map(address_map &map) override;
};

#endif // MAME_NINTENDO_POPEYE_H
