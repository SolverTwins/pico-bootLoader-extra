// license:BSD-3-Clause
// copyright-holders:Nicola Salmoria
/***************************************************************************

  taitosj.cpp

  Functions to emulate the video hardware of the machine.

***************************************************************************/

#include "emu.h"
#include "video/resnet.h"
#include "taitosj.h"


#define GLOBAL_FLIP_X           (*m_video_mode & 0x01)
#define GLOBAL_FLIP_Y           (*m_video_mode & 0x02)
#define SPRITE_RAM_PAGE_OFFSET  ((*m_video_mode & 0x04) ? 0x80 : 0x00)
#define SPRITES_ON              (*m_video_mode & 0x80)
#define TRANSPARENT_PEN         (0x40)



static const int layer_enable_mask[3] = { 0x10, 0x20, 0x40 };


/***************************************************************************

  I call the three layers with the conventional names "front", "middle" and
  "back", because that's their default order, but they can be arranged,
  together with the sprites, in any order. The priority is selected by
  register 0xd300, which works as follow:

  bits 0-3 go to A4-A7 of a 256x4 PROM
  bit 4 selects D0/D1 or D2/D3 of the PROM
  bit 5-7 n.c.
  A0-A3 of the PROM is fed with a mask of the inactive layers
  (i.e. all-zero) in the order sprites-front-middle-back
  the 2-bit code which comes out from the PROM selects the layer
  to display.

  Here is a dump of one of these PROMs; on the right is the resulting order
  (s = sprites f = front m = middle b = back). Note that, in theory, the
  PROM could encode some really funky priority schemes which couldn't be
  reconducted to the simple layer order given here. Luckily, none of the
  games seem to do that. Actually, all of them seem to use the same PROM,
  with the exception of Wild Western.

                                                        d300 pri    d300 pri
  00: 08 09 08 0A 00 05 00 0F 08 09 08 0A 00 05 00 0F |  00  sfmb    10  msfb
  10: 08 09 08 0B 00 0D 00 0F 08 09 08 0A 00 05 00 0F |  01  sfbm    11  msbf
  20: 08 0A 08 0A 04 05 00 0F 08 0A 08 0A 04 05 00 0F |  02  smfb    12  mfsb
  30: 08 0A 08 0A 04 07 0C 0F 08 0A 08 0A 04 05 00 0F |  03  smbf    13  mfbs
  40: 08 0B 08 0B 0C 0F 0C 0F 08 09 08 0A 00 05 00 0F |  04  sbfm    14  mbsf
  50: 08 0B 08 0B 0C 0F 0C 0F 08 0A 08 0A 04 05 00 0F |  05  sbmf    15  mbfs
  60: 0D 0D 0C 0E 0D 0D 0C 0F 01 05 00 0A 01 05 00 0F |  06  fsmb    16  bsfm
  70: 0D 0D 0C 0F 0D 0D 0C 0F 01 09 00 0A 01 05 00 0F |  07  fsbm    17  bsmf
  80: 0D 0D 0E 0E 0D 0D 0C 0F 05 05 02 0A 05 05 00 0F |  08  fmsb    18  bfsm
  90: 0D 0D 0E 0E 0D 0D 0F 0F 05 05 0A 0A 05 05 00 0F |  09  fmbs    19  bfms
  A0: 0D 0D 0F 0F 0D 0D 0F 0F 09 09 08 0A 01 05 00 0F |  0A  fbsm    1A  bmsf
  B0: 0D 0D 0F 0F 0D 0D 0F 0F 09 09 0A 0A 05 05 00 0F |  0B  fbms    1B  bmfs
  C0: 0F 0F 0F 0F 0F 0F 0F 0F 0F 0F 0F 0F 0F 0F 0F 0F |  0C   -      1C   -
  D0: 0F 0F 0F 0F 0F 0F 0F 0F 0F 0F 0F 0F 0F 0F 0F 0F |  0D   -      1D   -
  E0: 0F 0F 0F 0F 0F 0F 0F 0F 0F 0F 0F 0F 0F 0F 0F 0F |  0E   -      1E   -
  F0: 0F 0F 0F 0F 0F 0F 0F 0F 0F 0F 0F 0F 0F 0F 0F 0F |  0F   -      1F   -

***************************************************************************/



/***************************************************************************

  Convert the color PROMs into a more useable format.

  The Taito games don't have a color PROM. They use RAM to dynamically
  create the palette. The resolution is 9 bit (3 bits per gun).

  The RAM is connected to the RGB output this way:

  bit 0 -- inverter -- 270 ohm resistor  -- RED
  bit 7 -- inverter -- 470 ohm resistor  -- RED
        -- inverter -- 1  kohm resistor  -- RED
        -- inverter -- 270 ohm resistor  -- GREEN
        -- inverter -- 470 ohm resistor  -- GREEN
        -- inverter -- 1  kohm resistor  -- GREEN
        -- inverter -- 270 ohm resistor  -- BLUE
        -- inverter -- 470 ohm resistor  -- BLUE
  bit 0 -- inverter -- 1  kohm resistor  -- BLUE

***************************************************************************/

void taitosj_state::set_pens()
{
	static const int resistances[3] = { 1000, 470, 270 };
	double rweights[3], gweights[3], bweights[3];

	// compute the color output resistor weights
	compute_resistor_weights(0, 255, -1.0,
			3, resistances, rweights, 0, 0,
			3, resistances, gweights, 0, 0,
			3, resistances, bweights, 0, 0);

	for (int i = 0; i < 0x40; i++)
	{
		// red component
		int val = m_paletteram[(i << 1) | 0x01];
		int bit0 = (~val >> 6) & 0x01;
		int bit1 = (~val >> 7) & 0x01;
		val = m_paletteram[(i << 1) | 0x00];
		int bit2 = (~val >> 0) & 0x01;
		int r = combine_weights(rweights, bit0, bit1, bit2);

		// green component
		val = m_paletteram[(i << 1) | 0x01];
		bit0 = (~val >> 3) & 0x01;
		bit1 = (~val >> 4) & 0x01;
		bit2 = (~val >> 5) & 0x01;
		int g = combine_weights(gweights, bit0, bit1, bit2);

		// blue component
		val = m_paletteram[(i << 1) | 0x01];
		bit0 = (~val >> 0) & 0x01;
		bit1 = (~val >> 1) & 0x01;
		bit2 = (~val >> 2) & 0x01;
		int b = combine_weights(bweights, bit0, bit1, bit2);

		m_palette->set_pen_color(i, rgb_t(r, g, b));
	}
}

/***************************************************************************

  Start the video hardware emulation.

***************************************************************************/

void taitosj_state::compute_draw_order()
{
	uint8_t *color_prom = memregion("proms")->base();

	/* do a simple conversion of the PROM into layer priority order. Note that
	   this is a simplification, which assumes the PROM encodes a sensible priority
	   scheme. */
	for (int i = 0; i < 32; i++)
	{
		int mask = 0;   /* start with all four layers active, so we'll get the highest
		                   priority one in the first loop */
		for (int j = 3; j >= 0; j--)
		{
			int data = color_prom[0x10 * (i & 0x0f) + mask] & 0x0f;

			if (i & 0x10)
				data = data >> 2;
			else
				data = data & 0x03;

			mask |= (1 << data);    /* in next loop, we'll see which of the remaining
			                           layers has top priority when this one is transparent */
			m_draw_order[i][j] = data;
		}
	}
}

void taitosj_state::device_post_load()
{
	m_gfxdecode->gfx(0)->mark_all_dirty();
	m_gfxdecode->gfx(1)->mark_all_dirty();
	m_gfxdecode->gfx(2)->mark_all_dirty();
	m_gfxdecode->gfx(3)->mark_all_dirty();
}

void taitosj_state::video_start()
{
	m_gfxdecode->gfx(0)->set_source(m_characterram);
	m_gfxdecode->gfx(1)->set_source(m_characterram);
	m_gfxdecode->gfx(2)->set_source(m_characterram + 0x1800);
	m_gfxdecode->gfx(3)->set_source(m_characterram + 0x1800);

	compute_draw_order();
}



uint8_t taitosj_state::gfxrom_r()
{
	uint8_t ret;

	offs_t offs = m_gfxpointer[0] | (m_gfxpointer[1] << 8);

	if (offs < 0x8000)
		ret = m_gfx[offs];
	else
		ret = 0;

	offs = offs + 1;

	m_gfxpointer[0] = offs & 0xff;
	m_gfxpointer[1] = offs >> 8;

	return ret;
}



void taitosj_state::characterram_w(offs_t offset, uint8_t data)
{
	if (m_characterram[offset] != data)
	{
		if (offset < 0x1800)
		{
			m_gfxdecode->gfx(0)->mark_dirty((offset / 8) & 0xff);
			m_gfxdecode->gfx(1)->mark_dirty((offset / 32) & 0x3f);
		}
		else
		{
			m_gfxdecode->gfx(2)->mark_dirty((offset / 8) & 0xff);
			m_gfxdecode->gfx(3)->mark_dirty((offset / 32) & 0x3f);
		}

		m_characterram[offset] = data;
	}
}

void taitosj_state::junglhbr_characterram_w(offs_t offset, uint8_t data)
{
	characterram_w(offset, data ^ 0xfc);
}


void taitosj_state::collision_reg_clear_w(uint8_t data)
{
	m_collision_reg[0] = 0;
	m_collision_reg[1] = 0;
	m_collision_reg[2] = 0;
	m_collision_reg[3] = 0;
}


inline int taitosj_state::get_sprite_xy(uint8_t which, uint8_t* sx, uint8_t* sy)
{
	offs_t offs = which * 4;

	*sx = m_spriteram[SPRITE_RAM_PAGE_OFFSET + offs + 0] - 1;
	*sy = 240 - m_spriteram[SPRITE_RAM_PAGE_OFFSET + offs + 1];

	return (*sy < 240);
}


inline gfx_element *taitosj_state::get_sprite_gfx_element(uint8_t which)
{
	offs_t offs = which * 4;

	return m_gfxdecode->gfx((m_spriteram[SPRITE_RAM_PAGE_OFFSET + offs + 3] & 0x40) ? 3 : 1);
}


/* The picture comes in strips here and nothing is kept between frames: the
 * layers are read straight from the tile RAM through their scroll, and the
 * collisions are worked out once a frame, at the vertical blanking, from the
 * tiles and the sprites instead of from bitmaps. The screen is never flipped. */
static inline int gpix(gfx_element *g, u32 code, int x, int y) { g->fresh(code); return (g->m_data[code * g->m_words + y * g->m_wpr + (x >> 3)] >> ((x & 7) * 4)) & 15; }
struct sprite_ { gfx_element *g; u32 code; int fx, fy; int at(int x, int y) const { return gpix(g, code, fx ? 15 - x : x, fy ? 15 - y : y); } };
/* upside down in both senses is what the games for a monitor mounted the other way round do: they are given as ROT0 here, so only the offsets change */
#define TURNED ((*m_video_mode & 3) == 3)
#define SPR(w) sprite_{get_sprite_gfx_element(w), u32(m_spriteram[SPRITE_RAM_PAGE_OFFSET + (w) * 4 + 3] & 0x3f), m_spriteram[SPRITE_RAM_PAGE_OFFSET + (w) * 4 + 2] & 1, m_spriteram[SPRITE_RAM_PAGE_OFFSET + (w) * 4 + 2] & 2}

int taitosj_state::check_sprite_sprite_bitpattern(int sx1, int sy1, int which1, int sx2, int sy2, int which2)
{
	const sprite_ a = SPR(which1), b = SPR(which2); const int dx = sx2 - sx1, dy = sy2 - sy1; /* b's place in a */
	for (int y = std::max(0, dy); y < std::min(16, 16 + dy); y++) for (int x = std::max(0, dx); x < std::min(16, 16 + dx); x++) if (a.at(x, y) && b.at(x - dx, y - dy)) return 1;
	return 0;
}

void taitosj_state::check_sprite_sprite_collision()
{
	if (!SPRITES_ON) return;
	for (int which1 = 0; which1 < 0x20; which1++)
	{
		uint8_t sx1, sy1; if ((which1 >= 0x10) && (which1 <= 0x17)) continue; if (!get_sprite_xy(which1, &sx1, &sy1)) continue;
		for (int which2 = which1 + 1; which2 < 0x20; which2++)
		{
			uint8_t sx2, sy2; if ((which2 >= 0x10) && (which2 <= 0x17)) continue; if (!get_sprite_xy(which2, &sx2, &sy2)) continue;
			if ((abs((int8_t)sx1 - (int8_t)sx2) < 16) && (abs((int8_t)sy1 - (int8_t)sy2) < 16))
			{
				/* mark sprite as collided; only the sprite with the higher number is, but for the last one */
				if (!check_sprite_sprite_bitpattern(sx1, sy1, which1, sx2, sy2, which2)) continue;
				const int w = which2 == 0x1f ? which1 : which2; int reg = w >> 3; if (reg == 3) reg = 2; m_collision_reg[reg] |= (1 << (w & 0x07));
			}
		}
	}
}

void taitosj_state::layer_scroll(int which)
{
	static const int fudge1[3] = { 3,  1, -1 }, fudge2[3] = { 8, 10, 12 };
	const int fine = ((m_scroll[2 * which] + fudge1[which]) & 7) + fudge2[which]; m_sx[which] = -(m_scroll[2 * which] & 0xf8) + (TURNED ? -fine : fine);
	for (int i = 0; i < 32; i++) m_sy[which][i] = -m_colscrolly[32 * which + i] - m_scroll[2 * which + 1];
}
/* what a layer shows at a place of the screen */
inline int taitosj_state::layer_pixel(int which, int x, int y)
{
	int px, py;
	if (m_kik)
	{
		py = (y - m_scroll[2 * which + 1]) & 255; if (!py) return 0;
		const int sc = which == 0 ? 0 : 0xff - m_kikstart_scrollram[(which - 1) * 0x100 + py - 1] - ((m_scroll[2 * which] - (which == 1 ? 0x10 : 0x12)) & 0xff); px = (x - sc) & 255;
	}
	else { px = (x - m_sx[which]) & 255; py = (y - m_sy[which][px >> 3]) & 255; }
	gfx_element *g = m_gfxdecode->gfx((which == 0 ? m_colorbank[0] & 0x08 : which == 1 ? m_colorbank[0] & 0x80 : m_colorbank[1] & 0x08) ? 2 : 0);
	return gpix(g, m_videoram[which][(py >> 3) * 32 + (px >> 3)], px & 7, py & 7);
}

void taitosj_state::vblank(int state)
{
	if (!state) return;
	for (int k = 0; k < 3; k++) layer_scroll(k);
	check_sprite_sprite_collision(); if (!SPRITES_ON) return;
	for (int which = 0; which < 0x20; which++)
	{
		uint8_t sx, sy; if ((which >= 0x10) && (which <= 0x17)) continue; if (!get_sprite_xy(which, &sx, &sy)) continue;
		int want = 0; for (int k = 0; k < 3; k++) if ((*m_video_mode & layer_enable_mask[k]) && !(m_collision_reg[3] & (1 << k))) want |= 1 << k; if (!want) break;
		const sprite_ s = SPR(which); const int o = TURNED ? 2 : 0;
		for (int y = 0; y < 16 && sy + y < 256; y++) for (int x = 0; x < 16 && sx + x < 256; x++) if (s.at(x, y))
			for (int k = 0; k < 3; k++) if ((want & (1 << k)) && layer_pixel(k, sx + o + x, sy - o + y)) { m_collision_reg[3] |= 1 << k; want &= ~(1 << k); }
	}
}

void taitosj_state::draw_sprites(bitmap_ind16 &bitmap)
{
	/* four pixels are missing from the sides, as on the real board */
	const rectangle area(0*8+3, 32*8-1-1, 2*8, 30*8-1); if (!SPRITES_ON) return; const int o = TURNED ? 2 : 0;
	for (int sprite = 0x1f; sprite >= 0; sprite--)
	{
		uint8_t sx, sy; const int which = (sprite - 1) & 0x1f; /* the last one goes first */ const offs_t offs = which * 4; if ((which >= 0x10) && (which <= 0x17)) continue;
		if (!get_sprite_xy(which, &sx, &sy)) continue;
		const int code = m_spriteram[SPRITE_RAM_PAGE_OFFSET + offs + 3] & 0x3f, at = m_spriteram[SPRITE_RAM_PAGE_OFFSET + offs + 2], color = 2 * ((m_colorbank[1] >> 4) & 0x03) + ((at >> 2) & 0x01);
		gfx_element *g = get_sprite_gfx_element(which); g->transpen(bitmap, area, code, color, at & 1, at & 2, sx + o, sy - o, 0); if (sx + o > 240) g->transpen(bitmap, area, code, color, at & 1, at & 2, sx + o - 0x100, sy - o, 0);
	}
}

uint32_t taitosj_state::screen_update(screen_device &screen, bitmap_ind16 &bitmap, const rectangle &cliprect)
{
	if (cliprect.min_y <= screen.visible_area().min_y) { set_pens(); for (int k = 0; k < 3; k++) layer_scroll(k); }
	bitmap.fill(8 * (m_colorbank[1] & 0x07), cliprect);
	for (int i = 0; i < 4; i++)
	{
		int which = m_draw_order[*m_video_priority & 0x1f][i]; if (which == 0) { draw_sprites(bitmap); continue; } which--;
		if (!(*m_video_mode & layer_enable_mask[which])) continue;
		gfx_element *g = m_gfxdecode->gfx((which == 0 ? m_colorbank[0] & 0x08 : which == 1 ? m_colorbank[0] & 0x80 : m_colorbank[1] & 0x08) ? 2 : 0); const int colour = which == 0 ? m_colorbank[0] & 7 : which == 1 ? (m_colorbank[0] >> 4) & 7 : m_colorbank[1] & 7;
		const u32 base = g->m_palbase + g->colorbase() + colour * 8; const uint8_t *vr = m_videoram[which]; const int w = cliprect.max_x + 1;
		if (m_kik) { for (int y = cliprect.min_y; y <= cliprect.max_y; y++) { u16 *d = &bitmap.pix(y); for (int x = cliprect.min_x; x < w; x++) if (const int p = layer_pixel(which, x, y)) d[x] = u16(base + p); } continue; }
		for (int x = cliprect.min_x; x < w;)
		{
			const int px = (x - m_sx[which]) & 255, n = std::min(8 - (px & 7), w - x), sy = m_sy[which][px >> 3];
			for (int y = cliprect.min_y; y <= cliprect.max_y; y++)
			{
				const int py = (y - sy) & 255; const u32 code = vr[(py >> 3) * 32 + (px >> 3)]; g->fresh(code);
				u32 v = g->m_data[code * g->m_words + (py & 7) * g->m_wpr] >> ((px & 7) * 4); if (!v) continue;
				u16 *d = &bitmap.pix(y, x); for (int k = 0; k < n; k++, v >>= 4) if (v & 15) d[k] = u16(base + (v & 15));
			}
			x += n;
		}
	}
	return 0;
}

uint32_t taitosj_state::screen_update_kikstart(screen_device &screen, bitmap_ind16 &bitmap, const rectangle &cliprect)
{
	m_kik = true; return screen_update(screen, bitmap, cliprect);
}
