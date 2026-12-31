// license:BSD-3-Clause
// copyright-holders:smf, Nicola Salmoria, Couriersud
// thanks-to: Marc Lafontaine
/***************************************************************************

  video.c

  Functions to emulate the video hardware of the machine.

***************************************************************************/

#include "emu.h"
#include "popeye.h"

/***************************************************************************

  Convert the color PROMs into a more useable format.

  Popeye has four color PROMS:
  - 32x8 char palette
  - 32x8 background palette
  - two 256x4 sprite palette

  The char and sprite PROMs are connected to the RGB output this way:

  bit 7 -- 220 ohm resistor  -- BLUE (inverted)
        -- 470 ohm resistor  -- BLUE (inverted)
        -- 220 ohm resistor  -- GREEN (inverted)
        -- 470 ohm resistor  -- GREEN (inverted)
        -- 1  kohm resistor  -- GREEN (inverted)
        -- 220 ohm resistor  -- RED (inverted)
        -- 470 ohm resistor  -- RED (inverted)
  bit 0 -- 1  kohm resistor  -- RED (inverted)

  The background PROM is connected to the RGB output this way:

  bit 7 -- 470 ohm resistor  -- BLUE (inverted)
        -- 680 ohm resistor  -- BLUE (inverted)  (1300 ohm in Sky Skipper)
        -- 470 ohm resistor  -- GREEN (inverted)
        -- 680 ohm resistor  -- GREEN (inverted)
        -- 1.2kohm resistor  -- GREEN (inverted)
        -- 470 ohm resistor  -- RED (inverted)
        -- 680 ohm resistor  -- RED (inverted)
  bit 0 -- 1.2kohm resistor  -- RED (inverted)

  The bootleg is the same, but the outputs are not inverted.

  system11 left the following comment on mametesters:

      Worth noting that there are at least 3 different types of picture output
      for this game - and it will be difficult to make it match 'everything' out there.
        1) Normal Nintendo board - inverted video output
        2) Normal Nintendo board with non-inverted video output - has potentiometers to adjust R/G/B
        3) Bootleg board, non inverted non adjustable output

  Additional note: Output for 1) is also adjusted by potentiometers which adjust
  RGB. With today's bgfx hlsl filters it is easy to individually adjust
  levels.

***************************************************************************/

const res_net_decode_info tnx1_state::mb7051_decode_info =
{
	1,      /*  one prom 5 lines */
	0,      /*  start at 0 */
	15,     /*  end at 15 (banked) */
	/*  R,   G,   B,  */
	{   0,   0,   0 },      /*  offsets */
	{   0,   3,   6 },      /*  shifts */
	{0x07,0x07,0x03 }       /*  masks */
};

const res_net_decode_info tnx1_state::mb7052_decode_info =
{
	1,      /*  two 4 bit proms */
	0,      /*  start at 0 */
	31,     /*  end at 31 (banked) */
	/*  R,   G,   B */
	{   0,   0,   0},       /*  offsets */
	{   0,   3,   6},       /*  shifts */
	{0x07,0x07,0x03}        /*  masks */
};

const res_net_info tnx1_state::txt_mb7051_net_info =
{
	RES_NET_VCC_5V | RES_NET_VBIAS_5V | RES_NET_VIN_MB7051 | RES_NET_MONITOR_SANYO_EZV20,
	{
		{ RES_NET_AMP_DARLINGTON, 470, 0, 3, { 1000, 470, 220 } },
		{ RES_NET_AMP_DARLINGTON, 470, 0, 3, { 1000, 470, 220 } },
		{ RES_NET_AMP_DARLINGTON, 680, 0, 2, {  470, 220,   0 } }
	}
};

const res_net_info tnx1_state::tnx1_bak_mb7051_net_info =
{
	RES_NET_VCC_5V | RES_NET_VBIAS_5V | RES_NET_VIN_MB7051 | RES_NET_MONITOR_SANYO_EZV20,
	{
		{ RES_NET_AMP_DARLINGTON, 470, 0, 3, { 1200, 680, 470 } },
		{ RES_NET_AMP_DARLINGTON, 470, 0, 3, { 1200, 680, 470 } },
		{ RES_NET_AMP_DARLINGTON, 680, 0, 2, {  680, 470,   0 } }
	}
};

const res_net_info tpp1_state::tpp1_bak_mb7051_net_info =
{
	RES_NET_VCC_5V | RES_NET_VBIAS_5V | RES_NET_VIN_MB7051 | RES_NET_MONITOR_SANYO_EZV20,
	{
		{ RES_NET_AMP_DARLINGTON, 470, 0, 3, { 1200, 680, 470 } },
		{ RES_NET_AMP_DARLINGTON, 470, 0, 3, { 1200, 680, 470 } },
		{ RES_NET_AMP_DARLINGTON, 680, 0, 2, {  680, 470,   0 } }
	}
};

const res_net_info tnx1_state::obj_mb7052_net_info =
{
	RES_NET_VCC_5V | RES_NET_VBIAS_5V | RES_NET_VIN_MB7052 |  RES_NET_MONITOR_SANYO_EZV20,
	{
		{ RES_NET_AMP_DARLINGTON, 470, 0, 3, { 1000, 470, 220 } },
		{ RES_NET_AMP_DARLINGTON, 470, 0, 3, { 1000, 470, 220 } },
		{ RES_NET_AMP_DARLINGTON, 680, 0, 2, {  470, 220,   0 } }
	}
};


void tpp1_state::tnx1_palette(palette_device &palette)
{
	// Two of the PROM address pins are tied together
	for (int i = 0; i < 0x20; i++)
	{
		int const color = (i & 0xf) | ((i & 0x8) << 1);
		m_color_prom[i + 0x20] = m_color_prom[color + 0x20];
	}

	m_palette_bank_cache = -1;

	update_palette();
}

void tnx1_state::tnx1_palette(palette_device &palette)
{
	// Two of the PROM address pins are tied together and one is not connected...
	for (int i = 0;i < 0x100;i++)
	{
		int const color = (i & 0x3f) | ((i & 0x20) << 1);
		m_color_prom_spr[i] = m_color_prom_spr[color];
	}

	m_palette_bank_cache = -1;

	update_palette();
}

void tnx1_state::update_palette()
{
	if ((m_palette_bank ^ m_palette_bank_cache) & 0x08)
	{
		uint8_t *color_prom = m_color_prom + 16 * ((m_palette_bank & 0x08) >> 3);

		std::vector<rgb_t> rgb;

		compute_res_net_all(rgb, color_prom, mb7051_decode_info, bak_mb7051_net_info());
		m_palette->set_pen_colors(0, rgb);
	}

	if ((m_palette_bank ^ m_palette_bank_cache) & 0x08)
	{
		uint8_t *color_prom = m_color_prom + 32 + 16 * ((m_palette_bank & 0x08) >> 3);

		/* characters */
		for (int i = 0; i < 16; i++)
		{
			int r = compute_res_net((color_prom[i] >> 0) & 0x07, 0, txt_mb7051_net_info);
			int g = compute_res_net((color_prom[i] >> 3) & 0x07, 1, txt_mb7051_net_info);
			int b = compute_res_net((color_prom[i] >> 6) & 0x03, 2, txt_mb7051_net_info);
			m_palette->set_pen_color(16 + (2 * i) + 0, rgb_t(0, 0, 0));
			m_palette->set_pen_color(16 + (2 * i) + 1, rgb_t(r, g, b));
		}
	}

	if ((m_palette_bank ^ m_palette_bank_cache) & 0x07)
	{
		uint8_t *color_prom = m_color_prom_spr + 32 * (m_palette_bank & 0x07);

		/* sprites */
		std::vector<rgb_t> rgb;
		compute_res_net_all(rgb, color_prom, mb7052_decode_info, obj_mb7052_net_info);
		m_palette->set_pen_colors(48, rgb);
	}

	m_palette_bank_cache = m_palette_bank;
}

void tnx1_state::background_w(offs_t offset, uint8_t data)
{
	// TODO: confirm the memory layout
	bool lsn = (data & 0x80) == 0;
	if (lsn)
	{
		m_background_ram[offset] = (m_background_ram[offset] & 0xf0) | (data & 0xf);
	}
	else
	{
		m_background_ram[offset] = (m_background_ram[offset] & 0x0f) | (data << 4);
	}
}

void tpp2_state::background_w(offs_t offset, uint8_t data)
{
	// TODO: confirm the memory layout
	bool lsn = (offset & 0x40) == 0;
	offset = (offset & 0x3f) | ((offset & ~0x7f) >> 1);
	if (lsn)
	{
		m_background_ram[offset] = (m_background_ram[offset] & 0xf0) | (data & 0xf);
	}
	else
	{
		m_background_ram[offset] = (m_background_ram[offset] & 0x0f) | (data << 4);
	}
}

void tnx1_state::popeye_videoram_w(offs_t offset, uint8_t data)
{
	m_videoram[offset] = data;
}

void tnx1_state::popeye_colorram_w(offs_t offset, uint8_t data)
{
	m_colorram[offset] = data;
}


void tnx1_state::video_start()
{
	m_background_ram = static_cast<uint8_t *>(mm_alloc(0x1000, MM_HOT)); memset(m_background_ram, 0, 0x1000);
	m_sprite_ram = static_cast<uint8_t *>(mm_alloc(0x400, MM_HOT)); memset(m_sprite_ram, 0, 0x400);
	m_field = 0;

	save_item(NAME(m_field));
	save_item(NAME(m_palette_bank));
	save_item(NAME(m_background_scroll));
}

/* The board shows 512x448; here each pixel is the mixture of four of its own,
 * so the picture is made line by line and nothing of the small print is lost. */
void tnx1_state::sprite_line(uint8_t *line, int y)
{
	struct { int16_t sx; uint16_t code; uint8_t row, color, flipx; } at[64];
	uint64_t used = 0;
	const int n = m_dmasource.bytes();
	for (int offs = 4; offs < n; offs += 4)
	{
		int sy = 0x200 - (m_sprite_ram[offs + 1] * 2), row = y - sy;
		if (flip_screen()) { sy ^= 0x1ff; row = sy - y; }
		if (row < 0 || row >= 16) continue;
		const int k = m_sprite_ram[offs] >> 2; const uint8_t b2 = m_sprite_ram[offs + 2], b3 = m_sprite_ram[offs + 3];
		at[k].sx = m_sprite_ram[offs] * 2;
		at[k].row = (b3 & 8) ? row ^ 15 : row;
		at[k].code = ((b2 & 0x7f) + ((b3 & 0x10) << 3) + ((b3 & 0x04) << 6)) ^ 0x1ff;
		at[k].color = b3 & 7; at[k].flipx = (b2 & 0x80) ? 15 : 0;
		used |= uint64_t(1) << k;
	}
	const uint32_t q = m_gfx2.length() / 4, mask = q / 16 - 1; int flipx = 0;
	for (int i = 0; i < 64; i++) if ((used >> i & 1) && at[i].color)
	{
		if (bootleg_sprites() && flipx != at[i].flipx) { int px = at[i].sx - 7; if (px >= 0 && px < 512) line[flip_screen() ? px ^ 0x1ff : px] = 0; flipx = at[i].flipx; }
		const uint8_t *g = &m_gfx2[(at[i].code & mask) * 16 + (15 - at[i].row)];
		const uint32_t hi = g[q] | g[0] << 8, lo = g[3 * q] | g[2 * q] << 8; const int pal = 48 + 4 * at[i].color;
		for (int x = 0; x < 16; x++)
		{
			const int px = at[i].sx + x - 6; if (px < 0 || px >= 512) continue;
			const int b = x ^ at[i].flipx, p = (hi >> b & 1) << 1 | (lo >> b & 1);
			line[flip_screen() ? px ^ 0x1ff : px] = p ? pal + p : 0;
		}
	}
}

void tnx1_state::background_line(uint8_t *line, int y)
{
	int sy = flip_screen() ? y ^ 0x1ff : y; sy -= 0x200 - (2 * m_background_scroll[1]);
	if (sy < 0) { memset(line, m_background_ram[0] & 0xf, 512); return; } // TODO: find out exactly where the data is fetched from
	const uint8_t *r = m_background_ram + ((sy / 8) & 0x3f) * 0x40; int sx = (2 * (m_background_scroll[0] | ((m_background_scroll[2] & 1) << 8))) + 0x70;
	for (int x = 0; x < 512; x++, sx++) line[x] = (r[(sx / 8) & 0x3f] >> ((sx & 0x200) / 0x80)) & 0xf;
}

void tpp1_state::background_line(uint8_t *line, int y)
{
	int sy = flip_screen() ? y ^ 0x1ff : y; sy -= 0x200 - (2 * m_background_scroll[1]);
	if (sy < 0) { memset(line, m_background_ram[0] & 0xf, 512); return; }
	const uint8_t *r = m_background_ram + ((sy / 8) & 0x3f) * 0x40; int sx = (2 * m_background_scroll[0]) + 0x70; const int shift = sy & 4;
	for (int x = 0; x < 512; x++, sx++) line[x] = (r[(sx / 8) & 0x3f] >> shift) & 0xf;
}

void tpp2_state::background_line(uint8_t *line, int y)
{
	int sy = flip_screen() ? y ^ 0x1ff : y; sy -= 0x200 - (2 * m_background_scroll[1]);
	if (sy < 0) { memset(line, m_background_ram[((sy & 0x100) / 8) * 0x40] & 0xf, 512); return; }
	tpp1_state::background_line(line, y);
}

uint32_t tnx1_state::screen_update(screen_device &screen, bitmap_rgb32 &bitmap, const rectangle &cliprect)
{
	update_palette();
	uint8_t bg[512], sp[512]; 
	for (int y = cliprect.min_y; y <= cliprect.max_y; y++)
	{
		uint32_t *d = &bitmap.pix(y, 0);
		uint32_t half[256];
		for (int f = 0; f < 2; f++)
		{
			const int hy = 2 * y + f;
			background_line(bg, hy); memset(sp, 0, sizeof sp); sprite_line(sp, hy);
			for (int x = 0; x < 512; x++) if (sp[x]) bg[x] = sp[x];
			/* the letters: 8x8, each of their pixels two by two of the board's, so one of ours */
			const int ty = flip_screen() ? 255 - y : y; const uint8_t *vr = &m_videoram[(ty / 8) * 32], *cr = &m_colorram[(ty / 8) * 32];
			for (int c = 0; c < 32; c++)
			{
				const int cx = flip_screen() ? 31 - c : c; uint8_t b = m_gfx1[(vr[cx] * 8 + (ty & 7)) & (m_gfx1.length() - 1)]; if (!b) continue;
				const uint8_t pen = 16 + 2 * (cr[cx] & 15) + 1;
				for (int k = 0; k < 8; k++) if (b >> (flip_screen() ? 7 - k : k) & 1) bg[c * 16 + 2 * k] = bg[c * 16 + 2 * k + 1] = pen;
			}
			const pen_t *pal = m_palette->pens();
			for (int x = 0; x < 256; x++)
			{
				const uint32_t a = pal[bg[2 * x]] >> 2 & 0x3f3f3f, b = pal[bg[2 * x + 1]] >> 2 & 0x3f3f3f;
				if (f) d[x] = 0xff000000 | (half[x] + a + b); else half[x] = a + b;
			}
		}
	}
	return 0;
}
