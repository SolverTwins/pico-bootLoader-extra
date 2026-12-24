// license:BSD-3-Clause
// copyright-holders:Jarek Parchanski, Nicola Salmoria, Mirko Buffoni
/*************************************************************************

    System1 / System 2
    original driver by Jarek Parchanski & Mirko Buffoni

    Many thanks to Roberto Ventura, for precious information about
    System 1 hardware.

**************************************************************************

    The System 1/System 2 video hardware is composed of two tilemap
    layers and a sprite layer.

    The tilemap layers are built up out of "pages" of 32x32 tilemaps.
    Each tile is described by two bytes, meaning each page is 2k bytes
    in size. One of the tilemaps is fixed in position, while the other
    has registers for scrolling that vary between board variants.

    The original System 1 hardware simply had two fixed pages. Page 0
    was the scrolling tilemap, and page 1 was the fixed tilemap.

    With later boards and the introduction of System 2, this was
    expanded to support up to 8 pages. The fixed tilemap was hard-
    coded to page 0, but the scrolling tilemap was extended. Instead
    of a single page, the scrolling tilemap consisted of 4 pages glued
    together to form an effective large 64x64 tilemap. Further, each
    of the 4 pages that made up the scrolling tilemap could be
    independently selected from one of the 8 available pages. This
    unique paged tilemap system would continue on to form the basis of
    Sega's tilemap systems for their 16-bit era.

    Up to 32 sprites can be displayed. They are rendered one scanline
    ahead of the beam into 12-bit line buffers which store the sprite
    pixel data and sprite index. During rendering, collisions are
    checked between sprites and if one is found a bit is set in a
    special 32x32x1 collision RAM indiciating which pair of sprites
    collided. Note that the sprite color is derived directly from the
    sprite index, giving each sprite its own set of 16 colors.

    The 11-bit output from the two tilemaps (3 bits of pixel data,
    6 bits of color, 2 bits of priority), plus the 9-bit output from
    the sprite line buffer (4 bits of pixel data, 5 bits of color)
    are combined in a final step to produce the final pixel value. To
    do this, a lookup PROM is used which accepts as input the priority
    bits from the two tilemaps and the whether each of the incoming
    pixel values is transparent (color 0).

    The output of the lookup PROM is a 4-bit value. The lower 2 bits
    select sprite data (0), fixed tilemap (1) or scrolling tilemap (2).
    9 bits of data from the appropriate source are used as a lookup
    into a palette RAM, and the lookup PROM's low 2 bits are used as
    the upper 2 bits of the palette RAM address, providing 512
    independent colors for each source.

    The upper 2 bits of the lookup PROM are used for an additional
    mixer collision detection. Bit 2 indicates that a collision
    should be recorded, and bit 3 indicates which of two banks of
    collision flags should be set. Each bank is 32 entries long, and
    the sprite index is used to select which bit within the bank to
    set.

    On the original System 1 hardware, the palette RAM value was used
    directly as RGB, with 3 bits each of red and green, and 2 bits of
    blue. Later hardware added an extra indirection layer, where the
    8-bit palette RAM value passed into 3 256x4 palette PROMs, one for
    each color.

    Collision data is accessed via a 4k window that is broken into
    4 equal-sized sections. The first section returns data from the
    2x32x1 mixer collision; the data for the collision is returned in
    D0, and a summary bit indicating that some sort of collision has
    occurred is returned in D7. The specific collision bit is cleared
    by writing to the equivalent address in the same region. The
    collision summary bit is cleared by writing to the second region.

    The third and fourth collision regions operate similarly, but
    return data for the 32x32x1 sprite collisions.

**************************************************************************

    TODO:
    - Sprite vs background alignment is off sometimes, best visible when
      scrolling, eg. in regulus, brain. Yet it is correct in other games,
      such as wboy.
    - not sure if sprite priorities are completely accurate

*************************************************************************/

#include "emu.h"
#include "system1.h"
#include "video/resnet.h"

void system1_state::system1_palette(palette_device &palette) const
{
	/*
	  There are two kind of color handling: in the System 1 games, values in the
	  palette RAM are directly mapped to colors with the usual BBGGGRRR format;
	  in the System 2 ones (Choplifter, WBML, etc.), the value in the palette RAM
	  is a lookup offset for three palette PROMs in RRRRGGGGBBBB format.

	  It's hard to tell for sure because they use resistor packs, but here's
	  what I think the values are from measurment with a volt meter:

	  Blue: .250K ohms
	  Blue: .495K ohms
	  Green:.250K ohms
	  Green:.495K ohms
	  Green:.995K ohms
	  Red:  .495K ohms
	  Red:  .250K ohms
	  Red:  .995K ohms

	  accurate to +/- .003K ohms.
	*/

	if (m_color_prom != nullptr)
	{
		for (int pal = 0; pal < 256; pal++)
		{
			u8 val;
			val = m_color_prom[pal + 0 * 256];
			u8 r = 0x0e * BIT(val, 0) + 0x1f * BIT(val, 1) + 0x43 * BIT(val, 2) + 0x8f * BIT(val, 3);

			val = m_color_prom[pal + 1 * 256];
			u8 g = 0x0e * BIT(val, 0) + 0x1f * BIT(val, 1) + 0x43 * BIT(val, 2) + 0x8f * BIT(val, 3);

			val = m_color_prom[pal + 2 * 256];
			u8 b = 0x0e * BIT(val, 0) + 0x1f * BIT(val, 1) + 0x43 * BIT(val, 2) + 0x8f * BIT(val, 3);

			palette.set_indirect_color(pal, rgb_t(r, g, b));
		}
	}
	else
	{
		static constexpr int resistances_rg[3] = { 995, 495, 250 };
		static constexpr int resistances_b [2] = { 495, 250 };

		double weights_r[3], weights_g[3], weights_b[2];
		compute_resistor_weights(0, 255,    -1.0,
				3,  resistances_rg, weights_r,  0,    0,
				3,  resistances_rg, weights_g,  0,    0,
				2,  resistances_b,  weights_b,  0,    0);

		for (int i = 0; i < 256; i++)
		{
			int bit0, bit1, bit2;

			// red component
			bit0 = BIT(i, 0);
			bit1 = BIT(i, 1);
			bit2 = BIT(i, 2);
			int const r = combine_weights(weights_r, bit0, bit1, bit2);

			// green component
			bit0 = BIT(i, 3);
			bit1 = BIT(i, 4);
			bit2 = BIT(i, 5);
			int const g = combine_weights(weights_g, bit0, bit1, bit2);

			// blue component
			bit0 = BIT(i, 6);
			bit1 = BIT(i, 7);
			int const b = combine_weights(weights_b, bit0, bit1);

			palette.set_indirect_color(i, rgb_t(r, g, b));
		}
	}
}

/*************************************
 *
 *  Tile callback
 *
 *************************************/

/* n pixels of line y of a page from its pixel x on: the pen's bits from bit 4 on
 * (with bank, the layer's palette), and below them what the lookup PROM takes of
 * it: 2 transparent, 12 the priority */
void MM_HOTF(system1_state::page_line)(u16 *d, int page, int y, int x, int n, u32 bank)
{
	gfx_element &g = *m_gfxdecode->gfx(0); const bool flip = flip_screen(); if (flip) y = 255 - y;
	const u8 *v = &m_videoram[0x800 * page + (y >> 3) * 64]; const u32 *rows = g.m_data + (y & 7); const u32 total = g.m_total;
	if (flip) { for (; n > 0; n--, x++) { const int q = 255 - (x & 0xff); const u32 t = v[(q >> 3) * 2] | (v[(q >> 3) * 2 + 1] << 8); const u32 c = (((t >> 4) & 0x800) | (t & 0x7ff)) % total; const u32 w = (rows[c * 8] >> ((q & 7) * 4)) & 7; *d++ = u16((((t >> 2) & 0x1f8) | w | bank) << 4 | (w ? 0 : 2) | ((t >> 11) & 3) << 2); } return; }
	x &= 0xff; const u8 *e = v + (x >> 3) * 2;
	while (n > 0)
	{
		const u32 t = *reinterpret_cast<const u16 *>(e); e += 2; if (e == v + 64) e = v; u32 c = ((t >> 4) & 0x800) | (t & 0x7ff); if (c >= total) c %= total;
		const u32 col = (((t >> 2) & 0x1f8) | bank) << 4 | ((t >> 9) & 12), none = col | 2; u32 w = rows[c * 8] >> ((x & 7) * 4); int k = 8 - (x & 7); if (k > n) k = n; n -= k; x = 0;
		if (!w) { if (k == 8) { typedef u32 __attribute__((aligned(2), may_alias)) w2; w2 *q = reinterpret_cast<w2 *>(d); q[0] = q[1] = q[2] = q[3] = none * 0x10001; d += 8; } else do *d++ = u16(none); while (--k); }
		else if (k == 8) { for (int i = 0; i < 2; i++, d += 4, w >>= 16) { const u32 a = (w & 7) << 4, b = w & 0x70, c2 = (w >> 4) & 0x70, e2 = (w >> 8) & 0x70; d[0] = u16(a ? col | a : none); d[1] = u16(b ? col | b : none); d[2] = u16(c2 ? col | c2 : none); d[3] = u16(e2 ? col | e2 : none); } }
		else do { const u32 p = (w & 7) << 4; *d++ = u16(p ? col | p : none); w >>= 4; } while (--k);
	}
}


/*************************************
 *
 *  Video startup
 *
 *************************************/

void system1_state::video_start_common(int pagecount)
{
	int pagenum;

	/* allocate memory for the collision arrays */
	m_mix_collide = make_unique_clear<u8[]>(64);
	m_sprite_collide = make_unique_clear<u8[]>(1024);

	/* allocate memory for videoram */
	m_tilemap_pages = pagecount;
	m_videoram = make_unique_clear<u8[]>(0x800 * pagecount);

	(void)pagenum; /* no tilemaps: a page's lines are drawn as they are needed */
	for (int i = 0; i < 128; i++) m_lookup[i] = m_lookup_prom[i];

	/* allocate a temporary bitmap for sprite rendering */
	m_screen->register_screen_bitmap(m_sprite_bitmap);

	/* register for save stats */
	save_item(NAME(m_video_mode));
	save_item(NAME(m_mix_collide_summary));
	save_item(NAME(m_sprite_collide_summary));
	save_item(NAME(m_videoram_bank));
	save_pointer(NAME(m_videoram), 0x800 * pagecount);
	save_pointer(NAME(m_mix_collide), 64);
	save_pointer(NAME(m_sprite_collide), 1024);
}


void system1_state::video_start()
{
	video_start_common(2);
}


VIDEO_START_MEMBER(system1_state,system2)
{
	video_start_common(8);
}


/*************************************
 *
 *  Video control
 *
 *************************************/

void system1_state::common_videomode_w(u8 data)
{
	if (data & 0x6e) logerror("videomode = %02x\n",data);

	/* bit 4 is screen blank */
	m_video_mode = data;

	/* bit 7 is flip screen */
	flip_screen_set(data & 0x80);
}


/*************************************
 *
 *  Mixer collision I/O
 *
 *************************************/

u8 system1_state::mixer_collision_r(offs_t offset)
{
//  m_screen->update_now();
	m_screen->update_partial(m_screen->vpos());
	return m_mix_collide[offset & 0x3f] | 0x7e | (m_mix_collide_summary << 7);
}

void system1_state::mixer_collision_w(offs_t offset, u8 data)
{
//  m_screen->update_now();
	m_screen->update_partial(m_screen->vpos());
	m_mix_collide[offset & 0x3f] = 0;
}

void system1_state::mixer_collision_reset_w(u8 data)
{
//  m_screen->update_now();
	m_screen->update_partial(m_screen->vpos());
	m_mix_collide_summary = 0;
}


/*************************************
 *
 *  Sprite collision I/O
 *
 *************************************/

u8 system1_state::sprite_collision_r(offs_t offset)
{
//  m_screen->update_now();
	m_screen->update_partial(m_screen->vpos());
	return m_sprite_collide[offset & 0x3ff] | 0x7e | (m_sprite_collide_summary << 7);
}

void system1_state::sprite_collision_w(offs_t offset, u8 data)
{
//  m_screen->update_now();
	m_screen->update_partial(m_screen->vpos());
	m_sprite_collide[offset & 0x3ff] = 0;
}

void system1_state::sprite_collision_reset_w(u8 data)
{
//  m_screen->update_now();
	m_screen->update_partial(m_screen->vpos());
	m_sprite_collide_summary = 0;
}


/*************************************
 *
 *  Video RAM access
 *
 *************************************/

inline void system1_state::videoram_wait_states(cpu_device *cpu)
{
	/* The main Z80's CPU clock is halted whenever an access to VRAM happens,
	   and is only restarted by the FIXST signal, which occurs once every
	   'n' pixel clocks. 'n' is determined by the horizontal control PAL. */

	/* this assumes 4 5MHz pixel clocks per FIXST, or 8*4 20MHz CPU clocks,
	   and is based on a dump of 315-5137 */
	const u32 cpu_cycles_per_fixst = 4 * 4;
	const u32 fixst_offset = 2 * 4;
	u32 cycles_until_next_fixst = cpu_cycles_per_fixst - ((cpu->total_cycles() - fixst_offset) % cpu_cycles_per_fixst);

	cpu->adjust_icount(-cycles_until_next_fixst);
}

u8 system1_state::videoram_r(offs_t offset)
{
	videoram_wait_states(m_maincpu);
	offset |= 0x1000 * ((m_videoram_bank >> 1) % (m_tilemap_pages / 2));
	return m_videoram[offset];
}

void system1_state::videoram_w(offs_t offset, u8 data)
{
	videoram_wait_states(m_maincpu);
	offset |= 0x1000 * ((m_videoram_bank >> 1) % (m_tilemap_pages / 2));
	m_videoram[offset] = data;


	/* force a partial update if the page is changing */
	if (m_tilemap_pages > 2 && offset >= 0x740 && offset < 0x748 && offset % 2 == 0)
	{
		//m_screen->update_now();
		m_screen->update_partial(m_screen->vpos());
	}
}

void system1_state::videoram_bank_w(u8 data)
{
	m_videoram_bank = data;
}


/*************************************
 *
 *  Palette RAM access
 *
 *************************************/

void system1_state::paletteram_w(offs_t offset, u8 data)
{
	m_paletteram[offset] = data;
	m_palette->set_pen_indirect(offset, m_paletteram[offset]);
}


/*************************************
 *
 *  Sprite rendering
 *
 *************************************/

void MM_HOTF(system1_state::draw_sprites)(bitmap_ind16 &bitmap, const rectangle &cliprect, int xoffset)
{
	const u32 gfxbanks = m_spriterom.bytes() / 0x8000;
	const int flipscreen = flip_screen();

	for (int y = cliprect.min_y; y <= cliprect.max_y; y++) { m_sprlo[y & 0xff] = 0x3ff; m_sprhi[y & 0xff] = 0; }

	/* up to 32 sprites total */
	for (int spritenum = 0; spritenum < 32; spritenum++)
	{
		const u8 *spritedata = &m_spriteram[spritenum * 0x10];
		u16 srcaddr = spritedata[6] + (spritedata[7] << 8);
		const u16 stride = spritedata[4] + (spritedata[5] << 8);
		u8 bank = ((spritedata[3] & 0x80) >> 7) | ((spritedata[3] & 0x40) >> 5) | ((spritedata[3] & 0x20) >> 3);
		const int xstart = ((spritedata[2] | (spritedata[3] << 8)) & 0x1ff) + xoffset;
		int bottom = spritedata[1] + 1;
		int top = spritedata[0] + 1;
		const u16 palettebase = spritenum * 0x10;

		/* writing an 0xff into the first byte of sprite RAM seems to disable all sprites;
		   not sure if this applies to each sprite or only to the first one; see pitfall2
		   and wmatch for examples where this is done */
		if (spritedata[0] == 0xff)
			return;

		/* clamp the bank to the size of the sprite ROMs */
		bank %= gfxbanks;
		const u8 *gfxbankbase = &m_spriterom[bank * 0x8000];

		/* flip sprites vertically */
		if (flipscreen)
		{
			int temp = top;
			top = 256 - bottom;
			bottom = 256 - temp;
		}

		/* iterate over all rows of the sprite */
		for (int y = top; y < bottom; y++)
		{
			/* the rows above this strip */
			if (y < cliprect.min_y) { srcaddr += stride * (std::min<int>(cliprect.min_y, bottom) - y); y = std::min<int>(cliprect.min_y, bottom); if (y >= bottom) break; }
			if (y > cliprect.max_y) break;

			/* advance by the row counter */
			srcaddr += stride;

			/* skip if outside of our clipping area */
			if (y < cliprect.min_y || y > cliprect.max_y)
				continue;
			u16 *const destbase = &bitmap.pix(y);

			/* iterate over X */
			int addrdelta = (srcaddr & 0x8000) ? -1 : 1;
			int x = xstart;
			for (int curaddr = srcaddr; ; x += 4, curaddr += addrdelta)
			{
				/* past the clip there is nothing left to draw */
				if (!flipscreen && x > cliprect.max_x) break;
				u8 color1, color2;

				const u8 data = gfxbankbase[curaddr & 0x7fff];

				/* non-flipped case */
				if (!(curaddr & 0x8000))
				{
					color1 = data >> 4;
					color2 = data & 0x0f;
				}
				else
				{
					color1 = data & 0x0f;
					color2 = data >> 4;
				}

				/* stop when we see color 0x0f */
				if (color1 == 0x0f)
					break;

				/* draw if non-transparent */
				if (color1 != 0)
				{
					for (int i = 0; i < 2; i++)
					{
						const int effx = flipscreen ? 0x1fe - (x + i) : (x + i);
						if (effx >= cliprect.min_x && effx <= cliprect.max_x)
						{
							const int prevpix = destbase[effx];

							if ((prevpix & 0x0f) != 0)
								m_sprite_collide[((prevpix >> 4) & 0x1f) + 32 * spritenum] = m_sprite_collide_summary = 1;
							destbase[effx] = color1 | palettebase;
						}
					}
				}

				/* stop when we see color 0x0f */
				if (color2 == 0x0f)
					break;

				/* draw if non-transparent */
				if (color2 != 0)
				{
					for (int i = 0; i < 2; i++)
					{
						const int effx = flipscreen ? 0x1fe - (x + 2 + i) : (x + 2 + i);
						if (effx >= cliprect.min_x && effx <= cliprect.max_x)
						{
							const int prevpix = destbase[effx];

							if ((prevpix & 0x0f) != 0)
								m_sprite_collide[((prevpix >> 4) & 0x1f) + 32 * spritenum] = m_sprite_collide_summary = 1;
							destbase[effx] = color2 | palettebase;
						}
					}
				}
			}
			/* where it was drawn */
			{ int lo = flipscreen ? 0x1fe - x - 3 : xstart, hi = flipscreen ? 0x1fe - xstart : x + 3; lo = std::max<int>(lo, cliprect.min_x); hi = std::min<int>(hi, cliprect.max_x); if (lo < m_sprlo[y & 0xff]) m_sprlo[y & 0xff] = u16(lo); if (hi > m_sprhi[y & 0xff] && hi >= lo) m_sprhi[y & 0xff] = u16(hi); }
		}
	}
}


/*************************************
 *
 *  Generic update code
 *
 *************************************/

void MM_HOTF(system1_state::mix1)(u16 *dst, const u16 *spr, const u16 *fg, const u16 *bg, int x, int s)
{ const u32 f = fg[x / 2], b = bg[(x - s) / 2], sp = spr[x]; const u32 pick = m_lookup[((sp & 15) == 0) | (f & 14) | ((b & 14) << 3)] & 3; dst[x] = u16(pick == 0 ? sp & 0x1ff : pick == 1 ? f >> 4 : b >> 4); }
void MM_HOTF(system1_state::video_update_common)(screen_device &screen, bitmap_ind16 &bitmap, const rectangle &cliprect, int fgpage, const int *bgpages, const int *bgrowscroll, int bgyscroll, int spritexoffs)
{
	if (m_video_mode & 0x10)
	{
		bitmap.fill(0, cliprect);
		return;
	}
	/* first clear the sprite bitmap and draw sprites within this area */
	m_sprite_bitmap.fill(0, cliprect);
	draw_sprites(m_sprite_bitmap, cliprect, spritexoffs);

	u16 fgline[258], bgline[260]; const u8 *const lookup = m_lookup; const int fg0 = cliprect.min_x / 2; const u16 *const need = mm_need_x; const int nneed = need ? mm_need_n : cliprect.width();

	/* iterate over rows */
	for (int y = cliprect.min_y; y <= cliprect.max_y; y++)
	{
		const u16 *const sprbase = &m_sprite_bitmap.pix(y & 0xff);
		u16 *const dstbase = &bitmap.pix(y);
		const int bgy = (y + bgyscroll) & 0x1ff;
		const int bgxscroll = bgrowscroll[y >> 3 & 0x1f];

		page_line(fgline, fgpage, y & 0xff, fg0, cliprect.max_x / 2 - fg0 + 1, 0x200);
		const int bg0 = (cliprect.min_x - bgxscroll) / 2; int bn = (cliprect.max_x - bgxscroll) / 2 - bg0 + 1; u16 *bd = bgline;
		for (int bx = bg0; bn > 0;) { const int in = 256 - (bx & 0xff), k = bn < in ? bn : in; page_line(bd, bgpages[(bgy >> 8) * 2 + ((bx & 0x1ff) >> 8)], bgy & 0xff, bx & 0xff, k, 0x400); bd += k; bx += k; bn -= k; }
		const u16 *const fg = fgline - fg0, *const bg = bgline - bg0;

		/* the pixels that are shown: the PROM looks at which of the three are transparent, and at the
		 * priorities. Halves are rounded towards zero, so the background is taken in two parts. */
		if (nneed > 32)
		{
			/* every other one of the row, as the two tilemaps have them */
			const u8 *const lut = lookup; const u16 *f = fg + (cliprect.min_x >> 1), *sp = sprbase + cliprect.min_x; u16 *o = dstbase + cliprect.min_x; int k = cliprect.min_x >> 1; const int last = cliprect.max_x >> 1;
			while (k <= last)
			{
				const int x = 2 * k; int end; const u16 *b;
				if (x < bgxscroll) { end = (bgxscroll - 1) >> 1; b = bg + ((x - bgxscroll + 1) >> 1); } else { end = last; b = bg + ((x - bgxscroll) >> 1); }
				if (end > last) end = last;
				for (int n = end - k + 1; n > 0; n--, sp += 2, o += 2)
				{
					const u32 fv = *f++, bv = *b++, sv = *sp;
					if (sv & 15) { const u32 pick = lut[(fv & 14) | ((bv & 14) << 3)] & 3; *o = u16(pick == 0 ? sv : pick == 1 ? fv >> 4 : bv >> 4); }
					else { const u32 pick = lut[1 | (fv & 14) | ((bv & 14) << 3)] << 30; *o = u16(s32(pick) < 0 ? bv >> 4 : pick ? fv >> 4 : 0); }
				}
				k = end + 1;
			}
		}
		else for (int i = 0; i < nneed; i++) mix1(dstbase, sprbase, fg, bg, need ? need[i] : cliprect.min_x + i, bgxscroll);
		/* collisions, based on the other two PROM bits, of the sprites' pixels: without one the PROM never reports any */
		{
			typedef u32 __attribute__((may_alias)) w32; const int hi = m_sprhi[y & 0xff]; int x = m_sprlo[y & 0xff]; u8 *const mix = &m_mix_collide[0];
			auto hit = [&](int x, u32 sprpix) __attribute__((always_inline)) {
				const int d = x - bgxscroll; const u32 v = lookup[(fg[x >> 1] & 14) | ((bg[(d + int(u32(d) >> 31)) >> 1] & 14) << 3)];
				if (!(v & 4)) mix[((v & 8) << 2) | ((sprpix >> 4) & 0x1f)] = m_mix_collide_summary = 1; };
			if (x <= hi && (reinterpret_cast<uintptr_t>(sprbase + x) & 2)) { if (sprbase[x] & 15) hit(x, sprbase[x]); x++; }
			for (; x < hi; x += 2)
			{
				const u32 w = *reinterpret_cast<const w32 *>(sprbase + x); if (!(w & 0x000f000f)) continue;
				/* a sprite that has met everything there is cannot meet more */
				const u32 n = (w >> 4) & 31; if (((w ^ (w >> 16)) & 0x1f0) == 0 && mix[n] && mix[n + 32]) continue;
				if (w & 15) hit(x, w & 0xffff); if (w & 0xf0000) hit(x + 1, w >> 16);
			}
			if (x == hi && (sprbase[x] & 15)) hit(x, sprbase[x]);
		}
	}
}


/*************************************
 *
 *  Board-specific update front-ends
 *
 *************************************/

u32 system1_state::screen_update_system1(screen_device &screen, bitmap_ind16 &bitmap, const rectangle &cliprect)
{
	int bgpixmaps[4];
	int bgrowscroll[32];

	/* all 4 background pages are the same, fixed to page 0 */
	bgpixmaps[0] = bgpixmaps[1] = bgpixmaps[2] = bgpixmaps[3] = 0;

	/* foreground is fixed to page 1 */
	const int fgpixmap = 1;

	/* get fixed scroll offsets */
	int xscroll = (s16)((m_videoram[0xffc] | (m_videoram[0xffd] << 8)) + 28);
	int yscroll = m_videoram[0xfbd];

	/* adjust for flipping */
	if (flip_screen())
	{
		xscroll = 640 - (xscroll & 0x1ff);
		yscroll = 764 - (yscroll & 0x1ff);
	}

	/* fill in the row scroll table */
	for (int y = 0; y < 32; y++)
		bgrowscroll[y] = xscroll;

	/* common update */
	video_update_common(screen, bitmap, cliprect, fgpixmap, bgpixmaps, bgrowscroll, yscroll, 0);
	return 0;
}


u32 system1_state::screen_update_system2(screen_device &screen, bitmap_ind16 &bitmap, const rectangle &cliprect)
{
	int bgpixmaps[4];
	int rowscroll[32];
	int xscroll, yscroll;
	int sprxoffset;

	/* 4 independent background pages */
	bgpixmaps[0] = m_videoram[0x740] & 7;
	bgpixmaps[1] = m_videoram[0x742] & 7;
	bgpixmaps[2] = m_videoram[0x744] & 7;
	bgpixmaps[3] = m_videoram[0x746] & 7;

	/* foreground is fixed to page 0 */
	const int fgpixmap = 0;

	/* get scroll offsets */
	if (!flip_screen())
	{
		xscroll = ((m_videoram[0x7c0] | (m_videoram[0x7c1] << 8)) & 0x1ff) - 512 + 10;
		yscroll = m_videoram[0x7ba];
		sprxoffset = 14;
	}
	else
	{
		xscroll = 512 + 512 + 10 - (((m_videoram[0x7f6] | (m_videoram[0x7f7] << 8)) & 0x1ff) - 512 + 10);
		yscroll = 512 + 512 - m_videoram[0x784];
		sprxoffset = -14;
	}

	/* fill in the row scroll table */
	for (int y = 0; y < 32; y++)
		rowscroll[y] = xscroll;

	/* common update */
	video_update_common(screen, bitmap, cliprect, fgpixmap, bgpixmaps, rowscroll, yscroll, sprxoffset);
	return 0;
}


u32 system1_state::screen_update_system2_rowscroll(screen_device &screen, bitmap_ind16 &bitmap, const rectangle &cliprect)
{
	int bgpixmaps[4];
	int rowscroll[32];
	int yscroll;
	int sprxoffset;

	/* 4 independent background pages */
	bgpixmaps[0] = m_videoram[0x740] & 7;
	bgpixmaps[1] = m_videoram[0x742] & 7;
	bgpixmaps[2] = m_videoram[0x744] & 7;
	bgpixmaps[3] = m_videoram[0x746] & 7;

	/* foreground is fixed to page 0 */
	const int fgpixmap = 0;

	/* get scroll offsets */
	if (!flip_screen())
	{
		for (int y = 0; y < 32; y++)
			rowscroll[y] = ((m_videoram[0x7c0 + y * 2] | (m_videoram[0x7c1 + y * 2] << 8)) & 0x1ff) - 512 + 10;

		yscroll = m_videoram[0x7ba];
		sprxoffset = 14;
	}
	else
	{
		for (int y = 0; y < 32; y++)
			rowscroll[y] = 512 + 512 + 10 - (((m_videoram[0x7fe - y * 2] | (m_videoram[0x7ff - y * 2] << 8)) & 0x1ff) - 512 + 10);

		yscroll = 512 + 512 - m_videoram[0x784];
		sprxoffset = -14;
	}

	/* common update */
	video_update_common(screen, bitmap, cliprect, fgpixmap, bgpixmaps, rowscroll, yscroll, sprxoffset);
	return 0;
}
