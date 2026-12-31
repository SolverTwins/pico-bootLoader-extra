/* Graphics, palettes, tilemaps and the picture, drawn in strips. */
#include "emu.h"
#include "mm_internal.h"

mm_fmt_t mm_fmt = MM_FMT_RGB565;
DEFINE_DEVICE_TYPE(PALETTE, palette_device, "palette", "") DEFINE_DEVICE_TYPE(GFXDECODE, gfxdecode_device, "gfxdecode", "") DEFINE_DEVICE_TYPE(SCREEN, screen_device, "screen", "")
DEFINE_DEVICE_TYPE(BUFFERED_SPRITERAM8, buffered_spriteram8_device, "buffered_spriteram8", "") DEFINE_DEVICE_TYPE(BUFFERED_SPRITERAM16, buffered_spriteram16_device, "buffered_spriteram16", "")

/* --- the palette ------------------------------------------------------------------- */
palette_device::palette_device(const machine_config &mc, const char *tag, device_t *o, u32 clk) : device_t(mc, PALETTE, tag, o, clk) { m_ispal = true; }
static inline u16 canvas(u32 c)
{
	const u32 r = (c >> 16) & 255, g = (c >> 8) & 255, b = c & 255;
	switch (mm_fmt) { case MM_FMT_RGB444: return u16(((r >> 4) << 8) | ((g >> 4) << 4) | (b >> 4)); case MM_FMT_RGB555: return u16(((r >> 3) << 10) | ((g >> 3) << 5) | (b >> 3)); default: return u16(((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3)); }
}
u32 mm_shadow;
static bool s_half; static int s_mixes; static u16 *s_mix; /* room kept in the SRAM for a driver's own pictures */
#ifndef MM_MIXES
#define MM_MIXES 0
#endif
static u16 *mm_lut; /* every palette's colours, one after another */
static palette_device *s_shade;
void mm_palettes()
{ s_shade = nullptr;
	bool sh = false; u32 n = 0; for (device_t *d = g_machine->m_devices; d; d = d->m_next) if (d->m_ispal && !d->m_removed) { palette_device *p = static_cast<palette_device *>(d); p->m_penbase = u16(n); n += p->m_entries + 2; if (p->m_shadows) sh = true; }
	mm_shadow = sh ? n : 0; mm_lut = n ? static_cast<u16 *>(mm_alloc(n * (sh ? 4 : 2), MM_HOT)) : nullptr;
}
void palette_device::device_post_config()
{
	m_rgb = static_cast<rgb_t *>(mm_alloc(m_entries * sizeof(rgb_t), m_indirects || !s_half ? MM_COLD : MM_HOT)); m_out = mm_lut + m_penbase; m_out[m_entries + 1] = canvas(0xffffff);
	if (m_indirects) { m_irgb = static_cast<rgb_t *>(mm_alloc(m_indirects * sizeof(rgb_t), MM_HOT)); }
	if (m_indirects || m_icall) m_ind = static_cast<u16 *>(mm_alloc(m_entries * 2, m_indirects ? MM_HOT : MM_COLD));
	if (memory_share *s = m_owner->memshare(m_tag)) { m_base = static_cast<u8 *>(s->ptr()); m_basebytes = u32(s->bytes()); if (!m_bigset) m_big = s->m_bigend; }
	char b[64]; snprintf(b, sizeof b, "%s_ext", m_tag); if (memory_share *s = m_owner->memshare(b)) m_ext = static_cast<u8 *>(s->ptr());
}
void palette_device::device_start()
{
	if (m_promtag)
	{ memory_region *r = m_owner->memregion(m_promtag); for (device_t *d = m_owner->owner(); !r && d; d = d->owner()) r = d->memregion(m_promtag); if (!r) { mm_fatal("no colour PROMs", m_promtag); return; } const u8 *p = r->base(); for (u32 i = 0; i < m_entries; i++) set_pen_color(i, pal4bit(p[i]), pal4bit(p[i + m_entries]), pal4bit(p[i + 2 * m_entries])); }
	if (m_icall) m_icall(m_iobj, m_imf, *this);
}
static u32 contrast(u32 c, float k) { u32 r = 0; for (int s = 16; s >= 0; s -= 8) { int v = int(float((c >> s) & 255) * k); r |= u32(v > 255 ? 255 : v) << s; } return r; }
u16 *palette_device::shadow_table() { s_shade = this; if (!m_shtab) { m_shtab = static_cast<u16 *>(mm_alloc(m_entries * 2, MM_COLD)); for (u32 i = 0; i < m_entries; i++) m_shtab[i] = u16(i); } return m_shtab; }
void palette_device::shade() { if (m_shtab && mm_shadow) for (u32 i = 0; i < m_entries; i++) if (m_shtab[i] < m_entries) m_out[i + mm_shadow] = m_out[m_shtab[i]]; }
void MM_HOTF(palette_device::conv)(pen_t p) { u32 c = m_indirects ? u32(m_irgb[m_ind[p]]) : u32(m_rgb[p]); if (m_contrast != 1) c = contrast(c, m_contrast); if (m_pc && m_pc[p] != 255) c = contrast(c, m_pc[p] * (1.0f / 255)); m_out[p] = canvas(c); if (m_shadows) m_out[p + mm_shadow] = canvas(contrast(c, m_shfactor)); }
void palette_device::set_pen_contrast(pen_t p, double k) { if (p >= m_entries) return; if (!m_pc) { if (k == 1) return; m_pc = static_cast<u8 *>(mm_alloc(m_entries, MM_COLD)); memset(m_pc, 255, m_entries); } const u8 v = u8(k >= 1 ? 255 : k <= 0 ? 0 : k * 255 + 0.5); if (m_pc[p] != v) { m_pc[p] = v; conv(p); } }
void palette_device::set_pen_indirect(pen_t p, indirect_pen_t i) { if (p < m_entries && i < m_indirects) { m_ind[p] = i; conv(p); } }
void MM_HOTF(palette_device::set_indirect_color)(int i, rgb_t c) { if (u32(i) >= m_indirects || u32(m_irgb[i]) == u32(c)) return; m_irgb[i] = c; const u16 v = canvas(c); for (u32 p = 0; p < m_entries; p++) if (m_ind[p] == i) { if (m_shadows) conv(p); else m_out[p] = v; } }
rgb_t palette_device::decode(u32 x) const
{
	switch (m_format)
	{
	case RGBx_444: return rgb_t(pal4bit(u8(x >> 12)), pal4bit(u8(x >> 8)), pal4bit(u8(x >> 4)));
	case xBGR_444: return rgb_t(pal4bit(u8(x)), pal4bit(u8(x >> 4)), pal4bit(u8(x >> 8)));
	case xRBG_444: return rgb_t(pal4bit(u8(x >> 8)), pal4bit(u8(x)), pal4bit(u8(x >> 4)));
	case xBRG_444: return rgb_t(pal4bit(u8(x >> 4)), pal4bit(u8(x)), pal4bit(u8(x >> 8)));
	case xRGB_444: return rgb_t(pal4bit(u8(x >> 8)), pal4bit(u8(x >> 4)), pal4bit(u8(x)));
	case xBGR_555: return rgb_t(pal5bit(u8(x)), pal5bit(u8(x >> 5)), pal5bit(u8(x >> 10)));
	case IRGB_4444: { const u32 i = pal4bit(u8(x >> 12)); return rgb_t(u8(i * pal4bit(u8(x >> 8)) >> 8), u8(i * pal4bit(u8(x >> 4)) >> 8), u8(i * pal4bit(u8(x)) >> 8)); }
	case IRGB_1555: { const u8 i = u8(x >> 15 & 1); return rgb_t(pal6bit(u8((x >> 9 & 0x3e) | i)), pal6bit(u8((x >> 4 & 0x3e) | i)), pal6bit(u8((x << 1 & 0x3e) | i))); }
	case xRGB_555: return rgb_t(pal5bit(u8(x >> 10)), pal5bit(u8(x >> 5)), pal5bit(u8(x)));
	case RRRRGGGGBBBBRGBx: return rgb_t(pal5bit(u8(((x >> 11) & 0x1e) | ((x >> 3) & 1))), pal5bit(u8(((x >> 7) & 0x1e) | ((x >> 2) & 1))), pal5bit(u8(((x >> 3) & 0x1e) | ((x >> 1) & 1))));
	case RGB_332: return rgb_t(pal3bit(u8(x >> 5)), pal3bit(u8(x >> 2)), pal2bit(u8(x)));
	case RGBx_555: return rgb_t(pal5bit(u8(x >> 11)), pal5bit(u8(x >> 6)), pal5bit(u8(x >> 1)));
	case xGRB_555: return rgb_t(pal5bit(u8(x >> 5)), pal5bit(u8(x >> 10)), pal5bit(u8(x)));
	case xBGRBBBBGGGGRRRR_bit0: return rgb_t(pal5bit(u8(((x << 1) & 0x1e) | ((x >> 12) & 1))), pal5bit(u8(((x >> 3) & 0x1e) | ((x >> 13) & 1))), pal5bit(u8(((x >> 7) & 0x1e) | ((x >> 14) & 1))));
	case xBGR_888: return rgb_t(u8(x), u8(x >> 8), u8(x >> 16));
	case xRGB_888: return rgb_t(u8(x >> 16), u8(x >> 8), u8(x));
	default: return rgb_t(0);
	}
}
void MM_HOTF(palette_device::update)(u32 e)
{
	u32 x; const int n = m_func ? m_fbytes : m_format == RGB_332 ? 1 : m_format >= xBGR_888 ? 4 : 2;
	if (n == 1) x = m_base[e];
	else if (m_ext) { x = n == 4 ? u32(m_base[2 * e] | (m_base[2 * e + 1] << 8) | (m_ext[2 * e] << 16)) : u32(m_base[e] | (m_ext[e] << 8)); }
	else if (n == 4) x = u32(m_base[4 * e + 2] | (m_base[4 * e + 3] << 8) | (m_base[4 * e] << 16)); /* a 68000's two words */
	else x = m_big ? u32((m_base[2 * e] << 8) | m_base[2 * e + 1]) : u32(m_base[2 * e] | (m_base[2 * e + 1] << 8));
	const rgb_t c = m_func ? m_func(x) : decode(x); if (m_indirects) set_indirect_color(int(e), c); else if (e < m_entries && u32(m_rgb[e]) != u32(c)) { m_rgb[e] = c; conv(e); }
}
static inline u32 bpe(const palette_device &p) { if (p.m_func) return p.m_ext && p.m_fbytes > 1 ? p.m_fbytes / 2u : p.m_fbytes; if (p.m_format == palette_device::RGB_332) return 1; return (p.m_format >= palette_device::xBGR_888 ? 4u : 2u) / (p.m_ext ? 2 : 1); }
void MM_HOTF(palette_device::write8)(offs_t o, u8 d) { m_base[o] = d; update(o / bpe(*this)); }
void MM_HOTF(palette_device::write8_ext)(offs_t o, u8 d) { m_ext[o] = d; update(o / bpe(*this)); }
void palette_device::write_indirect(offs_t o, u8 d) { write8(o, d); } void palette_device::write_indirect_ext(offs_t o, u8 d) { write8_ext(o, d); }
void MM_HOTF(palette_device::write16)(offs_t o, u16 data, u16 mem_mask) { u16 *p = reinterpret_cast<u16 *>(m_base) + o; COMBINE_DATA(p); update(2 * o / bpe(*this)); }
void MM_HOTF(palette_device::write16_ext)(offs_t o, u16 data, u16 mem_mask) { u16 *p = reinterpret_cast<u16 *>(m_ext) + o; COMBINE_DATA(p); update(2 * o / bpe(*this)); }
u32 palette_device::transpen_mask(gfx_element &g, u32 color, indirect_pen_t t) const
{ const u32 e = g.colorbase() + (color % g.colors()) * g.granularity(); u32 m = 0; for (u32 i = 0; i < 32 && i < g.depth(); i++) if (e + i < m_entries && m_ind[e + i] == t) m |= 1u << i; return m; }

/* --- graphics ------------------------------------------------------------------------- */
const gfx_layout gfx_8x8x2_planar = {8, 8, RGN_FRAC(1, 2), 2, {RGN_FRAC(1, 2), RGN_FRAC(0, 2)}, {STEP8(0, 1)}, {STEP8(0, 8)}, 64};
const gfx_layout gfx_8x8x3_planar = {8, 8, RGN_FRAC(1, 3), 3, {RGN_FRAC(2, 3), RGN_FRAC(1, 3), RGN_FRAC(0, 3)}, {STEP8(0, 1)}, {STEP8(0, 8)}, 64};
const gfx_layout gfx_8x8x4_planar = {8, 8, RGN_FRAC(1, 4), 4, {RGN_FRAC(3, 4), RGN_FRAC(2, 4), RGN_FRAC(1, 4), RGN_FRAC(0, 4)}, {STEP8(0, 1)}, {STEP8(0, 8)}, 64};
const gfx_layout gfx_8x8x1 = {8, 8, RGN_FRAC(1, 1), 1, {0}, {STEP8(0, 1)}, {STEP8(0, 8)}, 64};
const gfx_layout gfx_8x8x4_packed_msb = {8, 8, RGN_FRAC(1, 1), 4, {STEP4(0, 1)}, {STEP8(0, 4)}, {STEP8(0, 32)}, 256};
const gfx_layout gfx_16x16x4_packed_msb = {16, 16, RGN_FRAC(1, 1), 4, {STEP4(0, 1)}, {STEP16(0, 4)}, {STEP16(0, 64)}, 1024};
const gfx_layout gfx_8x8x4_row_2x2_group_packed_msb = {16, 16, RGN_FRAC(1, 1), 4, {STEP4(0, 1)}, {STEP8(0, 4), STEP8(4 * 8 * 8, 4)}, {STEP8(0, 4 * 8), STEP8(4 * 8 * 8 * 2, 4 * 8)}, 16 * 16 * 4};
const gfx_layout gfx_8x8x8_raw = {8, 8, RGN_FRAC(1, 1), 8, {STEP8(0, 1)}, {STEP8(0, 8)}, {STEP8(0, 64)}, 512};
const gfx_layout gfx_16x16x8_raw = {16, 16, RGN_FRAC(1, 1), 8, {STEP8(0, 1)}, {STEP16(0, 8)}, {STEP16(0, 128)}, 2048};
#define LSB8(o) (o) + 4, (o), (o) + 12, (o) + 8, (o) + 20, (o) + 16, (o) + 28, (o) + 24
const gfx_layout gfx_8x8x4_packed_lsb = {8, 8, RGN_FRAC(1, 1), 4, {STEP4(0, 1)}, {LSB8(0)}, {STEP8(0, 32)}, 256};
const gfx_layout gfx_16x16x4_packed_lsb = {16, 16, RGN_FRAC(1, 1), 4, {STEP4(0, 1)}, {LSB8(0), LSB8(32)}, {STEP16(0, 64)}, 1024};
const gfx_layout gfx_8x8x4_row_2x2_group_packed_lsb = {16, 16, RGN_FRAC(1, 1), 4, {STEP4(0, 1)}, {LSB8(0), LSB8(256)}, {STEP8(0, 32), STEP8(512, 32)}, 1024};
const gfx_layout gfx_8x8x4_col_2x2_group_packed_msb = {16, 16, RGN_FRAC(1, 1), 4, {STEP4(0, 1)}, {STEP8(0, 4), STEP8(4 * 8 * 16, 4)}, {STEP16(0, 4 * 8)}, 16 * 16 * 4};
const gfx_layout gfx_16x16x4_planar = {16, 16, RGN_FRAC(1, 4), 4, {RGN_FRAC(3, 4), RGN_FRAC(2, 4), RGN_FRAC(1, 4), RGN_FRAC(0, 4)}, {STEP16(0, 1)}, {STEP16(0, 16)}, 256};

static u32 frac(u32 o, u32 bits) { return IS_FRAC(o) ? u32(u64(FRAC_NUM(o)) * bits / FRAC_DEN(o)) + FRAC_OFFSET(o) : o; }
void gfx_element::decode(u32 first, u32 n)
{
	if (m_src == reinterpret_cast<const u8 *>(m_data)) return;
	const gfx_layout &l = *m_layout; const u32 bits = m_srclen * 8, all = (m_whole ? m_whole : m_srclen) * 8; u32 plane[8]; for (int p = 0; p < l.planes; p++) plane[p] = frac(l.planeoffset[p], all);
	u32 xo[256], yo[256]; for (int i = 0; i < m_w && i < 256; i++) xo[i] = frac(l.extxoffs ? l.extxoffs[i] : l.xoffset[i], all); for (int i = 0; i < m_h && i < 256; i++) yo[i] = frac(l.extyoffs ? l.extyoffs[i] : l.yoffset[i], all);
	for (u32 c = first; c < first + n; c++)
	{
		u32 *d = m_data + c * m_words; const u32 base = c * l.charincrement; u32 use = 0;
		for (int y = 0; y < m_h; y++, d += m_wpr)
		{
			for (int w = 0; w < m_wpr; w++) d[w] = 0;
			for (int x = 0; x < m_w; x++)
			{
				u32 v = 0; const u32 at = base + yo[y] + xo[x];
				for (int p = 0; p < l.planes; p++) { const u32 b = at + plane[p]; v <<= 1; if (b < bits && (m_src[(b >> 3) ^ m_xorfix] & (0x80 >> (b & 7)))) v |= 1; }
				if (m_bpp == 4) d[x >> 3] |= v << ((x & 7) * 4); else d[x >> 2] |= v << ((x & 3) * 8);
				if (v < 32) use |= 1u << v; else use |= 1u << 31;
			}
		}
		if (m_usage) m_usage[c] = use;
	}
}
void gfx_element::mark_dirty(u32 c) { if (c >= m_total) return; if (m_dirty) m_dirty[c] = 1; else decode(c, 1); }
void gfx_element::mark_all_dirty() { if (m_dirty) memset(m_dirty, 1, m_total); else decode(0, m_total); }
u8 gfx_element::getpixel(u32 c, int x, int y) const { const u32 *d = m_data + c * m_words + y * m_wpr; return m_bpp == 4 ? u8((d[x >> 3] >> ((x & 7) * 4)) & 15) : u8(d[x >> 2] >> ((x & 3) * 8)); }
void gfx_element::merge(gfx_element &o, int shift, u32 mask)
{
	const u32 wpr = (m_w + 3) / 4, words = wpr * m_h; u32 *n = static_cast<u32 *>(mm_alloc(m_total * words * 4, MM_COLD));
	for (u32 c = 0; c < m_total; c++) for (int y = 0; y < m_h; y++) for (int x = 0; x < m_w; x += 4) { u32 w = 0; for (int k = 0; k < 4 && x + k < m_w; k++) w |= ((getpixel(c, x + k, y) & 15u) | ((o.getpixel(c % o.m_total, x + k, y) & mask) << shift)) << (8 * k); n[c * words + u32(y) * wpr + u32(x / 4)] = w; }
	m_data = n; m_bpp = 8; m_wpr = u16(wpr); m_words = words; m_usage = nullptr;
}
const u8 *gfx_element::get_data(u32 c)
{ static u8 *b; static running_machine *of; if (of != g_machine) { of = g_machine; b = static_cast<u8 *>(mm_alloc(64 * 64, MM_HOT)); } c %= m_total; fresh(c); for (int y = 0; y < m_h; y++) for (int x = 0; x < m_w; x++) b[y * m_w + x] = getpixel(c, x, y); return b; }
/* The big sets: their graphics are turned into the pixels' order where they
 * are. A tile whose planes are in parts of the ROM far from each other is
 * brought together first (a shuffle of blocks, along its cycles). */
struct inplace_t { const u8 *base; u32 bytes, block; const gfx_layout *l; int w, h; u16 *inv; inplace_t *next; };
static inplace_t *s_inplace; static running_machine *s_inplace_of;
static bool selfsame(const gfx_element &g, const memory_region &r, u32 &parts, u32 &block)
{
	const gfx_layout &l = *g.m_layout; if (!mm_tight || g.m_bpp != 4 || r.m_bytes < 0x20000 || (g.m_w & 7) || r.m_bytes != g.m_total * g.m_words * 4 || g.m_words > 256) return false;
	parts = 1; for (int p = 0; p < l.planes; p++) if (IS_FRAC(l.planeoffset[p])) parts = std::max<u32>(parts, FRAC_DEN(l.planeoffset[p]));
	for (int p = 0; p < l.planes; p++) if (IS_FRAC(l.planeoffset[p]) && parts % FRAC_DEN(l.planeoffset[p])) return false;
	for (int i = 0; i < g.m_w; i++) if (IS_FRAC((l.extxoffs ? l.extxoffs[i] : l.xoffset[i]))) return false;
	block = l.charincrement / 8; return !(l.charincrement & 7) && block * parts == g.m_words * 4;
}
void *mm_tmp(u32 n); void mm_tmp_free(void *p);
static void turn(gfx_element &g, memory_region &r, u32 parts, u32 block)
{
	const gfx_layout &l = *g.m_layout; u8 *b = r.m_base; const u32 all = g.m_total * parts; u8 tmp[2][1024];
	if (parts > 1)
	{
		/* block p * total + c goes to c * parts + p */
		u8 *done = static_cast<u8 *>(mm_tmp((all + 7) / 8)); if (!done) { mm_fatal("out of memory", "graphics"); return; } memset(done, 0, (all + 7) / 8);
		for (u32 i = 0; i < all; i++) if (!(done[i >> 3] & (1u << (i & 7))))
		{
			u32 at = i; int k = 0; memcpy(tmp[0], b + at * block, block);
			do { const u32 to = (at % g.m_total) * parts + at / g.m_total; memcpy(tmp[!k], b + to * block, block); memcpy(b + to * block, tmp[k], block); done[to >> 3] |= u8(1u << (to & 7)); k = !k; at = to; } while (at != i);
		}
		mm_tmp_free(done);
	}
	u32 off[4]; for (int p = 0; p < l.planes; p++) { const u32 o = l.planeoffset[p]; off[p] = IS_FRAC(o) ? FRAC_NUM(o) * (parts / FRAC_DEN(o)) * block * 8 + FRAC_OFFSET(o) : o; }
	u16 *bit = static_cast<u16 *>(mm_tmp(size_t(g.m_w) * g.m_h * l.planes * 2)); if (!bit) { mm_fatal("out of memory", "graphics"); return; }
	{ u16 *q = bit; for (int y = 0; y < g.m_h; y++) for (int x = 0; x < g.m_w; x++) for (int p = 0; p < l.planes; p++) *q++ = u16((l.extyoffs ? l.extyoffs[y] : l.yoffset[y]) + (l.extxoffs ? l.extxoffs[x] : l.xoffset[x]) + off[p]); }
	const u32 size = block * parts; const int npix = g.m_w * g.m_h;
	for (u32 c = 0; c < g.m_total; c++)
	{
		memcpy(tmp[0], b + c * size, size); u32 *d = g.m_data + c * g.m_words, use = 0, w = 0; const u16 *q = bit;
		for (int i = 0; i < npix; i++)
		{
			u32 v = 0; for (int p = 0; p < l.planes; p++) { const u32 o = *q++; v = (v << 1) | ((tmp[0][o >> 3] >> (7 - (o & 7))) & 1); }
			use |= 1u << v; w |= v << ((i & 7) * 4); if ((i & 7) == 7) { *d++ = w; w = 0; }
		}
		g.m_usage[c] = use;
	}
	/* the way back, for the programs that read their graphics (parts == 1) */
	if (s_inplace_of != g_machine) { s_inplace_of = g_machine; s_inplace = nullptr; }
	inplace_t *n = static_cast<inplace_t *>(mm_alloc(sizeof(inplace_t), MM_COLD)); n->base = b; n->bytes = r.m_bytes; n->block = size; n->l = &l; n->w = g.m_w; n->h = g.m_h; n->next = s_inplace; s_inplace = n;
	n->inv = static_cast<u16 *>(mm_alloc(size * 16, MM_COLD)); memset(n->inv, 0xff, size * 16);
	for (int i = 0; i < npix; i++) for (int p = 0; p < l.planes; p++) if (bit[i * l.planes + p] < size * 8) n->inv[bit[i * l.planes + p]] = u16(i * 4 + (l.planes - 1 - p));
	mm_tmp_free(bit);
}
u8 mm_gfx_byte(const u8 *base, u32 a)
{
	if (s_inplace_of == g_machine) for (const inplace_t *n = s_inplace; n; n = n->next) if (n->base == base && a < n->bytes)
	{
		const u32 *d = reinterpret_cast<const u32 *>(base + a / n->block * n->block); const u32 o = a % n->block * 8; u8 v = 0;
		for (int i = 0; i < 8; i++) { const u32 k = n->inv[o + i]; v = u8(v << 1); if (k != 0xffff) v |= (d[k >> 5] >> (k & 31)) & 1; } return v;
	}
	return base[a];
}
gfx_element *mm_new_gfx(const gfx_decode_entry &e, memory_region *r, palette_device *pal, bool alone)
{
	gfx_element *g = new (mm_alloc(sizeof(gfx_element), MM_HOT)) gfx_element; const gfx_layout &l = *e.layout; g->m_layout = &l; g->m_w = g->m_dw = l.width; g->m_h = g->m_dh = l.height; g->m_pal = pal; g->m_src = r->base() + e.start; g->m_srclen = r->bytes() - e.start; g->m_whole = r->bytes();
	/* a fraction is of the whole region, as in MAME */
	const u32 bits = r->bytes() * 8; u32 total = l.total; if (IS_FRAC(total)) total = u32(u64(bits / l.charincrement) * FRAC_NUM(total) / FRAC_DEN(total)); g->m_total = total ? total : 1; if (e.start) g->m_srclen = r->bytes() - e.start;
	g->m_colorbase = e.color_base; g->m_palbase = pal ? pal->m_penbase : 0; g->m_colors = e.colors; g->m_gran = u16(1u << l.planes); g->m_bpp = l.planes > 4 ? 8 : 4; g->m_wpr = u16(g->m_bpp == 4 ? (g->m_w + 7) / 8 : (g->m_w + 3) / 4); g->m_words = u32(g->m_wpr) * g->m_h;
	g->m_usage = static_cast<u32 *>(mm_alloc(g->m_total * 4, MM_COLD)); u32 parts, block; if (alone && !e.start && selfsame(*g, *r, parts, block)) { g->m_data = reinterpret_cast<u32 *>(r->m_base); turn(*g, *r, parts, block); return g; }
	g->m_data = static_cast<u32 *>(mm_alloc(g->m_total * g->m_words * 4, MM_COLD));
	g->decode(0, g->m_total); return g;
}
/* two entries that differ in their colours only have their pixels once */
static gfx_element *one_of(const gfx_decode_entry *e, int i, gfx_element *const *made, memory_region *r, palette_device *pal)
{
	bool alone = true;
	for (int k = 0; e[k].layout && k < 16; k++) if (k != i && e[i].region && e[k].region && !strcmp(e[k].region, e[i].region))
	{
		if (e[k].layout != e[i].layout || e[k].start != e[i].start) { alone = false; continue; }
		if (k < i && made[k]) { gfx_element *g = new (mm_alloc(sizeof(gfx_element), MM_HOT)) gfx_element(*made[k]); g->m_colorbase = e[i].color_base; g->m_colors = e[i].colors; return g; }
	}
	return mm_new_gfx(e[i], r, pal, alone);
}
gfxdecode_device::gfxdecode_device(const machine_config &mc, const char *tag, device_t *o, u32 clk) : device_t(mc, GFXDECODE, tag, o, clk) { m_isgfx = true; }
/* graphics that the program makes in its RAM: its place comes later (set_source) */
static memory_region *in_ram(const gfx_decode_entry &e, const memory_share *of = nullptr)
{
	u32 top = 0; for (int p = 0; p < e.layout->planes; p++) top = std::max(top, e.layout->planeoffset[p]); const u32 n = of && IS_FRAC(e.layout->total) ? u32(of->m_bytes) : (e.layout->total * e.layout->charincrement + top) / 8; memory_region *r = new (mm_alloc(sizeof(memory_region), MM_COLD)) memory_region; r->m_name = ""; r->m_bytes = n; r->m_width = 1; r->m_base = static_cast<u8 *>(mm_alloc(n, MM_COLD)); return r;
}
gfx_element *device_gfx_interface::ram_gfx(int n, const gfx_layout &l, const void *src, u32 colors, u32 base, u32 fix)
{ const gfx_decode_entry q = {nullptr, 0, &l, u16(base), u16(colors), 1}; gfx_element *g = mm_new_gfx(q, in_ram(q), m_pal, false); g->m_xorfix = fix; g->m_dirty = static_cast<u8 *>(mm_alloc(g->m_total, MM_HOT)); g->set_source(static_cast<const u8 *>(src)); return m_gfx[n] = g; }
void gfxdecode_device::device_post_config()
{
	device_t *p = m_owner ? m_owner->subdevice(m_paltag) : nullptr; m_pal = static_cast<palette_device *>(p); if (!p) mm_fatal("no palette", m_paltag);
	for (int i = 0; m_info && m_info[i].layout && i < 26; i++) {
		if (!m_info[i].region) { gfx_decode_entry q = m_info[i]; q.start = 0; m_gfx[i] = mm_new_gfx(q, in_ram(q), m_pal, false); m_gfx[i]->m_dirty = static_cast<u8 *>(mm_alloc(m_gfx[i]->m_total, MM_HOT)); continue; }
		memory_region *r = m_owner->memregion(m_info[i].region); if (!r && (m_info[i].flags & 1)) { gfx_decode_entry q = m_info[i]; q.start = 0; m_gfx[i] = mm_new_gfx(q, in_ram(q, m_owner->memshare(m_info[i].region)), m_pal, false); m_gfx[i]->m_dirty = static_cast<u8 *>(mm_alloc(m_gfx[i]->m_total, MM_HOT)); if (memory_share *s = m_owner->memshare(m_info[i].region)) m_gfx[i]->set_source(static_cast<u8 *>(s->ptr()) + m_info[i].start); continue; } if (!r) { mm_fatal("no graphics region", m_info[i].region); return; } m_gfx[i] = one_of(m_info, i, m_gfx, r, m_pal);
	}
}
void device_gfx_interface::decode_gfx()
{
	if (m_gfx[0] || !m_info) { if (m_paltag && !m_pal) m_pal = static_cast<palette_device *>(m_dev->owner()->subdevice(m_paltag)); return; }
	device_t *o = m_dev->owner(); device_t *p = m_paltag ? m_dev->subdevice(m_paltag) : nullptr; if (!p && m_paltag) p = o->subdevice(m_paltag); m_pal = static_cast<palette_device *>(p); if (!p) mm_fatal("no palette", m_paltag);
	for (int i = 0; m_info && m_info[i].layout && i < 8; i++) { memory_region *r = (m_info[i].region[0] ? o : m_dev)->memregion(m_info[i].region); if (!r) { mm_fatal("no graphics region", m_info[i].region); return; } m_gfx[i] = one_of(m_info, i, m_gfx, r, m_pal); }
}
/* What is read most to SRAM, once everything else has its place: the tables of
 * the pens each tile uses, the CPUs' fixed ROM pages, small graphics. */
template <typename T> static bool promote(T *&p, u32 bytes, u32 leave) { if (bytes + leave > mm_hot_left()) return false; T *q = static_cast<T *>(mm_alloc(bytes, MM_HOT)); memcpy(q, p, bytes); p = q; return true; }
template <typename F> static void allgfx(F f) { for (device_t *d = g_machine->m_devices; d; d = d->m_next) if (!d->m_removed) { if (d->m_isgfx) for (gfx_element *g : static_cast<gfxdecode_device *>(d)->m_gfx) if (g) f(*g); if (d->m_gfxif) for (gfx_element *g : d->m_gfxif->m_gfx) if (g) f(*g); } }
void mm_promote()
{
	const u32 leave = 2048;
	for (u32 most : {1024u, 4096u}) allgfx([&](gfx_element &g) { if (g.m_total <= most && !g.m_hotuse) g.m_hotuse = promote(g.m_usage, g.m_total * 4, leave); });
	for (cpu_device *c = g_machine->m_cpus; c; c = c->m_nextcpu)
	{
		address_space *s = c->m_space[AS_PROGRAM]; if (!s || !s->m_rd) continue;
		for (address_map_entry *e : s->m_map->m_e)
		{
			if (e->m_rk != address_map_entry::M_ROM || !e->m_mem || (e->m_start & 255) || e->m_view) continue;
			/* as much of it as there is room for, from its end: that is where the interrupts and the 6809s' main loops are */
			const int first = int(e->m_start >> 8), last = int(e->m_end >> 8);
			for (int p = last; p >= first && mm_hot_left() > 256 + leave; p--) { const u8 *src = e->m_mem + (p - first) * 256; if (s->m_rd[p] != src) continue; if (reinterpret_cast<uintptr_t>(src) - reinterpret_cast<uintptr_t>(mm_hot_base()) < mm_hot_used()) break; u8 *q = static_cast<u8 *>(mm_alloc(256, MM_HOT)); memcpy(q, src, 256); s->m_rd[p] = q; }
		}
	}
	allgfx([&](gfx_element &g) { if (!g.m_dirty) promote(g.m_data, g.m_total * g.m_words * 4, leave); });
}

/* One element, clipped, with flips. The inner loops take a word (eight pixels
 * of four bits) at a time, and leave it at once when it has nothing to show. */
/* eight pixels of four bits at once, all of them drawn */
typedef u32 __attribute__((aligned(2), may_alias)) u32_2;
static inline __attribute__((always_inline)) void put8(u16 *d, u32 w, u32 b2)
{ u32_2 *q = reinterpret_cast<u32_2 *>(d); q[0] = b2 + ((w & 15) | ((w & 0xf0) << 12)); w >>= 8; q[1] = b2 + ((w & 15) | ((w & 0xf0) << 12)); w >>= 8; q[2] = b2 + ((w & 15) | ((w & 0xf0) << 12)); w >>= 8; q[3] = b2 + ((w & 15) | ((w >> 4) << 16)); }
static inline __attribute__((always_inline)) void put8r(u16 *d, u32 w, u32 b2)
{ u32_2 *q = reinterpret_cast<u32_2 *>(d); q[3] = b2 + (((w & 0xf0) >> 4) | ((w & 15) << 16)); w >>= 8; q[2] = b2 + (((w & 0xf0) >> 4) | ((w & 15) << 16)); w >>= 8; q[1] = b2 + (((w & 0xf0) >> 4) | ((w & 15) << 16)); w >>= 8; q[0] = b2 + ((w >> 4) | ((w & 15) << 16)); }
/* PRI 1: a sprite's: drawn where pmask lets it over what is there, and marked; 2: a tile's: marked with pri2 */
enum { P_NONE = 0, P_SPRITE, P_TILE };
template <int BPP, int PRI, bool SPR = false> static inline __attribute__((always_inline)) void blit(const gfx_element &g, bitmap_ind16 &b, s32 x0, s32 x1, s32 y0, s32 y1, s32 x, s32 y, const u32 *data, u32 base, bool fx, bool fy, u32 tm, bitmap_ind8 *pri, u32 pmask, u32 pri2 = 0, bool solid = false)
{
	const int per = BPP == 4 ? 8 : 4, sh = BPP == 4 ? 3 : 2; const u32 pm = BPP == 4 ? 15 : 255; const bool one = tm && !(tm & (tm - 1)) && tm <= 0x8000; const u32 empty = one ? u32(__builtin_ctz(tm)) * 0x11111111u : 0; const bool allz = (tm & 1) || (one && BPP == 4); const int w1 = g.m_dw - 1 + g.m_ox, h1 = g.m_dh - 1, ox = g.m_ox; const u32 b2 = base * 0x10001;
	for (s32 py = y0; py <= y1; py++)
	{
		const u32 *row = data + (fy ? h1 - (py - y) : py - y) * g.m_wpr; u16 *d = &b.pix(py, x0); u8 *p = PRI ? &pri->pix(py, x0) : nullptr; s32 px = x0;
		if (PRI == P_TILE && solid) { u8 *q = p; if (pmask == 0) for (s32 n = x1 - x0; n >= 0; n--) *q++ = u8(pri2); else for (s32 n = x1 - x0; n >= 0; n--, q++) *q = u8((*q & pmask) | pri2); }
		while (px <= x1)
		{
			int sx = fx ? w1 - (px - x) : px - x + ox; u32 w = row[sx >> sh]; int k = sx & (per - 1); int n = fx ? k + 1 : per - k; if (n > x1 - px + 1) n = x1 - px + 1;
			if (allz && w == (BPP == 4 ? empty : 0)) { px += n; d += n; if (PRI) p += n; continue; }
			if (BPP == 4 && PRI != P_SPRITE && solid && n == 8) { if (fx) put8r(d, w, b2); else put8(d, w, b2); px += 8; d += 8; if (PRI) p += 8; continue; }
			if (SPR && BPP == 4 && PRI == P_NONE && n == 8 && tm == 1)
			{
				/* pen 0 transparent, eight pixels: the usual tile of a front layer */
				#define MM_PX(i, v) { const u32 q = (v); if (q) { d[i] = u16(base + q); if (PRI == P_TILE && !solid) p[i] = u8((p[i] & pmask) | pri2); } }
				if (!fx) { MM_PX(0, w & 15) MM_PX(1, w >> 4 & 15) MM_PX(2, w >> 8 & 15) MM_PX(3, w >> 12 & 15) MM_PX(4, w >> 16 & 15) MM_PX(5, w >> 20 & 15) MM_PX(6, w >> 24 & 15) MM_PX(7, w >> 28) }
				else { MM_PX(7, w & 15) MM_PX(6, w >> 4 & 15) MM_PX(5, w >> 8 & 15) MM_PX(4, w >> 12 & 15) MM_PX(3, w >> 16 & 15) MM_PX(2, w >> 20 & 15) MM_PX(1, w >> 24 & 15) MM_PX(0, w >> 28) }
				px += 8; d += 8; if (PRI) p += 8; continue;
			}
			auto dot = [&](u32 v, int i) __attribute__((always_inline)) {
				if (v < 32 && ((tm >> v) & 1)) return;
				if (PRI == P_SPRITE) { u8 &q = p[i]; if (!((pmask >> (q & 31)) & 1)) *d = u16(base + v); q = 31; }
				else { *d = u16(base + v); if (PRI == P_TILE && !solid) p[i] = u8((p[i] & pmask) | pri2); } };
			if (!fx) { w >>= k * BPP; for (int i = 0; i < n; i++, w >>= BPP, d++) dot(w & pm, i); }
			else { w <<= (per - 1 - k) * BPP; for (int i = 0; i < n; i++, w <<= BPP, d++) dot(w >> (32 - BPP), i); }
			px += n; if (PRI) p += n;
		}
	}
}
void MM_HOTF(gfx_element::draw)(bitmap_ind16 &b, const rectangle &r0, u32 code, u32 color, int fx, int fy, s32 x, s32 y, u32 tm, bitmap_ind8 *pri, u32 pmask)
{
	/* a driver's own clip may reach outside the strip */
	const rectangle &w = b.m_win; rectangle r; r.min_x = std::max(r0.min_x, w.min_x); r.max_x = std::min(r0.max_x, w.max_x); r.min_y = std::max(r0.min_y, w.min_y); r.max_y = std::min(r0.max_y, w.max_y);
	const s32 x0 = x < r.min_x ? r.min_x : x, x1 = x + m_dw - 1 > r.max_x ? r.max_x : x + m_dw - 1; if (x0 > x1) return;
	const s32 y0 = y < r.min_y ? r.min_y : y, y1 = y + m_dh - 1 > r.max_y ? r.max_y : y + m_dh - 1; if (y0 > y1) return;
	if (code >= m_total) code %= m_total;
	if (color >= m_colors) color %= m_colors;
	fresh(code); if (m_usage && !(m_usage[code] & ~tm)) return;
	const u32 base = m_palbase + m_colorbase + m_gran * color; const u32 *d = m_data + code * m_words + m_oy * m_wpr;
	const bool solid = m_usage && !(m_usage[code] & tm);
	if (m_bpp == 4) { if (pri) blit<4, P_SPRITE>(*this, b, x0, x1, y0, y1, x, y, d, base, fx, fy, tm, pri, pmask); else blit<4, P_NONE, true>(*this, b, x0, x1, y0, y1, x, y, d, base, fx, fy, tm, pri, pmask, 0, solid); }
	else { if (pri) blit<8, P_SPRITE>(*this, b, x0, x1, y0, y1, x, y, d, base, fx, fy, tm, pri, pmask); else blit<8, P_NONE>(*this, b, x0, x1, y0, y1, x, y, d, base, fx, fy, tm, pri, pmask); }
}
void MM_HOTF(gfx_element::zoom)(bitmap_ind16 &b, const rectangle &r0, u32 code, u32 color, int fx, int fy, s32 x, s32 y, u32 zx, u32 zy, u32 tm, const u8 *table, bitmap_ind8 *pri, u32 pmask)
{
	if (zx == 0x10000 && zy == 0x10000 && !table) { draw(b, r0, code, color, fx, fy, x, y, tm, pri, pmask); return; }
	const rectangle &w = b.m_win; rectangle r; r.min_x = std::max(r0.min_x, w.min_x); r.max_x = std::min(r0.max_x, w.max_x); r.min_y = std::max(r0.min_y, w.min_y); r.max_y = std::min(r0.max_y, w.max_y);
	const s32 dw = s32((u64(zx) * m_dw + 0x8000) >> 16), dh = s32((u64(zy) * m_dh + 0x8000) >> 16); if (dw < 1 || dh < 1) return;
	const s32 x0 = std::max(x, r.min_x), x1 = std::min(x + dw - 1, r.max_x), y0 = std::max(y, r.min_y), y1 = std::min(y + dh - 1, r.max_y); if (x0 > x1 || y0 > y1) return;
	if (code >= m_total) code %= m_total;
	if (color >= m_colors) color %= m_colors;
	fresh(code); if (table) { tm = 0; if (m_gran <= 32) { for (u32 i = 0; i < m_gran; i++) if (table[i] == DRAWMODE_NONE) tm |= 1u << i; if (m_usage && m_bpp == 4 && !(m_usage[code] & ~tm)) return; } } else if (m_usage && !(m_usage[code] & ~tm)) return;
	const u32 base = m_palbase + m_colorbase + m_gran * color; const u32 *data = m_data + code * m_words + m_oy * m_wpr;
	const bool shadows = table && mm_shadow; if (table && m_gran <= 32) { bool any = false; for (u32 i = 0; i < m_gran; i++) if (table[i] > DRAWMODE_SOURCE) any = true; if (!any) { if (zx == 0x10000 && zy == 0x10000) { draw(b, r0, code, color, fx, fy, x, y, tm, pri, pmask); return; } table = nullptr; } }
	s32 dx = s32((u32(m_dw) << 16) / u32(dw)), dy = s32((u32(m_dh) << 16) / u32(dh)); s32 sx0 = 0, sy = 0; if (fx) { sx0 = (dw - 1) * dx; dx = -dx; } if (fy) { sy = (dh - 1) * dy; dy = -dy; } sx0 += (x0 - x) * dx; sy += (y0 - y) * dy;
	for (s32 py = y0; py <= y1; py++, sy += dy)
	{
		const u32 *row = data + (sy >> 16) * m_wpr; u16 *d = &b.pix(py, x0); u8 *p = pri ? &pri->pix(py, x0) : nullptr; s32 sx = sx0;
		for (s32 n = x1 - x0; n >= 0; n--, sx += dx, d++)
		{
			const u32 q = u32(sx >> 16) + m_ox; const u32 v = m_bpp == 4 ? (row[q >> 3] >> ((q & 7) * 4)) & 15 : (row[q >> 2] >> ((q & 3) * 8)) & 255; const u32 k = u32(x1 - x0 - n);
			if (table)
			{
				const u8 t = table[v]; if (t == DRAWMODE_NONE) continue;
				if (t == DRAWMODE_SOURCE) { if (!p) *d = u16(base + v); else { if (!((pmask >> (p[k] & 31)) & 1)) *d = u16(base + v); p[k] = 31; } }
				else if (!p) { if (shadows && *d < mm_shadow) *d = u16(*d + mm_shadow); }
				else if (!(p[k] & 0x80) && !((pmask >> (p[k] & 31)) & 1)) { if (shadows && *d < mm_shadow) *d = u16(*d + mm_shadow); p[k] |= 0x80; }
			}
			else if (v < 32 && ((tm >> v) & 1)) continue;
			else if (!p) *d = u16(base + v);
			else { if (!((pmask >> (p[k] & 31)) & 1)) *d = u16(base + v); p[k] = 31; }
		}
	}
}
void gfx_element::transpen_raw(bitmap_ind16 &d, const rectangle &r, u32 code, u32 colr, int fx, int fy, s32 x, s32 y, u32 tp)
{ const u16 cb = m_colorbase, gr = m_gran; const u32 cs = m_colors; m_colorbase = u16(colr); m_gran = 0; m_colors = 1; draw(d, r, code, 0, fx, fy, x, y, tp < 32 ? 1u << tp : 0); m_colorbase = cb; m_gran = gr; m_colors = cs; }

void gfx_element::prio_transpen_raw(bitmap_ind16 &d, const rectangle &r, u32 code, u32 colr, int fx, int fy, s32 x, s32 y, bitmap_ind8 &p, u32 m, u32 tp)
{ const u16 cb = m_colorbase, gr = m_gran; const u32 cs = m_colors; m_colorbase = u16(colr); m_gran = 0; m_colors = 1; prio_transpen(d, r, code, 0, fx, fy, x, y, p, m, tp); m_colorbase = cb; m_gran = gr; m_colors = cs; }

/* the pens in place; both bitmaps cover the same window */
void copybitmap_trans(bitmap_ind16 &d, const bitmap_ind16 &s, int fx, int fy, s32 x, s32 y, const rectangle &r0, u32 tp)
{ rectangle r = r0; r &= d.m_win; const s32 mx = s.m_win.max_x, my = s.m_win.max_y; for (s32 py = r.min_y; py <= r.max_y; py++) for (s32 px = r.min_x; px <= r.max_x; px++) { const s32 sx = fx ? mx - (px - x) : px - x, sy = fy ? my - (py - y) : py - y; if (!s.m_win.contains(sx, sy)) continue; const u16 v = s.pix(sy, sx); if (v != tp) d.pix(py, px) = v; } }

void copybitmap(bitmap_ind16 &d, const bitmap_ind16 &s, int fx, int fy, s32 x, s32 y, const rectangle &r0)
{ copybitmap_trans(d, s, fx, fy, x, y, r0, ~0u); }
/* the source goes round; the lines that are asked for only */
void copyscrollbitmap_trans(bitmap_ind16 &d, const bitmap_ind16 &s, u32 nr, const s32 *rs, u32 nc, const s32 *cs, const rectangle &r0, u32 tp)
{
	rectangle r = r0; r &= d.m_win; const s32 w = s.width(), h = s.height(); if (w <= 0 || h <= 0) return;
	if (nr && nc <= 1) /* the usual one: each line has its place, and that is worked out once for the line */
	{
		for (s32 y = r.min_y; y <= r.max_y; y++)
		{
			s32 sy = y; if (nc) { sy = (y - cs[0]) % h; if (sy < 0) sy += h; } if (sy >= h) continue;
			s32 sx = (r.min_x - rs[u32(sy) * nr / u32(h)]) % w; if (sx < 0) sx += w; const u16 *q = &s.pix(sy, 0); u16 *o = &d.pix(y, r.min_x);
			for (s32 n = r.max_x - r.min_x; n >= 0; n--, o++) { const u16 v = q[sx]; if (v != tp) *o = v; if (++sx == w) sx = 0; }
		}
		return;
	}
	for (s32 y = r.min_y; y <= r.max_y; y++) for (s32 x = r.min_x; x <= r.max_x; x++)
	{
		s32 sx = x, sy = y;
		if (nc > 1) { if (nr) { sx = (x - rs[0]) % w; if (sx < 0) sx += w; } sy = (y - cs[u32(sx) * nc / u32(w)]) % h; if (sy < 0) sy += h; }
		else { if (nc) { sy = (y - cs[0]) % h; if (sy < 0) sy += h; } if (nr) { sx = (x - rs[u32(sy) * nr / u32(h)]) % w; if (sx < 0) sx += w; } }
		if (sx >= w || sy >= h) continue; const u16 v = s.pix(sy, sx); if (v != tp) d.pix(y, x) = v;
	}
}
void copyscrollbitmap(bitmap_ind16 &d, const bitmap_ind16 &s, u32 nr, const s32 *rs, u32 nc, const s32 *cs, const rectangle &r) { copyscrollbitmap_trans(d, s, nr, rs, nc, cs, r, ~0u); }
void draw_scanline16(bitmap_ind16 &d, s32 x, s32 y, s32 n, const u16 *src, const pen_t *) { if (y < d.m_win.min_y || y > d.m_win.max_y) return; for (s32 i = 0; i < n; i++, x++) if (x >= d.m_win.min_x && x <= d.m_win.max_x) d.pix(y, x) = src[i]; }
void draw_scanline8(bitmap_ind16 &d, s32 x, s32 y, s32 n, const u8 *src, const pen_t *) { if (y < d.m_win.min_y || y > d.m_win.max_y) return; for (s32 i = 0; i < n; i++, x++) if (x >= d.m_win.min_x && x <= d.m_win.max_x) d.pix(y, x) = src[i]; }

/* --- tilemaps ----------------------------------------------------------------------------- */
tilemap_t &tilemap_manager::add(gfx_element *const *d, tilemap_get_info_delegate i, tilemap_mapper_delegate m, int std, u16 tw, u16 th, u32 c, u32 r)
{
	tilemap_t *t = new tilemap_t(i); t->m_dec = d; t->m_map = m; t->m_std = std; t->m_tw = tw; t->m_th = th; t->m_nc = u16(c); t->m_nr = u16(r); t->m_w = tw * c; t->m_h = th * r; tilemap_t **p = &m_list; while (*p) p = &(*p)->m_next; *p = t; return *t;
}
void tilemap_t::set_scroll_rows(u32 n) { if (n == m_srows) return; s32 *p = static_cast<s32 *>(mm_alloc(n * 4, MM_HOT)); memcpy(p, m_rs, std::min(n, m_srows) * 4); m_rs = p; m_srows = n; }
void tilemap_t::set_scroll_cols(u32 n) { if (n == m_scols) return; s32 *p = static_cast<s32 *>(mm_alloc(n * 4, MM_HOT)); memcpy(p, m_cs, std::min(n, m_scols) * 4); m_cs = p; m_scols = n; }
static void groups(tilemap_t &t, u32 n)
{
	if (n <= t.m_ngrp) return;
	n = n < 16 ? 16 : n; u32(*p)[2] = static_cast<u32(*)[2]>(mm_alloc(n * 8, MM_HOT)); for (u32 i = 0; i < n; i++) { const u32 k = i < t.m_ngrp ? i : 0; p[i][0] = t.m_mask[k][0]; p[i][1] = t.m_mask[k][1]; } t.m_mask = p; t.m_ngrp = n; t.m_grp = true;
}
void tilemap_t::set_transmask(int g, u32 fg, u32 bg) { groups(*this, u32(g) + 1); m_mask[g][0] = fg; m_mask[g][1] = bg; }
void tilemap_t::configure_groups(gfx_element &g, u32 t) { groups(*this, g.colors()); for (u32 i = 0; i < g.colors(); i++) { m_mask[i][0] = g.palette().transpen_mask(g, i, indirect_pen_t(t)); m_mask[i][1] = ~0u; } }
void tilemap_t::map_pen_to_layer(int g, u32 pen, u8 layer)
{ set_transmask(g, m_grp ? m_mask[g][0] : m_mask0[0][0], m_grp ? m_mask[g][1] : m_mask0[0][1]); u32 *m = m_mask[g]; if (pen < 32) { m[0] = (m[0] & ~(1u << pen)) | ((layer & 0x10) ? 0 : 1u << pen); m[1] = (m[1] & ~(1u << pen)) | ((layer & 0x20) ? 0 : 1u << pen); } }
/* A tile of 8x8 pixels of four bits, the kind most of the tilemaps are made
 * of: what does not change from line to line is worked out once. False: not
 * one of these. x0..y1: the part of it that is drawn. */
template <int PRI> static inline __attribute__((always_inline)) void tile8(bitmap_ind16 &b, bitmap_ind8 *pri, s32 x0, s32 x1, s32 y0, s32 y1, s32 x, s32 y, const u32 *data, u32 base, bool fx, bool fy, bool solid, u32 pmask, u32 pri2)
{
	const u32 lo = u32(x0 - x), hi = u32(x1 - x), b2 = base * 0x10001, m = fx ? (~0u >> (4 * lo)) & (~0u << (4 * (7 - hi))) : (~0u << (4 * lo)) & (~0u >> (4 * (7 - hi)));
	const u32 *row = data + (fy ? 7 - (y0 - y) : y0 - y); const int step = fy ? -1 : 1; u16 *d = &b.pix(y0, x0) - lo; const s32 ds = b.m_row; u8 *p = PRI ? &pri->pix(y0, x0) - lo : nullptr; const s32 ps = PRI ? pri->m_row : 0; const u32 pmw = pmask * 0x01010101u, prw = pri2 * 0x01010101u;
	const bool full = m == ~0u;
	for (s32 n = y1 - y0; n >= 0; n--, row += step, d += ds, p += ps)
	{
		u32 w = *row;
		if (solid)
		{
			if (full)
			{
				if (fx) put8r(d, w, b2); else put8(d, w, b2);
				if (PRI == P_TILE) { struct __attribute__((packed)) un { u32 v[2]; } *q = reinterpret_cast<un *>(p); q->v[0] = (q->v[0] & pmw) | prw; q->v[1] = (q->v[1] & pmw) | prw; }
			}
			else
			{
				#define MM_PS(i, v) { d[i] = u16(base + (v)); if (PRI == P_TILE) p[i] = u8((p[i] & pmask) | pri2); }
				if (!fx) switch (lo)
				{
				case 0: MM_PS(0, w & 15) if (hi == 0) break; /* fall through, all of these */
				case 1: MM_PS(1, w >> 4 & 15) if (hi == 1) break;
				case 2: MM_PS(2, w >> 8 & 15) if (hi == 2) break;
				case 3: MM_PS(3, w >> 12 & 15) if (hi == 3) break;
				case 4: MM_PS(4, w >> 16 & 15) if (hi == 4) break;
				case 5: MM_PS(5, w >> 20 & 15) if (hi == 5) break;
				case 6: MM_PS(6, w >> 24 & 15) if (hi == 6) break;
				default: MM_PS(7, w >> 28)
				}
				else switch (lo)
				{
				case 0: MM_PS(0, w >> 28) if (hi == 0) break;
				case 1: MM_PS(1, w >> 24 & 15) if (hi == 1) break;
				case 2: MM_PS(2, w >> 20 & 15) if (hi == 2) break;
				case 3: MM_PS(3, w >> 16 & 15) if (hi == 3) break;
				case 4: MM_PS(4, w >> 12 & 15) if (hi == 4) break;
				case 5: MM_PS(5, w >> 8 & 15) if (hi == 5) break;
				case 6: MM_PS(6, w >> 4 & 15) if (hi == 6) break;
				default: MM_PS(7, w & 15)
				}
			}
			continue;
		}
		w &= m; if (!w) continue;
		#define MM_PQ(i, v) { const u32 q = (v); if (q) { d[i] = u16(base + q); if (PRI == P_TILE) p[i] = u8((p[i] & pmask) | pri2); } }
		if (!fx) { if (w & 0xffff) { MM_PQ(0, w & 15) MM_PQ(1, w >> 4 & 15) MM_PQ(2, w >> 8 & 15) MM_PQ(3, w >> 12 & 15) } if (w >> 16) { MM_PQ(4, w >> 16 & 15) MM_PQ(5, w >> 20 & 15) MM_PQ(6, w >> 24 & 15) MM_PQ(7, w >> 28) } }
		else { if (w & 0xffff) { MM_PQ(7, w & 15) MM_PQ(6, w >> 4 & 15) MM_PQ(5, w >> 8 & 15) MM_PQ(4, w >> 12 & 15) } if (w >> 16) { MM_PQ(3, w >> 16 & 15) MM_PQ(2, w >> 20 & 15) MM_PQ(1, w >> 24 & 15) MM_PQ(0, w >> 28) } }
	}
}
u32 MM_HOTF(tilemap_t::index)(u32 c, u32 r) const
{
	if (m_std < 0) return m_map.call(m_map.obj, m_map.mf, c, r, m_nc, m_nr);
	if (m_std & 1) c = m_nc - 1 - c;
	if (m_std & 2) r = m_nr - 1 - r;
	return m_std & 4 ? c * m_nr + r : r * m_nc + c;
}
static inline s32 wrap(s32 v, s32 n) { if (v < 0) return n - (-v) % n; return v % n; }
void MM_HOTF(tilemap_t::one)(screen_device &s, bitmap_ind16 &b, const rectangle &r, s32 xp, s32 yp, u32 fl, u8 pri, u8 pmask)
{
	s32 c0 = (r.min_x - xp) / m_tw, c1 = (r.max_x - xp) / m_tw, r0 = (r.min_y - yp) / m_th, r1 = (r.max_y - yp) / m_th;
	if (r.min_x < xp) c0 = 0;
	if (r.min_y < yp) r0 = 0;
	if (r.max_x < xp || r.max_y < yp) return;
	if (c1 >= m_nc) c1 = m_nc - 1;
	if (r1 >= m_nr) r1 = m_nr - 1;
	const int layer = (fl & (TILEMAP_DRAW_LAYER0 | TILEMAP_DRAW_LAYER2)) || !(fl & TILEMAP_DRAW_LAYER1) ? 0 : 1; const u32 cat = fl & 15; const bool allcat = fl & TILEMAP_DRAW_ALL_CATEGORIES, opaque = fl & TILEMAP_DRAW_OPAQUE;
	tile_data t; t.dec = m_dec;
	for (s32 ro = r0; ro <= r1; ro++) for (s32 co = c0; co <= c1; co++)
	{
		const u32 lc = m_flip & 1 ? m_nc - 1 - co : co, lr = m_flip & 2 ? m_nr - 1 - ro : ro; t.category = t.group = t.flags = 0; t.gfx = nullptr; t.pen_data = nullptr;
		m_info.call(m_info.obj, m_info.mf, *this, t, index(lc, lr)); if (!allcat && t.category != cat) continue;
		if (!t.gfx) continue;
		u32 tm = opaque ? 0 : m_mask[m_grp && t.group < m_ngrp ? t.group : 0][layer]; if (t.flags & TILE_FORCE_LAYER0) tm = layer == 0 ? 0 : ~0u; 
		if (tm == ~0u) continue;
		gfx_element &g = *t.gfx; const int f = (t.flags ^ m_flip) & 3; const s32 x = xp + co * m_tw, y = yp + ro * m_th;
		const s32 x0 = std::max<s32>(x, r.min_x), x1 = std::min<s32>(x + m_tw - 1, r.max_x), y0 = std::max<s32>(y, r.min_y), y1 = std::min<s32>(y + m_th - 1, r.max_y);
		if (t.pen_data) /* a tile of one pen */
		{
			const u32 q = t.pen_data[0]; if (tm >> q & 1) continue; const u16 c = u16(t.pal + m_paloff + q);
			for (s32 yy = y0; yy <= y1; yy++) { u16 *o = &b.pix(yy, x0); for (s32 n = x1 - x0; n >= 0; n--) *o++ = c; if (pri || pmask != 0xff) { u8 *z = &s.m_pri.pix(yy, x0); for (s32 n = x1 - x0; n >= 0; n--, z++) *z = u8((*z & pmask) | pri); } }
			continue;
		}
		g.fresh(t.code); if (g.m_usage && !(g.m_usage[t.code] & ~tm)) continue;
		const u32 *d = g.m_data + t.code * g.m_words + g.m_oy * g.m_wpr; const u32 base = t.pal + m_paloff;
		const bool solid = tm == 0 || (g.m_usage && !(g.m_usage[t.code] & tm));
		if (g.m_bpp == 4 && g.m_wpr == 1 && g.m_dh == 8 && !g.m_ox && (solid || tm == 1))
		{
			if (pri || pmask != 0xff) tile8<P_TILE>(b, &s.m_pri, x0, x1, y0, y1, x, y, d, base, f & 1, f & 2, solid, pmask, pri);
			else tile8<P_NONE>(b, nullptr, x0, x1, y0, y1, x, y, d, base, f & 1, f & 2, solid, 0, 0);
			continue;
		}
		if (pri || pmask != 0xff) { if (g.m_bpp == 4) blit<4, P_TILE>(g, b, x0, x1, y0, y1, x, y, d, base, f & 1, f & 2, tm, &s.m_pri, pmask, pri, solid); else blit<8, P_TILE>(g, b, x0, x1, y0, y1, x, y, d, base, f & 1, f & 2, tm, &s.m_pri, pmask, pri, false); }
		else if (g.m_bpp == 4) blit<4, P_NONE>(g, b, x0, x1, y0, y1, x, y, d, base, f & 1, f & 2, tm, nullptr, 0, 0, solid); else blit<8, P_NONE>(g, b, x0, x1, y0, y1, x, y, d, base, f & 1, f & 2, tm, nullptr, 0);
	}
}
void MM_HOTF(tilemap_t::draw)(screen_device &s, bitmap_ind16 &b, const rectangle &cr0, u32 fl, u8 pri, u8 pmask)
{
	const rectangle cr = cr0 & b.m_win; if (!m_on || cr.empty()) return;
	const rectangle &v = s.visible_area(); const s32 xe = v.max_x + v.min_x + 1, ye = v.max_y + v.min_y + 1; const s32 W = s32(m_w), H = s32(m_h);
	auto rowscroll = [&](u32 i) { if (m_flip & 2) i = m_srows - 1 - i; if (m_rs[i] == s32(TILE_LINE_DISABLED)) return s32(TILE_LINE_DISABLED); return m_flip & 1 ? wrap(xe - W - (m_dxf - m_rs[i]), W) : wrap(m_dx - m_rs[i], W); };
	auto colscroll = [&](u32 i) { if (m_flip & 1) i = m_scols - 1 - i; if (m_cs[i] == s32(TILE_LINE_DISABLED)) return s32(TILE_LINE_DISABLED); return m_flip & 2 ? wrap(ye - H - (m_dyf - m_cs[i]), H) : wrap(m_dy - m_cs[i], H); };
	if (m_srows == 1 && m_scols == 1)
	{
		const s32 sx = rowscroll(0), sy = colscroll(0); 
		for (s32 y = sy - H; y <= cr.max_y; y += H) if (y + H > cr.min_y) for (s32 x = sx - W; x <= cr.max_x; x += W) if (x + W > cr.min_x) one(s, b, cr, x, y, fl, pri, pmask);
	}
	else if (m_scols == 1)
	{
		const s32 rh = H / s32(m_srows), sy = colscroll(0);
		for (s32 y = sy - H; y <= cr.max_y; y += H)
		{
			const s32 a = std::max<s32>((cr.min_y - y) / rh, 0), z = std::min<s32>((cr.max_y - y) / rh, s32(m_srows) - 1); if (cr.max_y < y) continue;
			for (s32 i = a, n; i <= z; i = n)
			{
				const s32 sx = rowscroll(u32(i)); for (n = i + 1; n <= z; n++) if (rowscroll(u32(n)) != sx) break;
				if (sx == s32(TILE_LINE_DISABLED)) continue;
				rectangle c = cr; c.min_y = std::max<s32>(cr.min_y, i * rh + y); c.max_y = std::min<s32>(cr.max_y, n * rh - 1 + y); if (c.empty()) continue;
				for (s32 x = sx - W; x <= cr.max_x; x += W) if (x + W > cr.min_x) one(s, b, c, x, y, fl, pri, pmask);
			}
		}
	}
	else
	{
		const s32 cw = W / s32(m_scols), sx = rowscroll(0);
		for (s32 i = 0, n; i < s32(m_scols); i = n)
		{
			const s32 sy = colscroll(u32(i)); for (n = i + 1; n < s32(m_scols); n++) if (colscroll(u32(n)) != sy) break;
			if (sy == s32(TILE_LINE_DISABLED)) continue;
			for (s32 x = sx - W; x <= cr.max_x; x += W) { rectangle c = cr; c.min_x = std::max<s32>(cr.min_x, i * cw + x); c.max_x = std::min<s32>(cr.max_x, n * cw - 1 + x); if (c.empty()) continue; for (s32 y = sy - H; y <= cr.max_y; y += H) if (y + H > cr.min_y) one(s, b, c, x, y, fl, pri, pmask); }
		}
	}
}

/* turned and scaled: the picture's pixels one by one, keeping the tile they are in */
void MM_HOTF(tilemap_t::draw_roz)(screen_device &s, bitmap_ind16 &b, const rectangle &r0, u32 startx, u32 starty, int incxx, int incxy, int incyx, int incyy, bool wr, u32 fl, u8 pri, u8 pmask)
{
	const rectangle r = r0 & b.m_win; if (!m_on || r.empty()) return;
	const u32 wm = (u32(m_w) << 16) - 1, hm = (u32(m_h) << 16) - 1; const int layer = (fl & (TILEMAP_DRAW_LAYER0 | TILEMAP_DRAW_LAYER2)) || !(fl & TILEMAP_DRAW_LAYER1) ? 0 : 1; const u32 cat = fl & 15; const bool allcat = fl & TILEMAP_DRAW_ALL_CATEGORIES, opaque = fl & TILEMAP_DRAW_OPAQUE;
	startx += u32(r.min_x * incxx + r.min_y * incyx); starty += u32(r.min_x * incxy + r.min_y * incyy);
	tile_data t; t.dec = m_dec; u32 last = ~0u, tm = 0, base = 0; const u32 *data = nullptr; bool none = true, four = true; u32 xf = 0, yf = 0, wpr = 1; gfx_element *g = nullptr;
	const int sx = __builtin_ctz(m_tw), sy = __builtin_ctz(m_th);
	const bool level = !incxy && sx + 16 < 32; const bool mark = pri || pmask != 0xff; const u32 tw1 = m_tw - 1u, th1 = m_th - 1u;
	for (s32 y = r.min_y; y <= r.max_y; y++, startx += u32(incyx), starty += u32(incyy))
	{
		u32 cx = startx, cy = starty; u16 *d = &b.pix(y, r.min_x); u8 *p = &s.m_pri.pix(y, r.min_x);
		if (level)
		{
			/* only scaled: a line of the screen is a line of the map */
			u32 py = cy; if (wr) py &= hm; else if (py > hm) continue; py >>= 16; u32 lr = py >> sy; if (m_flip & 2) lr = m_nr - 1 - lr;
			const u32 *row = nullptr; u32 was = ~0u, xr = 0; bool hide = true, four1 = true;
			for (s32 n = r.width(); n > 0;)
			{
				u32 px = cx; s32 k = 1; if (wr) px &= wm; else if (px > wm) { cx += u32(incxx); d++; p++; n--; continue; }
				const u32 lc0 = px >> (16 + sx); if (incxx > 0) { k = s32((((lc0 + 1) << (16 + sx)) - px + u32(incxx) - 1) / u32(incxx)); if (k > n) k = n; } else if (!incxx) k = n; /* so many pixels stay in this tile */
				if (lc0 != was)
				{
					was = lc0; u32 lc = lc0; if (m_flip & 1) lc = m_nc - 1 - lc; t.category = t.group = t.flags = 0; t.gfx = nullptr; m_info.call(m_info.obj, m_info.mf, *this, t, index(lc, lr));
					hide = !t.gfx || (!allcat && t.category != cat);
					if (!hide)
					{
						g = t.gfx; tm = opaque ? 0 : m_mask[m_grp && t.group < m_ngrp ? t.group : 0][layer]; g->fresh(t.code); hide = g->m_usage && !(g->m_usage[t.code] & ~tm);
						base = t.pal + m_paloff; const int fl2 = (t.flags ^ m_flip) & 3; u32 yy = py & (m_th - 1u); if (fl2 & 2) yy = m_th - 1u - yy; xr = fl2 & 1 ? tw1 : 0;
						row = g->m_data + t.code * g->m_words + yy * g->m_wpr; four1 = g->m_bpp == 4;
					}
				}
				if (!hide)
				{
					u32 q = px; const bool pen0 = tm == 1; u16 *dd = d; u8 *pp = p;
					if (four1 && !mark && (pen0 || !tm) && tw1 < 16)
					{
						/* the usual case, without its questions */
						const u32 w0 = row[0], w1 = tw1 > 7 ? row[1] : 0; const u32 bs = base;
						if (incxx == 0x10000)
						{
							u32 x = (q >> 16) & tw1; s32 i = k;
							while (i > 0)
							{
								const u32 xx = x ^ xr; u32 w = xx & 8 ? w1 : w0; s32 m = 8 - s32(x & 7); if (m > i) m = i; x += u32(m); i -= m;
								if (!xr) { w >>= (xx & 7) * 4; if (pen0) { if (!w) { dd += m; continue; } for (; m > 0; m--, w >>= 4, dd++) if (const u32 v = w & 15) *dd = u16(bs + v); } else for (; m > 0; m--, w >>= 4) *dd++ = u16(bs + (w & 15)); }
								else { w <<= (7 - (xx & 7)) * 4; if (pen0) { if (!w) { dd += m; continue; } for (; m > 0; m--, w <<= 4, dd++) if (const u32 v = w >> 28) *dd = u16(bs + v); } else for (; m > 0; m--, w <<= 4) *dd++ = u16(bs + (w >> 28)); }
							}
						}
						else if (pen0) { if (w0 | w1) for (s32 i = k; i > 0; i--, q += u32(incxx), dd++) { const u32 x = ((q >> 16) & tw1) ^ xr, v = ((x & 8 ? w1 : w0) >> ((x & 7) * 4)) & 15; if (v) *dd = u16(bs + v); } }
						else for (s32 i = k; i > 0; i--, q += u32(incxx)) { const u32 x = ((q >> 16) & tw1) ^ xr; *dd++ = u16(bs + (((x & 8 ? w1 : w0) >> ((x & 7) * 4)) & 15)); }
					}
					else
					for (s32 i = k; i > 0; i--, q += u32(incxx), dd++, pp++)
					{
						const u32 x = ((q >> 16) & tw1) ^ xr, v = four1 ? (row[x >> 3] >> ((x & 7) * 4)) & 15 : reinterpret_cast<const u8 *>(row)[x];
						if (pen0 ? !v : v < 32 && ((tm >> v) & 1)) continue;
						*dd = u16(base + v); if (mark) *pp = u8((*pp & pmask) | pri);
					}
				}
				cx += u32(incxx) * u32(k); d += k; p += k; n -= k;
			}
			continue;
		}
		const u32 hx = 16 + sx, hy = 16 + sy;
		for (s32 n = r.width(); n > 0; n--, cx += u32(incxx), cy += u32(incxy), d++, p++)
		{
			u32 px = cx, py = cy; if (wr) { px &= wm; py &= hm; } else if (px > wm || py > hm) continue;
			const u32 at = (py >> hy << 16) | (px >> hx);
			if (at != last)
			{
				last = at; u32 lc = px >> hx, lr = py >> hy; if (m_flip & 1) lc = m_nc - 1 - lc; if (m_flip & 2) lr = m_nr - 1 - lr; t.category = t.group = t.flags = 0; t.gfx = nullptr; m_info.call(m_info.obj, m_info.mf, *this, t, index(lc, lr));
				none = !t.gfx || (!allcat && t.category != cat); if (none) continue; g = t.gfx; tm = opaque ? 0 : m_mask[m_grp && t.group < m_ngrp ? t.group : 0][layer]; g->fresh(t.code); if (g->m_usage && !(g->m_usage[t.code] & ~tm)) { none = true; continue; }
				data = g->m_data + t.code * g->m_words; base = t.pal + m_paloff; const int f = (t.flags ^ m_flip) & 3; xf = f & 1 ? tw1 : 0; yf = f & 2 ? m_th - 1u : 0; wpr = g->m_wpr; four = g->m_bpp == 4;
			}
			if (none) continue;
			const u32 x = ((px >> 16) & tw1) ^ xf; const u32 *row = data + (((py >> 16) & th1) ^ yf) * wpr;
			const u32 v = four ? (row[x >> 3] >> ((x & 7) * 4)) & 15 : reinterpret_cast<const u8 *>(row)[x]; if (v < 32 && ((tm >> v) & 1)) continue;
			*d = u16(base + v); if (mark) *p = u8((*p & pmask) | pri);
		}
	}
}

/* --- the screen ------------------------------------------------------------------------------- */
screen_device::screen_device(const machine_config &mc, const char *tag, device_t *o, screen_type_enum) : device_t(mc, SCREEN, tag, o, 0), m_vbl(*this) { g_machine->m_screen = this; }
int screen_device::vpos() const { const s64 t = g_machine->time().ps - g_machine->m_frame_start; int l = int((t + 2000) * g_machine->m_lines / m_refresh_ps); /* the start of a line is already that line */ return (l + m_vis.max_y + 1) % g_machine->m_lines; }
int screen_device::hpos() const { const s64 line = m_refresh_ps / g_machine->m_lines, t = (g_machine->time().ps - g_machine->m_frame_start) % line; return int(t * m_w / line); }
bool screen_device::vblank() const { if (m_vbl_given) return g_machine->time().ps - g_machine->m_frame_start < m_vblank_ps; const int v = vpos(); return v > m_vis.max_y || v < m_vis.min_y; }
attotime screen_device::time_until_pos(int v, int h) const
{ const s64 line = m_refresh_ps / g_machine->m_lines, now = (g_machine->time().ps - g_machine->m_frame_start) % m_refresh_ps; s64 at = ((v - m_vis.max_y - 1 + 2 * g_machine->m_lines) % g_machine->m_lines) * line + h * line / m_w; if (at <= now) at += m_refresh_ps; return attotime(at - now); }
void screen_device::register_vblank_callback(const vblank_state_delegate &d) { vbl_cb *c = static_cast<vbl_cb *>(mm_alloc(sizeof(vbl_cb), MM_HOT)); c->fn = d.fn; c->next = m_vcbs; m_vcbs = c; }
static u32 s_pix; /* a strip's pixels at most */
static u16 *s_strip; static u8 *s_strippri; static u32 *s_strip32; static int s_rot;
void mm_set_rotation(int r) { s_rot = r; }
bool mm_is_vertical(void) { return g_driver && (g_driver->orient & ORIENTATION_SWAP_XY); }
void screen_device::render(const rectangle &r)
{
	m_strip = r; const s32 row = r.width(); m_bm.window(s_strip, r, row); m_pri.window(s_strippri, r, row);
	for (bitmap_ind16 *b = m_regs; b; b = b->m_nextreg) { b->m_all = 0; b->window(b->m_mem, r, row); }
	void *o = m_utag ? m_ucast(m_ubase->subdevice(m_utag)) : m_ucast(m_ubase);
	if (m_ucall && m_segs)
	{
		u8 live[62]; raster_get(live); int y = r.min_y;
		for (int i = 0; i <= m_segs && y <= r.max_y; i++)
		{
			const int e = i < m_segs ? std::min<int>(m_seg[i].end, r.max_y) : r.max_y; if (e < y) continue;
			raster_put(i < m_segs ? m_seg[i].d : live); m_strip = rectangle(r.min_x, r.max_x, y, e); m_ucall(o, m_umf, *this, m_bm, m_strip); y = e + 1;
		}
		m_strip = r; raster_put(live);
	}
	else if (m_ucall) m_ucall(o, m_umf, *this, m_bm, r);
	else if (m_ucall32) { bitmap_rgb32 b; b.window(s_strip32, r, row); m_ucall32(o, m_umf, *this, b, r); const int n = row * r.height(); for (int i = 0; i < n; i++) s_strip[i] = canvas(s_strip32[i]); }
}
void screen_device::register_screen_bitmap(bitmap_ind16 &b) { b.m_nextreg = m_regs; m_regs = &b; b.m_mem = s_mixes ? s_mixes-- , s_mix += s_pix, s_mix - s_pix : static_cast<u16 *>(mm_alloc(s_pix * 2, MM_HOT)); b.m_all = s_pix; b.fill(0); }
void screen_device::raster_get(u8 *d) { for (int i = 0; i < m_rsn; i++) { memcpy(d, m_rs[i].p, m_rs[i].n); d += m_rs[i].n; } }
u32 mm_tile_gen;
void screen_device::raster_put(const u8 *d) { mm_tile_gen++; for (int i = 0; i < m_rsn; i++) { memcpy(m_rs[i].p, d, m_rs[i].n); d += m_rs[i].n; } }
bool MM_HOTF(screen_device::update_partial)(int v)
{
	if (!m_rsn || v < m_vis.min_y || v > m_vis.max_y || m_segs >= m_segmax || (m_segs && m_seg[m_segs - 1].end >= v)) return true;
	if (!m_seg) { int n = 0; for (int i = 0; i < m_rsn; i++) n += m_rs[i].n; if (n > int(sizeof m_seg->d)) { mm_fatal("too much to keep of each line", tag()); return true; } m_seg = static_cast<seg *>(mm_alloc(size_t(m_segmax) * sizeof(seg), MM_HOT)); }
	m_seg[m_segs].end = s16(v); raster_get(m_seg[m_segs++].d); return true;
}
void mm_strips()
{
	screen_device &s = *g_machine->m_screen; const u32 w = u32(s.m_vis.width()), h = u32(s.m_vis.height()); const bool sw = g_driver->orient & ORIENTATION_SWAP_XY;
	const u32 along = std::max(w, h), across = sw ? w : h; s_half = s.m_ucall32 != nullptr; /* these mix several pictures of the strip's size: shorter strips, so that all fit in the SRAM */
	s_pix = along * ((s_half ? 8 : 16) * std::max<u32>(across, MM_CANVAS_H) / MM_CANVAS_H + 2);
	s_strip = static_cast<u16 *>(mm_alloc(s_pix * 2, MM_HOT)); s_strippri = static_cast<u8 *>(mm_alloc(s_pix, MM_HOT)); s_strip32 = s.m_ucall32 ? static_cast<u32 *>(mm_alloc(s_pix * 4, MM_HOT)) : nullptr;
	s_mixes = s_half || MM_MIXES == 1 ? MM_MIXES : 0; if (s_mixes) s_mix = static_cast<u16 *>(mm_alloc(s_pix * 2 * MM_MIXES, MM_HOT));
}
/* the columns of a strip that the canvas shows, for a driver that mixes its picture by hand; null: all of them */
const u16 *mm_need_x; int mm_need_n; static u16 s_need[MM_CANVAS_W];
bool mm_must_draw(void) { return g_machine && g_machine->m_screen->m_always; }
/* A picture taller than the canvas: every line is mixed from the two it falls
 * between, in quarters, so that none is lost and a scroll runs evenly. */
static u16 s_mixa[MM_CANVAS_W];
static void MM_HOTF(mix)(u16 *d, const u16 *a, const u16 *b, int n, u32 w)
{
	const u32 v = 4 - w;
	if (mm_fmt == MM_FMT_RGB444)
	{
		u32_2 *q = reinterpret_cast<u32_2 *>(d); const u32_2 *x = reinterpret_cast<const u32_2 *>(a), *y = reinterpret_cast<const u32_2 *>(b); const u32 m = 0x0f0f0f0f;
		for (; n > 0; n -= 2) { const u32 e = *x++, f = *y++; if (e == f) { *q++ = e; continue; } *q++ = ((((e & m) * v + (f & m) * w) >> 2) & m) | (((((e >> 4) & m) * v + ((f >> 4) & m) * w) << 2) & ~m); }
		return;
	}
	const u32 m1 = mm_fmt == MM_FMT_RGB565 ? 0xf81f : 0x7c1f, m2 = mm_fmt == MM_FMT_RGB565 ? 0x07e0 : 0x03e0;
	for (; n > 0; n--) { const u32 e = *a++, f = *b++; *d++ = u16((((e & m1) * v + (f & m1) * w) >> 2 & m1) | (((e & m2) * v + (f & m2) * w) >> 2 & m2)); }
}
int mm_canvas_w = MM_CANVAS_W, mm_canvas_h = MM_CANVAS_H;
/* a medium resolution monitor, 512x384: half as fine here, each pixel mixed from its neighbours */
static inline bool mm_hires(const rectangle &v) { return v.width() == 512 && v.height() > 300 && !mm_is_vertical(); }
void mm_picture_size(int *w, int *h)
{
	const rectangle &v = g_machine->m_screen->visible_area(); const bool swap = mm_is_vertical() && !s_rot; const int vw = v.width() == 512 ? 256 : v.width();
	if (mm_hires(v)) { *w = MM_CANVAS_W; *h = MM_CANVAS_H; return; }
	*w = swap ? v.height() : vw; *h = swap ? v.width() : v.height();
}
void MM_HOTF(mm_render_rows)(uint16_t *fb, int stride, int cy0, int cy1)
{
	if (s_half && cy1 - cy0 > 8) { mm_render_rows(fb, stride, cy0, cy0 + 8); mm_render_rows(fb + 8 * stride, stride, cy0 + 8, cy1); return; }
	const int cw = mm_canvas_w, ch = mm_canvas_h; running_machine &m = *g_machine; screen_device &s = *m.m_screen;
	int o = g_driver->orient; const bool vert = o & ORIENTATION_SWAP_XY;
	if (s_rot && vert) o = ((o & ORIENTATION_FLIP_X) != 0) == (s_rot == 1) ? 0 : ORIENTATION_FLIP_X | ORIENTATION_FLIP_Y; /* the native raster, on a turned monitor */
	const bool swap = o & ORIENTATION_SWAP_XY; const rectangle &v = s.visible_area(); const int vw = v.width(), vh = v.height(), pw = swap ? vh : vw, ph = swap ? vw : vh;
	const bool fine = mm_hires(v); const int dw = fine ? std::min(pw, cw) : pw == 512 ? 256 /* doubled pixels: every other one */ : std::min(pw, cw), dh = std::min(ph, ch), ox = (cw - dw) / 2, oy = (ch - dh) / 2;
	const u16 *lut = mm_lut; const bool direct = s.m_ucall32 != nullptr || !lut; const u32 xstep = u32((u64(pw) << 16) / dw);
	/* the flips are those of the canvas: MAME turns first, then flips */
	const bool cfx = o & ORIENTATION_FLIP_X, cfy = o & ORIENTATION_FLIP_Y;
	if (cy0 == 0) { mm_tile_gen++; if (s_shade) s_shade->shade(); }
	int y = cy0;
	for (; y < cy1 && y < oy; y++) { u16 *d = fb + (y - cy0) * stride; for (int x = 0; x < cw; x++) d[x] = 0; }
	const int ye = std::min(cy1, oy + dh);
	if (y < ye)
	{
		auto src = [&](int cy) { int t = (cy - oy) * ph / dh; return cfy ? ph - 1 - t : t; }; /* the picture's row */
		const bool soft = ph > dh; /* the place of line cy in the picture, in quarters */
		auto at = [&](int cy) { const int k = ((2 * (cy - oy) + 1) * ph * 2 + dh / 2) / dh - 2; return k < 0 ? 0 : k; };
		auto row_ = [&](int t) { if (t > ph - 1) t = ph - 1; return cfy ? ph - 1 - t : t; };
		int a = soft ? row_(at(y) >> 2) : src(y), z = soft ? row_((at(ye - 1) >> 2) + 1) : src(ye - 1); if (a > z) std::swap(a, z);
		rectangle r = v; if (swap) { r.min_x = v.min_x + a; r.max_x = v.min_x + z; } else { r.min_y = v.min_y + a; r.max_y = v.min_y + z; }
		mm_need_x = nullptr;
		if (!swap && pw != dw && !fine) { u32 f = 0; for (int x = 0; x < dw; x++, f += xstep) s_need[x] = u16(v.min_x + (cfx ? pw - 1 - int(f >> 16) : int(f >> 16))); mm_need_x = s_need; mm_need_n = dw; }
		s.render(r); const int row = r.width();
		for (; y < ye; y++)
		{
			u16 *d = fb + (y - cy0) * stride; for (int x = 0; x < ox; x++) d[x] = 0; for (int x = ox + dw; x < cw; x++) d[x] = 0; d += ox;
			if (soft)
			{
				const int k = at(y), w = k & 3; const int t[2] = {row_(k >> 2) - a, row_((k >> 2) + 1) - a}; static int kept = -1; static u16 s_mixb[MM_CANVAS_W]; static u16 *line[2] = {s_mixa, s_mixb}; static const running_machine *of; if (y == std::max(cy0, oy) || of != g_machine) { kept = -1; of = g_machine; }
				auto get = [&](int which, u16 *q) {
					const u16 *p; int st; if (swap) { p = s_strip + t[which]; st = row; } else { p = s_strip + t[which] * row; st = 1; } if (cfx) { p += (pw - 1) * st; st = -st; }
					if (fine) { const u32 mk = mm_fmt == MM_FMT_RGB444 ? 0x7777 : mm_fmt == MM_FMT_RGB565 ? 0x7bef : 0x3def; for (u32 x = 0, f = 0; x < u32(dw); x++, f += xstep) { const u16 *e = p + int(f >> 16) * st; const u32 i = lut[e[0]], j = lut[e[st]]; q[x] = u16((i & j) + (((i ^ j) >> 1) & mk)); } return; }
					if (dw != pw) { for (u32 x = 0, f = 0; x < u32(dw); x++, f += xstep) { const u16 c = p[int(f >> 16) * st]; q[x] = direct ? c : lut[c]; } return; }
					int n = dw; if (direct) { for (; n > 0; n--, p += st) *q++ = *p; return; }
					for (; n >= 4; n -= 4, q += 4) { q[0] = lut[*p]; p += st; q[1] = lut[*p]; p += st; q[2] = lut[*p]; p += st; q[3] = lut[*p]; p += st; } for (; n > 0; n--, p += st) *q++ = lut[*p]; };
				if (kept == t[0]) std::swap(line[0], line[1]); else if (!w) { get(0, d); kept = -1; continue; } else get(0, line[0]);
				if (!w) { memcpy(d, line[0], size_t(dw) * 2); kept = -1; continue; }
				get(1, line[1]); kept = t[1]; mix(d, line[0], line[1], dw, u32(w)); continue;
			}
			const int t = src(y) - a; const u16 *p; int st;
			if (swap) { p = s_strip + t; st = row; } else { p = s_strip + t * row; st = 1; }
			if (cfx) { p += (pw - 1) * st; st = -st; }
			if (dw == pw)
			{
				if (direct) for (int x = 0; x < dw; x++, p += st) d[x] = *p;
				else if (st == 1) { int n = dw; for (; n >= 8; n -= 8, p += 8, d += 8) { d[0] = lut[p[0]]; d[1] = lut[p[1]]; d[2] = lut[p[2]]; d[3] = lut[p[3]]; d[4] = lut[p[4]]; d[5] = lut[p[5]]; d[6] = lut[p[6]]; d[7] = lut[p[7]]; } for (; n > 0; n--) *d++ = lut[*p++]; }
				else { int n = dw; for (; n >= 4; n -= 4, d += 4) { d[0] = lut[*p]; p += st; d[1] = lut[*p]; p += st; d[2] = lut[*p]; p += st; d[3] = lut[*p]; p += st; } for (; n > 0; n--, p += st) *d++ = lut[*p]; }
			}
			else if (!swap) { const u16 *q = s_strip + t * row - v.min_x, *e = s_need; int n = dw; if (direct) for (; n > 0; n--) *d++ = q[*e++]; else { for (; n >= 4; n -= 4, d += 4, e += 4) { d[0] = lut[q[e[0]]]; d[1] = lut[q[e[1]]]; d[2] = lut[q[e[2]]]; d[3] = lut[q[e[3]]]; } for (; n > 0; n--) *d++ = lut[q[*e++]]; } }
			else for (u32 x = 0, f = 0; x < u32(dw); x++, f += xstep) { const u16 q = p[int(f >> 16) * st]; d[x] = direct ? q : lut[q]; }
		}
	}
	for (; y < cy1; y++) { u16 *d = fb + (y - cy0) * stride; for (int x = 0; x < cw; x++) d[x] = 0; }
}
buffered_spriteram8_device::buffered_spriteram8_device(const machine_config &mc, const char *tag, device_t *o, u32 clk) : device_t(mc, BUFFERED_SPRITERAM8, tag, o, clk) {}
void buffered_spriteram8_device::device_post_config() { memory_share *s = m_owner->memshare(m_tag); if (!s) { mm_fatal("no sprite RAM", m_tag); return; } m_live = static_cast<u8 *>(s->ptr()); m_bytes = u32(s->bytes()); m_buf = static_cast<u8 *>(mm_alloc(m_bytes, MM_HOT)); }
void MM_HOTF(buffered_spriteram8_device::copy)() { const u32 *s = reinterpret_cast<u32 *>(m_live); u32 *d = reinterpret_cast<u32 *>(m_buf); for (u32 n = m_bytes / 4; n; n--) *d++ = *s++; }

u16 tilemap_t::probe(u32 x, u32 y, bool &solid)
{
	x %= m_w; y %= m_h; const u32 c = x / m_tw, r = y / m_th; tile_data &t = m_ptd;
	if (c != m_pcol || r != m_prow || m_pgen != mm_tile_gen) { m_pcol = c; m_prow = r; m_pgen = mm_tile_gen; t.dec = m_dec; t.gfx = nullptr; t.category = t.group = t.flags = 0; t.pen_data = t.mask_data = nullptr; m_info.call(m_info.obj, m_info.mf, *this, t, index(c, r)); }
	int px = int(x - c * m_tw), py = int(y - r * m_th); if (t.flags & TILE_FLIPX) px = m_tw - 1 - px; if (t.flags & TILE_FLIPY) py = m_th - 1 - py; const u8 p = t.pen_data ? t.pen_data[py * m_tw + px] : t.gfx->getpixel(t.code, px, py);
	solid = !((m_mask[m_ngrp ? t.group % m_ngrp : 0][0] >> (p & 31)) & 1); return u16(t.pal + p);
}
