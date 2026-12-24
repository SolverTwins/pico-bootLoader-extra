// license:BSD-3-Clause
// copyright-holders:Aaron Giles
/*************************************************************************

    Driver for early Williams games

**************************************************************************/
#ifndef MAME_MIDWAY_WILLIAMS_H
#define MAME_MIDWAY_WILLIAMS_H

#pragma once


#include "cpu/m6800/m6800.h"
#include "cpu/m6809/m6809.h"
#include "machine/6821pia.h"
#include "machine/74157.h"
#include "machine/bankdev.h"
#include "machine/ticket.h"
#include "machine/timer.h"
#include "machine/watchdog.h"
#include "sound/hc55516.h"

#include "emupal.h"
#include "screen.h"
#include "tilemap.h"

// base Williams hardware
class williams_state : public driver_device
{
public:
	williams_state(const machine_config &mconfig, device_type type, const char *tag) :
		driver_device(mconfig, type, tag),
		m_nvram(*this, "nvram"),
		m_videoram(*this, "videoram"),
		m_mainbank(*this, "mainbank"),
		m_maincpu(*this, "maincpu"),
		m_soundcpu(*this, "soundcpu"),
		m_watchdog(*this, "watchdog"),
		m_screen(*this, "screen"),
		m_palette(*this, "palette"),
		m_paletteram(*this, "paletteram"),
		m_pia(*this, "pia_%u", 0U)
	{ }

	void williams_base(machine_config &config);
	void williams_b0(machine_config &config);
	void stargate(machine_config &config);
	void williams_b1(machine_config &config);
	void williams_b2(machine_config &config);


	u8 port_0_49way_r();
	u8 ship_r();
	virtual u8 video_counter_r();
	virtual void watchdog_reset_w(u8 data);

	virtual TIMER_DEVICE_CALLBACK_MEMBER(va11_callback);
	TIMER_DEVICE_CALLBACK_MEMBER(count240_callback);

	virtual uint32_t screen_update(screen_device &screen, bitmap_ind16 &bitmap, const rectangle &cliprect);
	void palette_init(palette_device &palette) const;

protected:
	virtual void machine_start() override;
	virtual void video_start() override;

	// blitter type
	enum
	{
		WILLIAMS_BLITTER_NONE = 0, // no blitter
		WILLIAMS_BLITTER_SC1 = 1,  // Special Chip 1 blitter
		WILLIAMS_BLITTER_SC2 = 2   // Special Chip 2 "bugfixed" blitter
	};

	// controlbyte (0xCA00) bit definitions
	enum
	{
		WMS_BLITTER_CONTROLBYTE_NO_EVEN = 0x80,
		WMS_BLITTER_CONTROLBYTE_NO_ODD = 0x40,
		WMS_BLITTER_CONTROLBYTE_SHIFT = 0x20,
		WMS_BLITTER_CONTROLBYTE_SOLID = 0x10,
		WMS_BLITTER_CONTROLBYTE_FOREGROUND_ONLY = 0x08,
		WMS_BLITTER_CONTROLBYTE_SLOW = 0x04, // 2us blits instead of 1us
		WMS_BLITTER_CONTROLBYTE_DST_STRIDE_256 = 0x02,
		WMS_BLITTER_CONTROLBYTE_SRC_STRIDE_256 = 0x01
	};

	required_shared_ptr<uint8_t> m_nvram;
	required_shared_ptr<uint8_t> m_videoram;
	optional_memory_bank m_mainbank;
	uint8_t m_blitter_config;
	uint16_t m_blitter_clip_address;
	uint8_t m_blitter_window_enable;
	uint8_t m_cocktail;
	uint8_t m_blitterram[8];
	uint8_t m_blitter_xor;
	uint8_t m_blitter_remap_index;
	virtual void vram_select_w(u8 data);
	virtual void cmos_w(offs_t offset, u8 data);
	void blitter_w(offs_t offset, u8 data);

	TIMER_CALLBACK_MEMBER(deferred_snd_cmd_w);
	virtual void snd_cmd_w(u8 data);

	void state_save_register();
	TIMER_DEVICE_CALLBACK_MEMBER(snap_callback);
	uint8_t *m_snap = nullptr; // 256 rows of 152 bytes
	uint8_t m_snappal[65][16];
	uint16_t m_facing = 0; // where the program has the ship's direction: 3 right, fd left
	int m_first = -1; // frames until the reset that follows the first start
	void blitter_init(int blitter_config, const uint8_t *remap_prom);
	uint8_t const *m_bankrom = nullptr;
	int blitter_core(address_space &space, int sstart, int dstart, int w, int h, int data);

	required_device<cpu_device> m_maincpu;
	required_device<cpu_device> m_soundcpu;
	required_device<watchdog_timer_device> m_watchdog;
	required_device<screen_device> m_screen;
	optional_device<palette_device> m_palette;
	optional_shared_ptr<uint8_t> m_paletteram;
	optional_device_array<pia6821_device, 4> m_pia;

	virtual void main_map(address_map &map);
	virtual void sound_map(address_map &map);
	void sound2_map(address_map &map); // for Blaster and Sinistar cockpit
};

// Defender
class defender_state : public williams_state
{
public:
	defender_state(const machine_config &mconfig, device_type type, const char *tag) :
		williams_state(mconfig, type, tag),
		m_viewc(*this, "viewc"), m_bankc000(*this, "bankc000")
	{ }

	void defender(machine_config &config);
	void defender_6802snd(machine_config &config);
	void jin(machine_config &config);

	void init_defndjeu();

protected:
	virtual void main_map(address_map &map) override;

	void video_control_w(u8 data);

	memory_view m_viewc; memory_bank_creator m_bankc000; // mini-MAME: a view for the ADDRESS_MAP_BANK

private:
	virtual void machine_start() override;
	virtual void machine_reset() override;

	virtual void sound_map(address_map &map) override;
	virtual void sound_map_6802(address_map &map);

	void bank_select_w(u8 data);
};


// Sinistar: blitter window clip
class sinistar_state : public williams_state
{
public:
	sinistar_state(const machine_config &mconfig, device_type type, const char *tag) :
		williams_state(mconfig, type, tag)
	{ }

	void upright(machine_config &config);
	void cockpit(machine_config &config);

private:
	virtual void vram_select_w(u8 data) override;
	virtual void main_map(address_map &map) override;

	TIMER_CALLBACK_MEMBER(cockpit_deferred_snd_cmd_w);
	void cockpit_snd_cmd_w(u8 data);
};


// Bubbles: 8-bit nvram
class bubbles_state : public williams_state
{
public:
	bubbles_state(const machine_config &mconfig, device_type type, const char *tag) :
		williams_state(mconfig, type, tag)
	{ }

protected:
	virtual void cmos_w(offs_t offset, u8 data) override;
};


// Joust, Splat: muxed inputs
class wms_muxed_state : public williams_state
{
public:
	wms_muxed_state(const machine_config &mconfig, device_type type, const char *tag) :
		williams_state(mconfig, type, tag),
		m_mux0(*this, "mux_0"),
		m_mux1(*this, "mux_1")
	{ }

	void joust(machine_config &config);
	void splat(machine_config &config);

	void init_alienar();

private:
	void williams_muxed(machine_config &config);

	required_device<ls157_device> m_mux0;
	required_device<ls157_device> m_mux1;
};











#endif // MAME_MIDWAY_WILLIAMS_H
