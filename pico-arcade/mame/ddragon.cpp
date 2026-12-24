// license:BSD-3-Clause
// copyright-holders:Philip Bennett,Carlos A. Lozano, Rob Rosenbrock, Phil Stroffolino, Ernesto Corvi, David Haywood, R. Belmont
/***************************************************************************

Double Dragon     (c) 1987 Technos Japan
Double Dragon II  (c) 1988 Technos Japan

Driver by Carlos A. Lozano, Rob Rosenbrock, Phil Stroffolino, Ernesto Corvi
Toffy / Super Toffy added by David Haywood
Thanks to Bryan McPhail for spotting the Toffy program rom encryption
Toffy / Super Toffy sound hooked up by R. Belmont.


Modifications by Phil Bennett Sep 2013:

Cleanups based on Double Dragon schematics.
Fixed sub CPU interrupt handling and common RAM access.
Removed now-unnecessary workarounds.

Modifications by Bryan McPhail, June-November 2003:

Correct video & interrupt timing derived from Xain schematics and confirmed on real DD board.
Corrected interrupt handling, especially to MCU (but one semi-hack remains).
TStrike now boots but sprites don't appear (I had them working at one point, can't remember what broke them again).
Dangerous Dungeons fixed.
World version of Double Dragon added (actually same roms as the bootleg, but confirmed from real board)
Removed stereo audio flag (still on Toffy - does it have it?)

todo:

banking in Toffy / Super toffy

-- Read Me --

Super Toffy - Unico 1994

Main cpu:   MC6809EP
Sound cpu:  MC6809P
Sound:      YM2151
Clocks:     12 MHz, 3.579MHz

Graphics custom: MDE-2001

-- --

Does this make Super Toffy the sequel to a rip-off / bootleg of a
conversion kit which could be applied to a bootleg double dragon :-p?


2008-08
Dip locations verified with manual for ddragon & ddragon2

***************************************************************************/

#include "emu.h"
#include "ddragon.h"

#include "cpu/m6809/hd6309.h"
#include "cpu/m6800/m6801.h"
#include "cpu/m6809/m6809.h"
#include "cpu/z80/z80.h"
#include "sound/okim6295.h"
#include "sound/ymopm.h"
#include "sound/ymopn.h"

#include "speaker.h"


#define MAIN_CLOCK      XTAL(12'000'000)
#define SOUND_CLOCK     XTAL(3'579'545)
#define MCU_CLOCK       MAIN_CLOCK / 3
#define PIXEL_CLOCK     MAIN_CLOCK / 2


/*************************************
 *
 *  Video timing
 *
 *************************************/

/*
    Vertical timing counts as follows:

        08,09,0A,0B,...,FC,FD,FE,FF,E8,E9,EA,EB,...,FC,FD,FE,FF,
        08,09,....

    Thus, it counts from 08 to FF, then resets to E8 and counts to FF again.
    This gives (256 - 8) + (256 - 232) = 248 + 24 = 272 total scanlines.

    VBLK is signalled starting when the counter hits F8, and continues through
    the reset to E8 and through until the next reset to 08 again.

    Since MAME's video timing is 0-based, we need to convert this.
*/

int ddragon_state::scanline_to_vcount( int scanline )
{
	int vcount = scanline + 8;
	if (vcount < 0x100)
		return vcount;
	else
		return (vcount - 0x18) | 0x100;
}

TIMER_DEVICE_CALLBACK_MEMBER(ddragon_state::ddragon_scanline)
{
	int scanline = param;
	int screen_height = m_screen->height();
	int vcount_old = scanline_to_vcount((scanline == 0) ? screen_height - 1 : scanline - 1);
	int vcount = scanline_to_vcount(scanline);

	/* update to the current point */
	if (scanline > 0)
		m_screen->update_partial(scanline - 1);

	/* on the rising edge of VBLK (vcount == F8), signal an NMI */
	if (vcount == 0xf8)
		m_maincpu->set_input_line(INPUT_LINE_NMI, ASSERT_LINE);

	/* set 1ms signal on rising edge of vcount & 8 */
	if (!(vcount_old & 8) && (vcount & 8))
		m_maincpu->set_input_line(M6809_FIRQ_LINE, ASSERT_LINE);
}



/*************************************
 *
 *  System setup and initialization
 *
 *************************************/

void ddragon_state::machine_start()
{
	/* configure banks */
	if (m_mainbank)
		m_mainbank->configure_entries(0, 8, memregion("maincpu")->base() + 0x10000, 0x4000);

	/* register for save states */
	save_item(NAME(m_scrollx_hi));
	save_item(NAME(m_scrolly_hi));
	save_item(NAME(m_adpcm_pos));
	save_item(NAME(m_adpcm_end));
	save_item(NAME(m_adpcm_idle));
	save_item(NAME(m_adpcm_data));
	save_item(NAME(m_ddragon_sub_port));
}


void ddragon_state::machine_reset()
{
	m_scrollx_hi = 0;
	m_scrolly_hi = 0;
	m_ddragon_sub_port = 0;
	m_adpcm_pos[0] = m_adpcm_pos[1] = 0;
	m_adpcm_end[0] = m_adpcm_end[1] = 0;
	m_adpcm_idle[0] = m_adpcm_idle[1] = true;
	m_adpcm_data[0] = m_adpcm_data[1] = -1;
}



/*************************************
 *
 *  Bank switching
 *
 *************************************/

void ddragon_state::ddragon_bankswitch_w(uint8_t data)
{
	/*
	    76543210
	    .......x    X-scroll D9 (H9BT)
	    ......x.    Y-scroll D9 (V9BT)
	    .....x..    /Screen flip (*1P/2P)
	    ....x...    /Sub CPU reset (*RESET)
	    ...x....    /Sub CPU halt (*HALT)
	    xxx.....    ROM bank (*BANK)
	*/
	m_scrollx_hi = data & 0x01;
	m_scrolly_hi = (data & 0x02) >> 1;
	flip_screen_set(~data & 0x04);

	m_subcpu->set_input_line(INPUT_LINE_RESET, data & 0x08 ? CLEAR_LINE : ASSERT_LINE);
	m_subcpu->set_input_line(INPUT_LINE_HALT, data & 0x10 ? ASSERT_LINE : CLEAR_LINE);
	m_mainbank->set_entry((data & 0xe0) >> 5);
}











/*************************************
 *
 *  Interrupt control
 *
 *************************************/

void ddragon_state::ddragon_interrupt_ack(offs_t offset, uint8_t data)
{
	switch (offset)
	{
		case 0: /* 380b - NMI ack */
			m_maincpu->set_input_line(INPUT_LINE_NMI, CLEAR_LINE);
			break;

		case 1: /* 380c - FIRQ ack */
			m_maincpu->set_input_line(M6809_FIRQ_LINE, CLEAR_LINE);
			break;

		case 2: /* 380d - IRQ ack */
			m_maincpu->set_input_line(M6809_IRQ_LINE, CLEAR_LINE);
			break;

		case 3: /* 380e - SND IRQ and latch */
			m_soundlatch->write(data);
			break;

		case 4: /* 380f - MCU IRQ */
			if (m_subcpu)
				m_subcpu->set_input_line(m_sprite_irq, ASSERT_LINE);
			break;
	}
}


uint8_t ddragon_state::ddragon_interrupt_r(offs_t offset)
{
	ddragon_interrupt_ack(offset, 0xff);
	return 0xff;
}


void ddragon_state::ddragon_interrupt_w(offs_t offset, uint8_t data)
{
	ddragon_interrupt_ack(offset, data);
}


void ddragon_state::ddragon2_sub_irq_ack_w(uint8_t data)
{
	m_subcpu->set_input_line(m_sprite_irq, CLEAR_LINE);
}


void ddragon_state::ddragon2_sub_irq_w(uint8_t data)
{
	m_maincpu->set_input_line(M6809_IRQ_LINE, ASSERT_LINE);
}


void ddragon_state::ddragonba_port_w(uint8_t data)
{
	if ((data & 0x8) == 0)
		m_subcpu->set_input_line(m_sprite_irq, CLEAR_LINE);

	if (!(m_ddragon_sub_port & 0x10) && (data & 0x10))
		m_maincpu->set_input_line(M6809_IRQ_LINE, ASSERT_LINE);

	m_ddragon_sub_port = data;
}



/*************************************
 *
 *  MCU handlers
 *
 *************************************/

int ddragon_state::subcpu_bus_free_r()
{
	// Corresponds to BA (Bus Available) on the HD63701
	if (m_subcpu)
		return m_subcpu->suspended(SUSPEND_REASON_RESET | SUSPEND_REASON_HALT);
	else
		return 0;
}




void ddragon_state::sub_port6_w(uint8_t data)
{
	// Port 6
	if ((data & 0x1) == 0)
		m_subcpu->set_input_line(m_sprite_irq, CLEAR_LINE);

	if (!(m_ddragon_sub_port & 0x2) && (data & 0x2))
		m_maincpu->set_input_line(M6809_IRQ_LINE, ASSERT_LINE);

	m_ddragon_sub_port = data;
}



/*************************************
 *
 *  Sprite RAM hacks
 *
 *************************************/

uint8_t ddragon_state::ddragon_comram_r(offs_t offset)
{
	// Access to shared RAM is prevented when the sub CPU is active
	if (!m_subcpu->suspended(SUSPEND_REASON_RESET | SUSPEND_REASON_HALT))
		return 0xff;

	return m_comram[offset];
}


void ddragon_state::ddragon_comram_w(offs_t offset, uint8_t data)
{
	if (!m_subcpu->suspended(SUSPEND_REASON_RESET | SUSPEND_REASON_HALT))
		return;

	m_comram[offset] = data;
}



/*************************************
 *
 *  ADPCM sound
 *
 *************************************/

void ddragon_state::dd_adpcm_w(offs_t offset, uint8_t data)
{
	int chip = offset & 1;

	switch (offset >> 1)
	{
		case 3:
			m_adpcm_idle[chip] = true;
			m_adpcm[chip]->reset_w(1);
			break;

		case 2:
			m_adpcm_pos[chip] = (data & 0x7f) << 9;
			break;

		case 1:
			m_adpcm_end[chip] = (data & 0x7f) << 9;
			break;

		case 0:
			m_adpcm_idle[chip] = false;
			m_adpcm[chip]->reset_w(0);
			break;
	}
}

void ddragon_state::dd_adpcm_int( int chip )
{
	if (m_adpcm_pos[chip] >= m_adpcm_end[chip] || m_adpcm_pos[chip] >= m_adpcm_rom[chip].length())
	{
		m_adpcm_idle[chip] = true;
		m_adpcm[chip]->reset_w(1);
	}
	else if (m_adpcm_data[chip] != -1)
	{
		m_adpcm[chip]->data_w(m_adpcm_data[chip] & 0x0f);
		m_adpcm_data[chip] = -1;
	}
	else
	{
		m_adpcm_data[chip] = m_adpcm_rom[chip][m_adpcm_pos[chip]++];
		m_adpcm[chip]->data_w(m_adpcm_data[chip] >> 4);
	}
}

void ddragon_state::dd_adpcm_int_1(int state)
{
	dd_adpcm_int(0);
}

void ddragon_state::dd_adpcm_int_2(int state)
{
	dd_adpcm_int(1);
}


uint8_t ddragon_state::dd_adpcm_status_r()
{
	return (m_adpcm_idle[0] ? 1 : 0) | (m_adpcm_idle[1] ? 2 : 0);
}



/*************************************
 *
 *  Main CPU memory maps
 *
 *************************************/

void ddragon_state::ddragon_base_map(address_map &map)
{
	map(0x0000, 0x0fff).ram().share("rambase");
	map(0x1000, 0x11ff).ram().w(m_palette, FUNC(palette_device::write8)).share("palette");
	map(0x1200, 0x13ff).ram().w(m_palette, FUNC(palette_device::write8_ext)).share("palette_ext");
	map(0x1800, 0x1fff).ram().w(FUNC(ddragon_state::ddragon_fgvideoram_w)).share("fgvideoram");
	map(0x2000, 0x21ff).rw(FUNC(ddragon_state::ddragon_comram_r), FUNC(ddragon_state::ddragon_comram_w)).mirror(0x0600);
	map(0x2800, 0x2fff).ram().share("spriteram");
	map(0x3000, 0x37ff).ram().w(FUNC(ddragon_state::ddragon_bgvideoram_w)).share("bgvideoram");
	map(0x3800, 0x3800).portr("P1");
	map(0x3801, 0x3801).portr("P2");
	map(0x3802, 0x3802).portr("EXTRA");
	map(0x3803, 0x3803).portr("DSW0");
	map(0x3804, 0x3804).portr("DSW1");
	map(0x3809, 0x3809).writeonly().share("scrollx_lo");
	map(0x380a, 0x380a).writeonly().share("scrolly_lo");
	map(0x380b, 0x380f).rw(FUNC(ddragon_state::ddragon_interrupt_r), FUNC(ddragon_state::ddragon_interrupt_w));
	map(0x8000, 0xffff).rom();
}

void ddragon_state::ddragon_map(address_map &map)
{
	ddragon_base_map(map);
	map(0x3808, 0x3808).w(FUNC(ddragon_state::ddragon_bankswitch_w));
	map(0x4000, 0x7fff).bankr("mainbank");
}




void ddragon_state::dd2_map(address_map &map)
{
	map(0x0000, 0x17ff).ram();
	map(0x1800, 0x1fff).ram().w(FUNC(ddragon_state::ddragon_fgvideoram_w)).share("fgvideoram");
	map(0x2000, 0x21ff).rw(FUNC(ddragon_state::ddragon_comram_r), FUNC(ddragon_state::ddragon_comram_w)).mirror(0x0600);
	map(0x2800, 0x2fff).ram().share("spriteram");
	map(0x3000, 0x37ff).ram().w(FUNC(ddragon_state::ddragon_bgvideoram_w)).share("bgvideoram");
	map(0x3800, 0x3800).portr("P1");
	map(0x3801, 0x3801).portr("P2");
	map(0x3802, 0x3802).portr("EXTRA");
	map(0x3803, 0x3803).portr("DSW0");
	map(0x3804, 0x3804).portr("DSW1");
	map(0x3808, 0x3808).w(FUNC(ddragon_state::ddragon_bankswitch_w));
	map(0x3809, 0x3809).writeonly().share("scrollx_lo");
	map(0x380a, 0x380a).writeonly().share("scrolly_lo");
	map(0x380b, 0x380f).rw(FUNC(ddragon_state::ddragon_interrupt_r), FUNC(ddragon_state::ddragon_interrupt_w));
	map(0x3c00, 0x3dff).ram().w(m_palette, FUNC(palette_device::write8)).share("palette");
	map(0x3e00, 0x3fff).ram().w(m_palette, FUNC(palette_device::write8_ext)).share("palette_ext");
	map(0x4000, 0x7fff).bankr("mainbank");
	map(0x8000, 0xffff).rom();
}


/*************************************
 *
 *  Sub CPU memory maps
 *
 *************************************/

void ddragon_state::sub_map(address_map &map)
{
	map(0x8000, 0x81ff).ram().share("comram");
}

void ddragon_state::sub_6309_map(address_map &map)
{
	map(0x0005, 0x0005).nopw();
	map(0x0016, 0x0016).nopw();
	map(0x0017, 0x0017).w(FUNC(ddragon_state::sub_port6_w));
	map(0x0020, 0x0fff).ram();
	map(0x8000, 0x81ff).ram().share("comram");
	map(0xc000, 0xffff).rom();
}

void ddragon_state::sub_6809_map(address_map &map) // TODO: everything
{
	map(0x8000, 0xffff).rom().region("sub", 0);
}

void ddragon_state::ddragonba_sub_map(address_map &map)
{
	map(0x0100, 0x0fff).ram();
	map(0x8000, 0x81ff).ram().share("comram");
	map(0xc000, 0xffff).rom();
}

void ddragon_state::dd2_sub_map(address_map &map)
{
	map(0x0000, 0xbfff).rom();
	map(0xc000, 0xc3ff).ram().share("comram");
	map(0xd000, 0xd000).w(FUNC(ddragon_state::ddragon2_sub_irq_ack_w));
	map(0xe000, 0xe000).w(FUNC(ddragon_state::ddragon2_sub_irq_w));
}


/*************************************
 *
 *  Sound CPU memory maps
 *
 *************************************/

void ddragon_state::sound_map(address_map &map)
{
	map(0x0000, 0x0fff).ram();
	map(0x1000, 0x1000).r(m_soundlatch, FUNC(generic_latch_8_device::read));
	map(0x1800, 0x1800).r(FUNC(ddragon_state::dd_adpcm_status_r));
	map(0x2800, 0x2801).rw("fmsnd", FUNC(ym2151_device::read), FUNC(ym2151_device::write));
	map(0x3800, 0x3807).w(FUNC(ddragon_state::dd_adpcm_w));
	map(0x8000, 0xffff).rom();
}

void ddragon_state::ddragon6809_sound_map(address_map &map) // TODO: everything
{
	// 2x YM2203, 2xMSM5205
	map(0x8000, 0xffff).rom();
}

void ddragon_state::dd2_sound_map(address_map &map)
{
	map(0x0000, 0x7fff).rom();
	map(0x8000, 0x87ff).ram();
	map(0x8800, 0x8801).rw("fmsnd", FUNC(ym2151_device::read), FUNC(ym2151_device::write));
	map(0x9800, 0x9800).rw("oki", FUNC(okim6295_device::read), FUNC(okim6295_device::write));
	map(0xa000, 0xa000).r(m_soundlatch, FUNC(generic_latch_8_device::read));
}


/*************************************
 *
 *  Input ports
 *
 *************************************/














/*************************************
 *
 *  Graphics layouts
 *
 *************************************/


static const gfx_layout char_layout =
{
	8,8,
	RGN_FRAC(1,1),
	4,
	{ STEP4(0,2) },
	{ 1, 0, 8*8+1, 8*8+0, 16*8+1, 16*8+0, 24*8+1, 24*8+0 },
	{ STEP8(0,8) },
	32*8
};

static const gfx_layout tile_layout =
{
	16,16,
	RGN_FRAC(1,2),
	4,
	{ RGN_FRAC(1,2)+0, RGN_FRAC(1,2)+4, 0, 4 },
	{ 3, 2, 1, 0, 16*8+3, 16*8+2, 16*8+1, 16*8+0,
			32*8+3, 32*8+2, 32*8+1, 32*8+0, 48*8+3, 48*8+2, 48*8+1, 48*8+0 },
	{ STEP16(0,8) },
	64*8
};


static GFXDECODE_START( gfx_ddragon )
	GFXDECODE_ENTRY( "gfx1", 0, char_layout,   0, 8 )   /* colors   0-127 */
	GFXDECODE_ENTRY( "gfx2", 0, tile_layout, 128, 8 )   /* colors 128-255 */
	GFXDECODE_ENTRY( "gfx3", 0, tile_layout, 256, 8 )   /* colors 256-383 */
GFXDECODE_END

/*************************************
 *
 *  Machine drivers
 *
 *************************************/

void ddragon_state::ddragon(machine_config &config)
{
	/* basic machine hardware */
	HD6309E(config, m_maincpu, MAIN_CLOCK / 4); /* HD63C09EP, 3 MHz */
	m_maincpu->set_addrmap(AS_PROGRAM, &ddragon_state::ddragon_map);
	TIMER(config, "scantimer").configure_scanline(FUNC(ddragon_state::ddragon_scanline), "screen", 0, 1);

	hd63701y0_cpu_device &subcpu(HD63701Y0(config, m_subcpu, MAIN_CLOCK / 2));  /* HD63701Y0P, 6 MHz / 4 internally */
	subcpu.set_addrmap(AS_PROGRAM, &ddragon_state::sub_map);
	subcpu.out_p6_cb().set(FUNC(ddragon_state::sub_port6_w));

	MC6809(config, m_soundcpu, MAIN_CLOCK / 2); /* HD68A09P, 6 MHz / 4 internally */
	m_soundcpu->set_addrmap(AS_PROGRAM, &ddragon_state::sound_map);

	config.set_maximum_quantum(attotime::from_hz(60000)); /* heavy interleaving to sync up sprite<->main CPUs */

	/* video hardware */
	GFXDECODE(config, m_gfxdecode, m_palette, gfx_ddragon);
	PALETTE(config, m_palette).set_format(palette_device::xBGR_444, 512);

	SCREEN(config, m_screen, SCREEN_TYPE_RASTER);
	m_screen->set_raw(PIXEL_CLOCK, 384, 0, 256, 272, 0, 240);
	m_screen->set_screen_update(FUNC(ddragon_state::screen_update_ddragon));
	m_screen->set_palette(m_palette);

	/* sound hardware */
	SPEAKER(config, "mono").front_center();

	GENERIC_LATCH_8(config, m_soundlatch);
	m_soundlatch->data_pending_callback().set_inputline(m_soundcpu, M6809_IRQ_LINE);

	ym2151_device &fmsnd(YM2151(config, "fmsnd", SOUND_CLOCK));
	fmsnd.irq_handler().set_inputline(m_soundcpu, M6809_FIRQ_LINE);
	fmsnd.add_route(0, "mono", 0.60);
	fmsnd.add_route(1, "mono", 0.60);

	MSM5205(config, m_adpcm[0], MAIN_CLOCK / 32);
	m_adpcm[0]->vck_legacy_callback().set(FUNC(ddragon_state::dd_adpcm_int_1));   /* interrupt function */
	m_adpcm[0]->set_prescaler_selector(msm5205_device::S48_4B);  /* 8kHz */
	m_adpcm[0]->add_route(ALL_OUTPUTS, "mono", 0.50);

	MSM5205(config, m_adpcm[1], MAIN_CLOCK / 32);
	m_adpcm[1]->vck_legacy_callback().set(FUNC(ddragon_state::dd_adpcm_int_2));   /* interrupt function */
	m_adpcm[1]->set_prescaler_selector(msm5205_device::S48_4B);  /* 8kHz */
	m_adpcm[1]->add_route(ALL_OUTPUTS, "mono", 0.50);
}

void ddragon_state::ddragonb(machine_config &config)
{
	ddragon(config);

	/* basic machine hardware */
	HD6309E(config.replace(), m_subcpu, MAIN_CLOCK / 8);  /* 1.5MHz; labeled "ENC EL1200AR" on one PCB */
	m_subcpu->set_addrmap(AS_PROGRAM, &ddragon_state::sub_6309_map);
}

void ddragon_state::ddragonba(machine_config &config)
{
	ddragon(config);

	/* basic machine hardware */
	m6803_cpu_device &sub(M6803(config.replace(), "sub", MAIN_CLOCK / 2));  // 6MHz / 4 internally
	sub.set_addrmap(AS_PROGRAM, &ddragon_state::ddragonba_sub_map);
	sub.out_p2_cb().set(FUNC(ddragon_state::ddragonba_port_w));
}


/*
3x EF68B09EP (main)
2x YM2203C (sound)
2x OKI M5202 (sound)
2x Y3014B (sound)
2x LM324N (sound)
1x TDA2003 (sound)
1x oscillator 20.000 near sound section
1x oscillator 24.575 (24.000 on another PCB) near main and sub CPU
1x orange resonator CSB445E (CSB500E on another PCB)
*/
void ddragon_state::ddragon6809(machine_config &config)
{
	/* basic machine hardware */
	MC6809E(config, m_maincpu, 24_MHz_XTAL / 16); // divisor not verified
	m_maincpu->set_addrmap(AS_PROGRAM, &ddragon_state::ddragon_map);
	TIMER(config, "scantimer").configure_scanline(FUNC(ddragon_state::ddragon_scanline), "screen", 0, 1);

	MC6809E(config, m_subcpu, 24_MHz_XTAL / 16); // divisor not verified
	m_subcpu->set_addrmap(AS_PROGRAM, &ddragon_state::sub_6809_map);

	MC6809E(config, m_soundcpu, 20_MHz_XTAL / 12); // divisor not verified
	m_soundcpu->set_addrmap(AS_PROGRAM, &ddragon_state::ddragon6809_sound_map);

	config.set_maximum_quantum(attotime::from_hz(60000)); /* heavy interleaving to sync up sprite<->main CPUs */

	/* video hardware */
	GFXDECODE(config, m_gfxdecode, m_palette, gfx_ddragon);
	PALETTE(config, m_palette).set_format(palette_device::xBGR_444, 512);

	SCREEN(config, m_screen, SCREEN_TYPE_RASTER);
	m_screen->set_raw(PIXEL_CLOCK, 384, 0, 256, 272, 0, 240);
	m_screen->set_screen_update(FUNC(ddragon_state::screen_update_ddragon));
	m_screen->set_palette(m_palette);

	/* sound hardware */
	SPEAKER(config, "mono").front_center();

	GENERIC_LATCH_8(config, m_soundlatch);
	m_soundlatch->data_pending_callback().set_inputline(m_soundcpu, M6809_IRQ_LINE);

	ym2203_device &ym1(YM2203(config, "ym1", 20_MHz_XTAL / 6)); // divisor not verified
	ym1.add_route(ALL_OUTPUTS, "mono", 0.60);

	ym2203_device &ym2(YM2203(config, "ym2", 20_MHz_XTAL / 6)); // divisor not verified
	ym2.add_route(ALL_OUTPUTS, "mono", 0.60);

	MSM5205(config, m_adpcm[0], 500_kHz_XTAL);
	m_adpcm[0]->vck_legacy_callback().set(FUNC(ddragon_state::dd_adpcm_int_1));   /* interrupt function */
	m_adpcm[0]->set_prescaler_selector(msm5205_device::S48_4B);  /* 8kHz */
	m_adpcm[0]->add_route(ALL_OUTPUTS, "mono", 0.50);

	MSM5205(config, m_adpcm[1], 500_kHz_XTAL);
	m_adpcm[1]->vck_legacy_callback().set(FUNC(ddragon_state::dd_adpcm_int_2));   /* interrupt function */
	m_adpcm[1]->set_prescaler_selector(msm5205_device::S48_4B);  /* 8kHz */
	m_adpcm[1]->add_route(ALL_OUTPUTS, "mono", 0.50);
}

void ddragon_state::ddragon2(machine_config &config)
{
	/* basic machine hardware */
	HD6309E(config, m_maincpu, MAIN_CLOCK / 4); /* HD63C09EP, 3 MHz */
	m_maincpu->set_addrmap(AS_PROGRAM, &ddragon_state::dd2_map);
	TIMER(config, "scantimer").configure_scanline(FUNC(ddragon_state::ddragon_scanline), "screen", 0, 1);

	Z80(config, m_subcpu, MAIN_CLOCK / 3);      /* 4 MHz */
	m_subcpu->set_addrmap(AS_PROGRAM, &ddragon_state::dd2_sub_map);

	Z80(config, m_soundcpu, 3579545);
	m_soundcpu->set_addrmap(AS_PROGRAM, &ddragon_state::dd2_sound_map);

	config.set_maximum_quantum(attotime::from_hz(60000)); /* heavy interleaving to sync up sprite<->main CPUs */

	/* video hardware */
	GFXDECODE(config, m_gfxdecode, m_palette, gfx_ddragon);
	PALETTE(config, m_palette).set_format(palette_device::xBGR_444, 512);

	SCREEN(config, m_screen, SCREEN_TYPE_RASTER);
	m_screen->set_raw(PIXEL_CLOCK, 384, 0, 256, 272, 0, 240);
	m_screen->set_screen_update(FUNC(ddragon_state::screen_update_ddragon));
	m_screen->set_palette(m_palette);

	/* sound hardware */
	SPEAKER(config, "mono").front_center();

	GENERIC_LATCH_8(config, m_soundlatch);
	m_soundlatch->data_pending_callback().set_inputline(m_soundcpu, INPUT_LINE_NMI);

	ym2151_device &fmsnd(YM2151(config, "fmsnd", SOUND_CLOCK));
	fmsnd.irq_handler().set_inputline(m_soundcpu, 0);
	fmsnd.add_route(0, "mono", 0.60);
	fmsnd.add_route(1, "mono", 0.60);

	okim6295_device &oki(OKIM6295(config, "oki", 1056000, okim6295_device::PIN7_HIGH)); // clock frequency & pin 7 verified on bootleg PCB by Jose Tejada
	oki.add_route(ALL_OUTPUTS, "mono", 0.20);
}



/*************************************
 *
 *  ROM definitions
 *
 *************************************/












/* this is a well known italian bootleg of Double Dragon it can be identified by the following gameplay trait
 -- The Boss of level 4 is coloured like level 1 and 5 instead of green, and is invulnerable to rocks attack.

 in terms of code the game code has been heavily modified, banking writes appear to have been removed, and
 the graphic roms are all scrambled.  The game also runs on 3x M6809 rather than the original CPUs.

 */

/*
CPU

3x EF68B09EP (main)
2x YM2203C (sound)
2x OKI M5202 (sound)
2x Y3014B (sound)
2x LM324N (sound)
1x TDA2003 (sound)
1x oscillator 20.000
1x oscillator 24.575 (24.000 on another PCB)
1x orange resonator CSB445E (CSB500E on another PCB)

ROMs

12x 27C512 (1-12)
9x 27256 (13-21)
2x AM27S21PC
1x N82S123N
1x AM27S29PC
1x PAL16r4
1x PAL16R6

Note

1x JAMMA edge connector
1x trimmer (volume)
2x 8x2 switches dip

*/












/* the only differences with this set are 2x graphic roms, and the sound program.
   this version uses the sound program from double dragon, and as this configuration has been found on at least
   4 boards it's likely that the updated sound rom in the parent set was only shipped with the 'game room'
   version of the game */









/*************************************
 *
 *  Driver-specific initialization
 *
 *************************************/

void ddragon_state::init_ddragon()
{
	m_sprite_irq = INPUT_LINE_NMI;
	m_technos_video_hw = 0;
}


void ddragon_state::init_ddragon2()
{
	m_sprite_irq = INPUT_LINE_NMI;
	m_technos_video_hw = 2;
}





void ddragon_state::init_ddragon6809()
{
	uint8_t *src = memregion("chars")->base();
	uint8_t *dst = memregion("gfx1")->base();

	for (int i = 0; i < 0x8000; i++)
	{
		switch (i & 0x18)
		{
			case 0x00: dst[i] = src[(i & ~0x18) | 0x18]; break;
			case 0x08: dst[i] = src[(i & ~0x18) | 0x00]; break;
			case 0x10: dst[i] = src[(i & ~0x18) | 0x08]; break;
			case 0x18: dst[i] = src[(i & ~0x18) | 0x10]; break;
		}
	}

	m_sprite_irq = INPUT_LINE_NMI;
	m_technos_video_hw = 0;
}



/*************************************
 *
 *  Game drivers
 *
 *************************************/



/* these were conversions of double dragon */

/* these run on their own board, but are basically the same game. Toffy even has 'dangerous dungeons' text in it */

