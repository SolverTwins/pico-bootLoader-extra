// license:BSD-3-Clause
// copyright-holders:Mirko Buffoni
/* mini-MAME: konami/tutankhm_v.cpp for the boards without a starfield (Juno
 * First), drawn as pens at the board's own width */
#include "emu.h"
#include "tutankhm.h"
#include "video/resnet.h"
#define RGB_MAXIMUM 224

void tutankhm_state::flip_screen_x_w(int state) { m_flipscreen_x = state; }
void tutankhm_state::flip_screen_y_w(int state) { m_flipscreen_y = state; }

uint32_t tutankhm_state::screen_update_tutankhm(screen_device &screen, bitmap_ind16 &bitmap, const rectangle &cliprect)
{
	int const xorx = m_flipscreen_x ? 255 : 0;
	int const xory = m_flipscreen_y ? 255 : 0;

	for (int y = cliprect.min_y; y <= cliprect.max_y; y++)
	{
		uint16_t *const dst = &bitmap.pix(y);

		for (int x = cliprect.min_x; x <= cliprect.max_x; x++)
		{
			uint8_t effx = x ^ xorx;
			uint8_t yscroll = (effx < 192 && m_scroll.found()) ? *m_scroll : 0;
			uint8_t effy = (y ^ xory) + yscroll;
			uint8_t vrambyte = m_videoram[effy * 128 + effx / 2];
			dst[x] = (vrambyte >> (4 * (effx % 2))) & 0x0f;
		}
	}
	return 0;
}

void tutankhm_state::video_start() { }
rgb_t tutankhm_state::raw_to_rgb_func(u32 raw)
{
	static const int rgb_resistances[3] = { 1000, 470, 220 };
	/*
	    Sprite/tilemap colors are mapped through a color PROM as follows:

	      bit 7 -- 220 ohm resistor  -- BLUE
	            -- 470 ohm resistor  -- BLUE
	            -- 220 ohm resistor  -- GREEN
	            -- 470 ohm resistor  -- GREEN
	            -- 1  kohm resistor  -- GREEN
	            -- 220 ohm resistor  -- RED
	            -- 470 ohm resistor  -- RED
	      bit 0 -- 1  kohm resistor  -- RED

	    Note that not all boards have this configuration. Namco PCBs may
	    have 330 ohm resistors instead of 220, but the default setup has
	    also been used by Namco.

	    In parallel with these resistors are a pair of 150 ohm and 100 ohm
	    resistors on each R,G,B component that are connected to the star
	    generator.

	    And in parallel with the whole mess are a set of 100 ohm resistors
	    on each R,G,B component that are enabled when a shell/missile is
	    enabled.

	    When computing weights, we use RGB_MAXIMUM as the maximum to give
	    headroom for stars and shells/missiles. This is not fully accurate,
	    but if we included all possible sources in parallel, the brightness
	    of the main game would be very low to allow for all the oversaturation
	    of the stars and shells/missiles.
	*/
	static double rweights[3], gweights[3], bweights[2]; /* mini-MAME: once */
	static bool done = false;
	if (!done)
	compute_resistor_weights(0, RGB_MAXIMUM, -1.0,
			3, &rgb_resistances[0], rweights, 470, 0,
			3, &rgb_resistances[0], gweights, 470, 0,
			2, &rgb_resistances[1], bweights, 470, 0);

	done = true;
	// decode the palette first

	uint8_t bit0, bit1, bit2;

	// red component
	bit0 = BIT(raw, 0);
	bit1 = BIT(raw, 1);
	bit2 = BIT(raw, 2);
	int const r = combine_weights(rweights, bit0, bit1, bit2);

	// green component
	bit0 = BIT(raw, 3);
	bit1 = BIT(raw, 4);
	bit2 = BIT(raw, 5);
	int const g = combine_weights(gweights, bit0, bit1, bit2);

	// blue component
	bit0 = BIT(raw, 6);
	bit1 = BIT(raw, 7);
	int const b = combine_weights(bweights, bit0, bit1);

	return rgb_t(r, g, b);
}

uint32_t tutankhm_state::screen_update_tutankhm_scramble(screen_device &screen, bitmap_ind16 &bitmap, const rectangle &cliprect) { return screen_update_tutankhm(screen, bitmap, cliprect); }

/* konami/tutankhm.cpp */
void tutankhm_state::vblank_irq(int state)
{
	/* flip flops cause the interrupt to be signalled every other frame */
	if (state)
	{
		m_irq_toggle ^= 1;
		if (m_irq_toggle && m_irq_enable)
			m_maincpu->set_input_line(0, ASSERT_LINE);
	}
}

void tutankhm_state::irq_enable_w(int state)
{
	m_irq_enable = state;
	if (!m_irq_enable)
		m_maincpu->set_input_line(0, CLEAR_LINE);
}

void tutankhm_state::coin_counter_1_w(int state)
{
	machine().bookkeeping().coin_counter_w(0, state);
}

void tutankhm_state::coin_counter_2_w(int state)
{
	machine().bookkeeping().coin_counter_w(1, state);
}

void tutankhm_state::machine_start()
{
	m_mainbank->configure_entries(0, 16, memregion("maincpu")->base() + 0x10000, 0x1000);


	save_item(NAME(m_irq_toggle));
	save_item(NAME(m_irq_enable));
	save_item(NAME(m_flipscreen_x));
	save_item(NAME(m_flipscreen_y));
	//rgb_t m_star_color[64];
	//std::unique_ptr<uint8_t[]> m_stars;
	save_item(NAME(m_stars_enabled));
	save_item(NAME(m_stars_blink_state));
	save_item(NAME(m_star_mode));
}

void tutankhm_state::machine_reset()
{
	m_irq_toggle = 0;
}

