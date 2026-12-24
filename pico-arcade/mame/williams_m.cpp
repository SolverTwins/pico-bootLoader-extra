// license:BSD-3-Clause
// copyright-holders:Aaron Giles
/***************************************************************************

    Williams 6809 system

***************************************************************************/

#include "emu.h"
#include "williams.h"


/*************************************
 *
 *  Older Williams interrupts
 *
 *************************************/

TIMER_DEVICE_CALLBACK_MEMBER(williams_state::va11_callback)
{
	int scanline = param;

	// must not fire at line 256
	if (scanline == 256)
		return;

	/* the IRQ signal comes into CB1, and is set to VA11 */
	m_pia[1]->cb1_w(BIT(scanline, 5));
}


TIMER_DEVICE_CALLBACK_MEMBER(williams_state::count240_callback)
{
	int scanline = param;

	// the COUNT240 signal comes into CA1, and is set to the logical AND of VA10-VA13
	m_pia[1]->ca1_w(scanline >= 240 ? 1 : 0);
}


/*************************************
 *
 *  Older Williams initialization
 *
 *************************************/

void williams_state::machine_start()
{
	/* configure the memory bank */
	m_mainbank->configure_entry(1, memregion("maincpu")->base() + 0x10000);
	m_mainbank->configure_entry(0, m_videoram);
	m_bankrom = memregion("maincpu")->base() + 0x10000;
}


/*************************************
 *
 *  Newer Williams interrupts
 *
 *************************************/


/*************************************
 *
 *  Newer Williams initialization
 *
 *************************************/


/*************************************
 *
 *  VRAM/ROM banking
 *
 *************************************/

void williams_state::vram_select_w(u8 data)
{
	/* VRAM/ROM banking from bit 0 */
	m_mainbank->set_entry(data & 0x01);

	/* cocktail flip from bit 1 */
	m_cocktail = data & 0x02;
}


/*************************************
 *
 *  Sound commands
 *
 *************************************/

TIMER_CALLBACK_MEMBER(williams_state::deferred_snd_cmd_w)
{
	m_pia[2]->portb_w(param);
	m_pia[2]->cb1_w((param == 0xff) ? 0 : 1);
}

void williams_state::snd_cmd_w(u8 data)
{
	/* the high two bits are set externally, and should be 1 */
	machine().scheduler().synchronize(timer_expired_delegate(FUNC(williams_state::deferred_snd_cmd_w),this), data | 0xc0);
}


/*
 *  Williams 49-way joystick
 *
 *  The joystick works on a 7x7 grid system:
 *
 *      + + + | + + +
 *      + + + | + + +
 *      + + + | + + +
 *      ------+------
 *      + + + | + + +
 *      + + + | + + +
 *      + + + | + + +
 *
 *  Each axis has 7 positions, reported as follows
 *  in 4 bits/axis:
 *
 *      0000 = left/up full
 *      0100 = left/up 2/3
 *      0110 = left/up 1/3
 *      0111 = center
 *      1011 = right/down 1/3
 *      1001 = right/down 2/3
 *      1000 = right/down full
 */

// mini-MAME: Defender and Stargate have buttons to thrust and to turn round.
// On a pad, left and right do it: the way the ship does not look turns it,
// and it flies there. The buttons are still there too.
u8 williams_state::ship_r()
{
	u8 v = ioport("IN0")->read();
	ioport_port *const port = ioport("PAD");
	u8 const pad = port ? port->read() & 3 : 0;
	if (pad == 1 || pad == 2)
	{
		u8 const way = m_videoram[m_facing];
		if (way == 0x03 || way == 0xfd)
		{
			v |= 0x02;
			if ((way == 0xfd) != (pad == 1) && (m_screen->frame_number() & 8))
				v |= 0x40;
		}
		else
			v |= pad == 1 ? 0x40 : 0x02;
	}
	return v;
}

u8 williams_state::port_0_49way_r()
{
	static const uint8_t translate49[7] = { 0x0, 0x4, 0x6, 0x7, 0xb, 0x9, 0x8 };
	return (translate49[ioport("49WAYX")->read() >> 4] << 4) | translate49[ioport("49WAYY")->read() >> 4];
}


/*************************************
 *
 *  CMOS access
 *
 *************************************/

void williams_state::cmos_w(offs_t offset, u8 data)
{
	/* only 4 bits are valid */
	m_nvram[offset] = data | 0xf0;
}


void bubbles_state::cmos_w(offs_t offset, u8 data)
{
	/* bubbles has additional CMOS for a full 8 bits */
	m_nvram[offset] = data;
}


/*************************************
 *
 *  Watchdog
 *
 *************************************/

void williams_state::watchdog_reset_w(u8 data)
{
	/* yes, the data bits are checked for this specific value */
	if (data == 0x39)
		m_watchdog->watchdog_reset();
}


/*************************************
 *
 *  Diagnostic controls
 *
 *************************************/


/*************************************
 *
 *  Defender-specific routines
 *
 *************************************/

void defender_state::machine_start()
{
	// mini-MAME: 1 to 9 are ROM; the rest, nothing
	uint8_t *const nothing = static_cast<uint8_t *>(mm_alloc(0x1000, MM_COLD));
	std::fill_n(nothing, 0x1000, 0);
	m_bankc000->configure_entries(0, 9, memregion("maincpu")->base() + 0x10000, 0x1000);
	for (int i = 9; i < 15; i++)
		m_bankc000->configure_entry(i, nothing);
}


void defender_state::machine_reset()
{
	bank_select_w(0);
}


void defender_state::video_control_w(u8 data)
{
	m_cocktail = data & 0x01;
}


void defender_state::bank_select_w(u8 data)
{
	data &= 0x0f;
	if (data)
		m_bankc000->set_entry(data - 1);
	m_viewc.select(data ? 1 : 0);
}


/*************************************
 *
 *  Mayday-specific routines
 *
 *************************************/


/*************************************
 *
 *  Sinistar-specific routines
 *
 *************************************/

void sinistar_state::vram_select_w(u8 data)
{
	/* low two bits are standard */
	williams_state::vram_select_w(data);

	/* window enable from bit 2 (clips to 0x7400) */
	m_blitter_window_enable = data & 0x04;
}


TIMER_CALLBACK_MEMBER(sinistar_state::cockpit_deferred_snd_cmd_w)
{
	m_pia[2]->portb_w(param);
	m_pia[2]->cb1_w((param == 0xff) ? 0 : 1);

	m_pia[3]->portb_w(param);
	m_pia[3]->cb1_w((param == 0xff) ? 0 : 1);
}


void sinistar_state::cockpit_snd_cmd_w(u8 data)
{
	/* the high two bits are set externally, and should be 1 */
	machine().scheduler().synchronize(timer_expired_delegate(FUNC(sinistar_state::cockpit_deferred_snd_cmd_w), this), data | 0xc0);
}


/*************************************
 *
 *  Blaster-specific routines
 *
 *************************************/


/*************************************
 *
 *  Williams 2nd-gen-specific routines
 *
 *************************************/


/*************************************
 *
 *  Turkey Shoot-specific routines
 *
 *************************************/


/*************************************
 *
 *  Joust 2-specific routines
 *
 *************************************/


