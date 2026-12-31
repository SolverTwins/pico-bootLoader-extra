// license:BSD-3-Clause
// copyright-holders:Aaron Giles
/* See atarimo.h */
#include "emu.h"
#include "atarimo.h"
#include "mm_internal.h"

const device_creator<atari_motion_objects_device> ATARI_MOTION_OBJECTS{"atarimo"};
atari_motion_objects_device::atari_motion_objects_device(const machine_config &mc, const char *tag, device_t *o, u32 clk) : device_t(mc, ATARI_MOTION_OBJECTS, tag, o, clk), m_ramshare(*this, DEVICE_SELF), m_slipshare(*this, "slip"), m_gfxdecode(*this, "^gfxdecode") {}

void atari_motion_objects_device::draw(bitmap_ind16 &bitmap, const rectangle &cliprect)
{
	// compute start/stop bands
	const int screen_h = machine().m_screen->visible_area().max_y + 1; int startband = ((cliprect.top() + m_yscroll - m_slipoffset) & m_bitmapymask) >> m_slipshift;
	int stopband = ((cliprect.bottom() + m_yscroll - m_slipoffset) & m_bitmapymask) >> m_slipshift;
	if (startband > stopband)
		startband -= m_bitmapheight >> m_slipshift;
	if (m_slipshift == 0)
		stopband = startband;

	// loop over SLIP bands
	for (int band = startband; band <= stopband; band++)
	{
		// compute the starting link and clip for the current band
		rectangle bandclip = cliprect;
		int link = 0;
		if (m_slipshift != 0)
		{
			// extract the link from the SLIP RAM
			link = (m_slipram[band & m_sliprammask] >> m_linkmask.shift()) & m_linkmask.mask();

			// compute minimum Y and wrap around if necessary
			bandclip.min_y = ((band << m_slipshift) - m_yscroll + m_slipoffset) & m_bitmapymask;
			if (bandclip.min_y >= screen_h)
				bandclip.min_y -= m_bitmapheight;

			// maximum Y is based on the minimum
			bandclip.max_y = bandclip.min_y + (1 << m_slipshift) - 1;

			// keep within the cliprect
			bandclip &= cliprect;
		}

		build_active_list(link);
		m_next_xpos = 123456;
		if (m_reverse) for (int i = m_nactive - 1; i >= 0; i--) render_object(bitmap, bandclip, m_activelist[i]);
		else for (int i = 0; i < m_nactive; i++) render_object(bitmap, bandclip, m_activelist[i]);
	}
}

void atari_motion_objects_device::apply_stain(bitmap_ind16 &bitmap, uint16_t *pf, uint16_t const *mo, int x, int y)
{
	const uint16_t START_MARKER = ((4 << PRIORITY_SHIFT) | 2);
	const uint16_t END_MARKER =   ((4 << PRIORITY_SHIFT) | 4);
	bool offnext = false;

	for ( ; x <= bitmap.cliprect().max_x; x++)
	{
		pf[x] |= 0x400;
		if (offnext && ((mo[x] == 0xffff) || (mo[x] & START_MARKER) != START_MARKER))
			break;
		offnext = (mo[x] != 0xffff) && ((mo[x] & END_MARKER) == END_MARKER);
	}
}




static int log2of(int v) { int r = 0; while (v > 1) { v >>= 1; r++; } return r; }
static int pow2up(int v) { int r = 1; if (!v) return 1; while (v) { v >>= 1; r <<= 1; } return r; }
void atari_motion_objects_device::device_start()
{
	gfx_element *gfx = m_gfxdecode->gfx(m_gfxindex); m_linkmask.set(m_link_entry); m_codemask.set(m_code_entry); m_colormask.set(m_color_entry); m_xposmask.set(m_xpos_entry); m_yposmask.set(m_ypos_entry); m_widthmask.set(m_width_entry); m_heightmask.set(m_height_entry);
	m_hflipmask.set(m_hflip_entry); m_vflipmask.set(m_vflip_entry); m_prioritymask.set(m_priority_entry); m_neighbormask.set(m_neighbor_entry); m_absolutemask.set(m_absolute_entry); m_specialmask.set(m_special_entry);
	m_tilewidth = gfx->width(); m_tileheight = gfx->height(); m_tilexshift = log2of(m_tilewidth); m_tileyshift = log2of(m_tileheight); m_bitmapwidth = pow2up(m_xposmask.mask()); m_bitmapheight = pow2up(m_yposmask.mask()); m_bitmapxmask = m_bitmapwidth - 1; m_bitmapymask = m_bitmapheight - 1;
	m_entrycount = pow2up(m_linkmask.mask()); m_entrybits = log2of(m_entrycount); m_slipshift = m_slipheight ? log2of(m_slipheight) : 0; m_sliprammask = (m_bitmapheight >> m_slipshift) - 1; if (!m_maxperline || m_maxperline > m_entrycount) m_maxperline = m_entrycount;
	if (!m_ram) m_ram = m_ramshare.target(); if (!m_slipram) m_slipram = m_slipshare.target(); m_activelist = static_cast<const u16 **>(mm_alloc(sizeof(u16 *) * m_entrycount, MM_HOT)); if (m_split) m_split4 = static_cast<u16 *>(mm_alloc(size_t(8) * m_entrycount, MM_HOT));
	machine().m_screen->register_screen_bitmap(m_bitmap);
}
void atari_motion_objects_device::build_active_list(int link)
{
	const u16 *b = m_ram + (m_bank << (m_entrybits + 2)); u32 seen[MAX_PER_BANK / 32]; memset(seen, 0, size_t(m_entrycount + 31) / 32 * 4); m_nactive = 0;
	for (int i = 0; i < m_maxperline && !(seen[link >> 5] >> (link & 31) & 1); i++)
	{
		const u16 *d; if (!m_split) d = b + link * 4; else { u16 *q = m_split4 + i * 4; for (int k = 0; k < 4; k++) q[k] = b[link + (k << m_entrybits)]; d = q; }
		m_activelist[m_nactive++] = d; seen[link >> 5] |= 1u << (link & 31); link = m_linked ? m_linkmask.extract(d) : (link + 1) & m_linkmask.mask();
	}
}
void atari_motion_objects_device::render_object(bitmap_ind16 &bitmap, const rectangle &cliprect, const uint16_t *entry)
{
	const int rawcode = m_codemask.extract(entry); gfx_element *gfx = m_gfxdecode->gfx(m_gfxlookup ? m_gfxlookup[rawcode >> 8] : m_gfxindex); const int save_granularity = gfx->granularity();

	// extract data from the various words
	int code = m_codehigh ? int(m_codehigh[rawcode >> 8] | (rawcode & 0xff)) : m_codelookup ? m_codelookup[rawcode] : rawcode;
	int color = m_colorlookup ? m_colorlookup[m_colormask.extract(entry)] : m_colormask.extract(entry);
	int xpos = m_xposmask.extract(entry) + m_xoffset;
	int ypos = -m_yposmask.extract(entry);
	int hflip = m_hflipmask.extract(entry);
	int vflip = m_vflipmask.extract(entry);
	int width = m_widthmask.extract(entry) + 1;
	int height = m_heightmask.extract(entry) + 1;
	int priority = m_prioritymask.extract(entry);

	// compute the effective color, merging in priority
	color = (color * save_granularity) | (priority << PRIORITY_SHIFT);
	color += m_palettebase;

	// add in the scroll positions if we're not in absolute coordinates
	if (!m_absolutemask.extract(entry))
	{
		xpos -= m_xscroll;
		ypos -= m_yscroll;
	}

	// adjust for height
	ypos -= height << m_tileyshift;

	// handle previous hold bits
	if (m_next_xpos != 123456)
		xpos = m_next_xpos;
	m_next_xpos = 123456;

	// check for the hold bit
	if (m_neighbormask.extract(entry) != 0)
	{
		if (!m_nextneighbor)
			xpos = m_last_xpos + m_tilewidth;
		else
			m_next_xpos = xpos + m_tilewidth;
	}
	m_last_xpos = xpos;

	// adjust the final coordinates
	xpos &= m_bitmapxmask;
	ypos &= m_bitmapymask;
	if (xpos >= bitmap.cliprect().max_x + 1)
		xpos -= m_bitmapwidth;
	if (ypos >= machine().m_screen->visible_area().max_y + 1)
		ypos -= m_bitmapheight;

	// is this one special?
	if (m_specialmask.mask() == 0 || m_specialmask.extract(entry) != m_specialvalue)
	{
		// adjust for h flip
		int xadv = m_tilewidth;
		if (hflip)
		{
			xpos += (width - 1) << m_tilexshift;
			xadv = -xadv;
		}

		// adjust for v flip
		int yadv = m_tileheight;
		if (vflip)
		{
			ypos += (height - 1) << m_tileyshift;
			yadv = -yadv;
		}

		// standard order is: loop over Y first, then X
		if (!m_swapxy)
		{
			// loop over the height
			for (int y = 0, sy = ypos; y < height; y++, sy += yadv)
			{
				// clip the Y coordinate
				if (sy <= cliprect.top() - m_tileheight)
				{
					code += width;
					continue;
				}
				else if (sy > cliprect.bottom())
					break;

				// loop over the width
				for (int x = 0, sx = xpos; x < width; x++, sx += xadv, code++)
				{
					// clip the X coordinate
					if (sx <= -cliprect.left() - m_tilewidth || sx > cliprect.right())
						continue;

					// draw the sprite
					gfx->transpen_raw(bitmap,cliprect, code, color, hflip, vflip, sx, sy, m_transpen);
				}
			}
		}

		// alternative order is swapped
		else
		{
			// loop over the width
			for (int x = 0, sx = xpos; x < width; x++, sx += xadv)
			{
				// clip the X coordinate
				if (sx <= cliprect.left() - m_tilewidth)
				{
					code += height;
					continue;
				}
				else if (sx > cliprect.right())
					break;

				// loop over the height
				for (int y = 0, sy = ypos; y < height; y++, sy += yadv, code++)
				{
					// clip the X coordinate
					if (sy <= -cliprect.top() - m_tileheight || sy > cliprect.bottom())
						continue;

					// draw the sprite
					gfx->transpen_raw(bitmap,cliprect, code, color, hflip, vflip, sx, sy, m_transpen);
				}
			}
		}
	}

}
bool atari_motion_objects_device::sprite_parameter::set(const uint16_t input[4])
{
	// determine the word and make sure it's only 1
	m_word = 0xffff;
	for (int i = 0; i < 4; i++)
		if (input[i])
		{
			if (m_word == 0xffff)
				m_word = i;
			else
				return false;
		}

	// if all-zero, it's valid
	if (m_word == 0xffff)
	{
		m_word = m_shift = m_mask = 0;
		return true;
	}

	// determine the shift and final mask
	m_shift = 0;
	uint16_t temp = input[m_word];
	while (!(temp & 1))
	{
		m_shift++;
		temp >>= 1;
	}
	m_mask = temp;
	return true;
}
bool atari_motion_objects_device::dual_sprite_parameter::set(const dual_entry &input)
{
	// convert the lower and upper parts
	if (!m_lower.set(input.data_lower))
		return false;
	if (!m_upper.set(input.data_upper))
		return false;

	// determine the upper shift amount
	uint16_t temp = m_lower.mask();
	m_uppershift = 0;
	while (temp != 0)
	{
		m_uppershift++;
		temp >>= 1;
	}
	return true;
}

