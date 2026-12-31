// license:BSD-3-Clause
// copyright-holders:Aaron Giles
/* Atari's motion objects, after MAME's atarimo.cpp, drawn strip by strip:
 * draw_async() fills bitmap() (a registered strip bitmap; 0xffff where there is
 * nothing) for the lines asked for. The list of a band is walked once. */
#ifndef MAME_ATARI_ATARIMO_H
#define MAME_ATARI_ATARIMO_H
#pragma once

struct atari_motion_objects_config
{
	struct entry { uint16_t data[4]; };
	struct dual_entry { uint16_t data_lower[4]; uint16_t data_upper[4]; };

	uint8_t               m_gfxindex;           // index to which gfx system
	uint8_t               m_bankcount;          // number of motion object banks
	bool                m_linked;             // are the entries linked?
	bool                m_split;              // are the entries split?
	bool                m_reverse;            // render in reverse order?
	bool                m_swapxy;             // render in swapped X/Y order?
	bool                m_nextneighbor;       // does the neighbor bit affect the next object?
	uint16_t              m_slipheight;         // pixels per SLIP entry (0 for no-slip)
	uint8_t               m_slipoffset;         // pixel offset for SLIPs
	uint16_t              m_maxperline;         // maximum number of links to visit/scanline (0=all)

	uint16_t              m_palettebase;        // base palette entry
	uint16_t              m_maxcolors;          // maximum number of colors (remove me)
	uint8_t               m_transpen;           // transparent pen index

	entry               m_link_entry;           // mask for the link
	dual_entry          m_code_entry;           // mask for the code index
	dual_entry          m_color_entry;          // mask for the color/priority
	entry               m_xpos_entry;           // mask for the X position
	entry               m_ypos_entry;           // mask for the Y position
	entry               m_width_entry;          // mask for the width, in tiles*/
	entry               m_height_entry;         // mask for the height, in tiles
	entry               m_hflip_entry;          // mask for the horizontal flip
	entry               m_vflip_entry;          // mask for the vertical flip
	entry               m_priority_entry;       // mask for the priority
	entry               m_neighbor_entry;       // mask for the neighbor
	entry               m_absolute_entry;       // mask for absolute coordinates
	entry               m_special_entry;        // mask for the special value
	uint16_t              m_specialvalue;         // resulting value to indicate "special"
};

class atari_motion_objects_device : public device_t, public atari_motion_objects_config
{
	static const int MAX_PER_BANK = 1024;
public:
	atari_motion_objects_device(const machine_config &mc, const char *tag, device_t *o, u32 clk = 0);
	template <typename T> atari_motion_objects_device(const machine_config &mc, const char *tag, device_t *o, u32 clk, T &&, const atari_motion_objects_config &cfg) : atari_motion_objects_device(mc, tag, o, clk) { set_config(cfg); }
	template <typename T> void set_gfxdecode(T &&tag) { m_gfxdecode.set_tag(std::forward<T>(tag)); }
	void set_config(const atari_motion_objects_config &config) { static_cast<atari_motion_objects_config &>(*this) = config; }
	void set_xoffset(int x) { m_xoffset = x; }
	int bank() const { return m_bank; } int xscroll() const { return m_xscroll; } int yscroll() const { return m_yscroll; }
	void set_bank(int b) { m_bank = b; } void set_xscroll(int x) { m_xscroll = x & m_bitmapxmask; } void set_yscroll(int y) { m_yscroll = y & m_bitmapymask; }
	void set_scroll(int x, int y) { set_xscroll(x); set_yscroll(y); }
	void set_codelookup(const u16 *t) { m_codelookup = t; } void set_codehigh(const u16 *t) { m_codehigh = t; } const u16 *m_codehigh = nullptr; u32 m_bank = 0; void set_colorlookup(const u8 *t) { m_colorlookup = t; } void set_gfxlookup(const u8 *t) { m_gfxlookup = t; }
	void set_ram(u16 *r) { m_ram = r; } void set_slipram(u16 *r) { m_slipram = r; }
	bitmap_ind16 &bitmap() { return m_bitmap; }
	void draw_async(const rectangle &r) { m_bitmap.fill(0xffff, r); draw(m_bitmap, r); }
	void draw(bitmap_ind16 &bitmap, const rectangle &cliprect);
	void apply_stain(bitmap_ind16 &bitmap, u16 *pf, u16 const *mo, int x, int y);
	static const int PRIORITY_SHIFT = 12; static const u16 PRIORITY_MASK = (0xffff << PRIORITY_SHIFT) & 0xffff; static const u16 DATA_MASK = PRIORITY_MASK ^ 0xffff;
protected:
	void device_start() override; void device_reset() override { m_bank = 0; }
private:
	void build_active_list(int link); void render_object(bitmap_ind16 &bitmap, const rectangle &cliprect, const u16 *entry);
	struct sprite_parameter { bool set(const entry &i) { return set(i.data); } bool set(const u16 input[4]); u16 extract(const u16 *d) const { return (d[m_word] >> m_shift) & m_mask; } u16 shift() const { return m_shift; } u16 mask() const { return m_mask; } u16 m_word = 0, m_shift = 0, m_mask = 0; };
	struct dual_sprite_parameter { bool set(const dual_entry &i); u32 extract(const u16 *d) const { return m_lower.extract(d) | (m_upper.extract(d) << m_uppershift); } u32 mask() const { return m_lower.mask() | (m_upper.mask() << m_uppershift); } sprite_parameter m_lower, m_upper; u16 m_uppershift = 0; };
	sprite_parameter m_linkmask, m_xposmask, m_yposmask, m_widthmask, m_heightmask, m_hflipmask, m_vflipmask, m_prioritymask, m_neighbormask, m_absolutemask, m_specialmask; dual_sprite_parameter m_codemask, m_colormask;
	int m_tilewidth = 8, m_tileheight = 8, m_tilexshift = 3, m_tileyshift = 3, m_bitmapwidth = 512, m_bitmapheight = 512, m_bitmapxmask = 511, m_bitmapymask = 511, m_entrybits = 0, m_entrycount = 0, m_slipshift = 0, m_sliprammask = 0;
	u32 m_xscroll = 0, m_yscroll = 0; u16 *m_ram = nullptr, *m_slipram = nullptr; const u16 *m_codelookup = nullptr; const u8 *m_colorlookup = nullptr, *m_gfxlookup = nullptr;
	const u16 **m_activelist = nullptr; int m_nactive = 0; u16 *m_split4 = nullptr; int m_last_xpos = 0, m_next_xpos = 0, m_xoffset = 0;
	optional_shared_ptr<u16> m_ramshare, m_slipshare; required_device<gfxdecode_device> m_gfxdecode; bitmap_ind16 m_bitmap;
};
extern const device_creator<atari_motion_objects_device> ATARI_MOTION_OBJECTS;

#endif
