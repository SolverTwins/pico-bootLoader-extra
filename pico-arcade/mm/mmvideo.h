/* Rectangles, bitmaps, graphics, palettes, tilemaps and the screen. */
class rectangle
{
public:
	s32 min_x = 0, max_x = 0, min_y = 0, max_y = 0;
	constexpr rectangle() {}
	constexpr rectangle(s32 a, s32 b, s32 c, s32 d) : min_x(a), max_x(b), min_y(c), max_y(d) {}
	s32 left() const { return min_x; } s32 right() const { return max_x; } s32 top() const { return min_y; } s32 bottom() const { return max_y; }
	s32 width() const { return max_x + 1 - min_x; } s32 height() const { return max_y + 1 - min_y; }
	bool empty() const { return min_x > max_x || min_y > max_y; }
	bool contains(s32 x, s32 y) const { return x >= min_x && x <= max_x && y >= min_y && y <= max_y; }
	rectangle &operator&=(const rectangle &r) { min_x = std::max(min_x, r.min_x); max_x = std::min(max_x, r.max_x); min_y = std::max(min_y, r.min_y); max_y = std::min(max_y, r.max_y); return *this; }
	rectangle operator&(const rectangle &r) const { rectangle a = *this; a &= r; return a; }
	void set(s32 a, s32 b, s32 c, s32 d) { min_x = a; max_x = b; min_y = c; max_y = d; }
	void setx(s32 a, s32 b) { min_x = a; max_x = b; } void sety(s32 a, s32 b) { min_y = a; max_y = b; }
	void set_width(s32 w) { max_x = min_x + w - 1; } void set_height(s32 h) { max_y = min_y + h - 1; }
	void offset(s32 x, s32 y) { min_x += x; max_x += x; min_y += y; max_y += y; }
	void offsetx(s32 x) { min_x += x; max_x += x; } void offsety(s32 y) { min_y += y; max_y += y; }
};
/* A window on a bigger bitmap: pix(y, x) takes the screen's coordinates, and
 * only those inside win() are there. */
/* in words where it can be: strips are cleared every time */
template <typename T> static inline void mm_fill(T *p, s32 n, u32 v)
{
	if (sizeof(T) < 4)
	{
		for (; n > 0 && (reinterpret_cast<uintptr_t>(p) & 3); n--) *p++ = T(v);
		typedef u32 __attribute__((may_alias)) w32; w32 *q = reinterpret_cast<w32 *>(p); const u32 w = sizeof(T) == 2 ? (v & 0xffff) * 0x10001u : (v & 0xff) * 0x01010101u; const int k = 16 / int(sizeof(T));
		for (; n >= k; n -= k, q += 4) { q[0] = w; q[1] = w; q[2] = w; q[3] = w; }
		p = reinterpret_cast<T *>(q);
	}
	for (; n > 0; n--) *p++ = T(v);
}
template <typename T> class bitmap_specific
{
public:
	using pixel_t = T;
#ifdef MM_PIXCHECK
	T &pix(s32 y, s32 x = 0) const { static T none; if (y < m_win.min_y || y > m_win.max_y) { if (x || y < m_win.min_y - 2 || y > m_win.max_y + 1) { static int n; if (n++ < 3) fprintf(stderr, "runtime error: pixel %d,%d outside %d-%d,%d-%d at %p\n", x, y, m_win.min_x, m_win.max_x, m_win.min_y, m_win.max_y, __builtin_return_address(0)); } if (!m_org) return none; } return m_org[y * m_row + x]; }
#else
	T &pix(s32 y, s32 x = 0) const { return m_org[y * m_row + x]; }
#endif
	T *raw_pixptr(s32 y, s32 x = 0) const { return &pix(y, x); }
	void fill(u32 v) const { if (m_all) { for (u32 i = 0; i < m_all; i++) m_mem[i] = T(v); } else fill(v, m_win); }
	void fill(u32 v, const rectangle &r0) const
	{ rectangle r = r0; r &= m_win; for (s32 y = r.min_y; y <= r.max_y; y++) mm_fill(&pix(y, r.min_x), r.width(), v); }
	const rectangle &cliprect() const { return m_win; }
	s32 width() const { return m_win.max_x + 1; } s32 height() const { return m_win.max_y + 1; } s32 rowpixels() const { return m_row; }
	void window(T *mem, const rectangle &w, s32 row) { m_win = w; m_row = row; m_org = mem - w.min_y * row - w.min_x; }
	bitmap_specific() {} bitmap_specific(int w, int h) { allocate(w, h); } bitmap_specific(std::nullptr_t) {} explicit bitmap_specific(int) {}
	/* a whole bitmap, that keeps what was drawn: in the PSRAM */
	void allocate(int w, int h) { m_mem = static_cast<T *>(mm_alloc(size_t(w) * h * sizeof(T), MM_COLD)); window(m_mem, rectangle(0, w - 1, 0, h - 1), w); fill(0); } void reset() {}
	void plot_box(s32 x, s32 y, s32 w, s32 h, u32 v) { fill(v, rectangle(x, x + w - 1, y, y + h - 1)); }
	bool valid() const { return m_org != nullptr; }
	T *m_org = nullptr; s32 m_row = 0; rectangle m_win; bitmap_specific *m_nextreg = nullptr; T *m_mem = nullptr; u32 m_all = 0; /* before its first window: all of the memory */
};
using bitmap_ind16 = bitmap_specific<u16>; using bitmap_ind8 = bitmap_specific<u8>; using bitmap_rgb32 = bitmap_specific<u32>;

class rgb_t
{
public:
	constexpr rgb_t(u32 v = 0) : m(v) {}
	constexpr rgb_t(u8 r, u8 g, u8 b) : m(0xff000000u | (u32(r) << 16) | (u32(g) << 8) | b) {}
	constexpr rgb_t(u8, u8 r, u8 g, u8 b) : rgb_t(r, g, b) {}
	constexpr u8 r() const { return u8(m >> 16); } constexpr u8 g() const { return u8(m >> 8); } constexpr u8 b() const { return u8(m); }
	constexpr operator u32() const { return m; }
	static constexpr rgb_t black() { return rgb_t(0, 0, 0); } static constexpr rgb_t white() { return rgb_t(255, 255, 255); }
private:
	u32 m;
};
constexpr u8 pal1bit(u8 b) { return (b & 1) ? 0xff : 0; }
constexpr u8 pal2bit(u8 b) { b &= 3; return u8((b << 6) | (b << 4) | (b << 2) | b); }
constexpr u8 pal3bit(u8 b) { b &= 7; return u8((b << 5) | (b << 2) | (b >> 1)); }
constexpr u8 pal4bit(u8 b) { b &= 15; return u8((b << 4) | b); }
constexpr u8 pal5bit(u8 b) { b &= 31; return u8((b << 3) | (b >> 2)); }
constexpr u8 pal6bit(u8 b) { b &= 63; return u8((b << 2) | (b >> 4)); }

#define PALETTE_DEFAULT_SHADOW_FACTOR (0.6)
#define PALETTE_DEFAULT_HIGHLIGHT_FACTOR (1/PALETTE_DEFAULT_SHADOW_FACTOR)
class palette_device : public device_t
{
public:
	enum rgb_444_t { RGBx_444, xBGR_444, xBRG_444, xRGB_444, xBGR_555, xRGB_555, xGRB_555, BGR_565, xBGRBBBBGGGGRRRR_bit0, GRB_555_, RRRRGGGGBBBBRGBx, xRBG_444, RGB_332, RGBI_, GBRx_444, RGBx_555, IRGB_1555, IRGB_4444, xBGR_888, xRGB_888 };
	enum proms_t { RGB_444_PROMS }; enum mono_t { MONOCHROME }; enum black_t { BLACK };
	palette_device(const machine_config &mc, const char *tag, device_t *o, black_t, u32 n) : palette_device(mc, tag, o) { m_entries = n; }
	struct init_ { mm_fn fn; };
	palette_device(const machine_config &mc, const char *tag, device_t *o, u32 clk = 0);
	template <class C> palette_device(const machine_config &mc, const char *tag, device_t *o, void (C::*f)(palette_device &), const char *, u32 entries, u32 indirect = 0)
		: palette_device(mc, tag, o) { set_init(f, ""); m_entries = entries; m_indirects = indirect; }
	template <class C> palette_device(const machine_config &mc, const char *tag, device_t *o, void (C::*f)(palette_device &) const, const char *n, u32 entries, u32 indirect = 0)
		: palette_device(mc, tag, o, reinterpret_cast<void (C::*)(palette_device &)>(f), n, entries, indirect) {}
	palette_device(const machine_config &mc, const char *tag, device_t *o, proms_t, const char *region, u32 entries) : palette_device(mc, tag, o) { m_entries = entries; m_promtag = region; }
	template <class C> palette_device(const machine_config &mc, const char *tag, device_t *o, void (C::*f)(palette_device &), const char *n) : palette_device(mc, tag, o, f, n, 0u, 0u) {}
	template <class C> palette_device(const machine_config &mc, const char *tag, device_t *o, void (C::*f)(palette_device &) const, const char *n) : palette_device(mc, tag, o, f, n, 0u, 0u) {}
	palette_device &set_format(rgb_444_t f, u32 entries) { m_format = f; m_fmt_set = true; m_entries = entries; return *this; }
	palette_device &set_format(rgb_444_t f, u32 entries, u32 indirect) { m_indirects = indirect; return set_format(f, entries); }
	palette_device &set_format(int bytes, rgb_t (*f)(u32), u32 entries) { m_func = f; m_fbytes = u8(bytes); m_fmt_set = true; m_entries = entries; return *this; }
	palette_device &set_format(int, rgb_444_t f, u32 entries) { return set_format(f, entries); }
	palette_device &set_entries(u32 e, u32 i = 0) { m_entries = e; m_indirects = i; return *this; }
	palette_device &set_endianness(endianness_t e) { m_big = e == ENDIANNESS_BIG; m_bigset = true; return *this; }
	u16 *m_shtab = nullptr; u16 *shadow_table(); void shade(); /* what each pen turns into, instead of darker */
	palette_device &enable_shadows() { m_shadows = true; return *this; } palette_device &enable_hilights() { m_hilights = true; return *this; } bool shadows_enabled() const { return m_shadows; } bool hilights_enabled() const { return m_hilights; } void set_shadow_factor(double f) { m_shfactor = float(f); } void set_shadow_dRGB32(int, int, int, int, bool) {} void set_shadow_mode(int) {} bool m_shadows = false, m_hilights = false; float m_shfactor = 0.6f;
	template <class C> palette_device &set_init(void (C::*f)(palette_device &) const, const char *n) { return set_init(reinterpret_cast<void (C::*)(palette_device &)>(f), n); }
	template <class C> palette_device &set_init(void (C::*f)(palette_device &), const char *)
	{
		m_ibase = g_machine->m_config.current_device(); m_iobj = mm_cast<C>(m_ibase); memcpy(m_imf, (const void *)&f, sizeof f);
		m_icall = [](void *o, void *const *mf, palette_device &p) { void (C::*g)(palette_device &); memcpy((void *)&g, mf, sizeof g); (static_cast<C *>(o)->*g)(p); };
		return *this;
	}
	const pen_t *pens() const { return reinterpret_cast<const pen_t *>(m_rgb); }
	u8 *m_pc = nullptr; void set_pen_contrast(pen_t p, double k);
	void set_pen_color(pen_t p, rgb_t c) { if (p < m_entries) { m_rgb[p] = c; conv(p); } }
	void set_pen_color(pen_t p, u8 r, u8 g, u8 b) { set_pen_color(p, rgb_t(r, g, b)); }
	void set_pen_red_level(pen_t p, u8 v) { rgb_t c = m_rgb[p]; set_pen_color(p, v, c.g(), c.b()); }
	void set_pen_green_level(pen_t p, u8 v) { rgb_t c = m_rgb[p]; set_pen_color(p, c.r(), v, c.b()); }
	void set_pen_blue_level(pen_t p, u8 v) { rgb_t c = m_rgb[p]; set_pen_color(p, c.r(), c.g(), v); }
	rgb_t pen_color(pen_t p) const { return m_indirects ? m_irgb[m_ind[p]] : m_rgb[p]; }
	void set_indirect_color(int i, rgb_t c);
	void set_pen_indirect(pen_t p, indirect_pen_t i);
	u16 pen_indirect(pen_t p) const { return m_ind[p]; }
	rgb_t indirect_color(int i) const { return m_irgb[i]; }
	u32 indirect_entries() const { return m_indirects; } u32 entries() const { return m_entries; }
	u32 transpen_mask(gfx_element &gfx, u32 color, indirect_pen_t t) const;
	pen_t black_pen() const { return m_penbase + m_entries; } pen_t white_pen() const { return m_penbase + m_entries + 1; }
	pen_t pen(pen_t p) const { return m_penbase + p; }
	void write8(offs_t o, u8 d); void write8_ext(offs_t o, u8 d); u8 read8(offs_t o) { return m_base[o]; } u8 read8_ext(offs_t o) { return m_ext[o]; }
	void write16(offs_t o, u16 d, u16 mem_mask = 0xffff); void write16_ext(offs_t o, u16 d, u16 mem_mask = 0xffff); u16 read16(offs_t o) { return ((u16 *)m_base)[o]; }
	void write_indirect(offs_t o, u8 d); void write_indirect_ext(offs_t o, u8 d);
	struct mem { palette_device *p; bool ext; void write8(offs_t o, u8 d) { (ext ? p->m_ext : p->m_base)[o] = d; } u8 read8(offs_t o) const { return (ext ? p->m_ext : p->m_base)[o]; } u8 *base() const { return ext ? p->m_ext : p->m_base; } void set(u8 *b, u32 n, int, endianness_t, int) { if (ext) p->m_ext = b; else { p->m_base = b; p->m_basebytes = n; } } template <typename V> void set(V &v, endianness_t e, int) { (ext ? p->m_ext : p->m_base) = reinterpret_cast<u8 *>(&v[0]); if (!ext) { p->m_basebytes = u32(v.size() * sizeof v[0]); p->m_big = e == ENDIANNESS_BIG; p->m_bigset = true; } } };
	mem basemem() { return {this, false}; } mem extmem() { return {this, true}; }
	void set_membits(int) {}
	template <typename V> void set_pen_colors(pen_t b, const V &v) { for (const auto &c : v) set_pen_color(b++, c); }
	palette_device *palette() { return this; } u32 num_colors() const { return m_entries; } rgb_t entry_color(u32 i) const { return m_rgb[i]; } void set_contrast(float c) { m_contrast = c; for (u32 i = 0; i < m_entries; i++) conv(i); } void set_brightness(float) {}
	float m_contrast = 1; u16 m_penbase = 0;
	void device_post_config() override; void device_start() override;
	void conv(pen_t p); void update(u32 e); rgb_t decode(u32 raw) const; void fix_all();
	u32 m_entries = 0, m_indirects = 0; rgb_444_t m_format = RGBx_444; bool m_fmt_set = false, m_big = false, m_bigset = false; const char *m_promtag = nullptr;
	rgb_t *m_rgb = nullptr, *m_irgb = nullptr; u16 *m_ind = nullptr; u16 *m_out = nullptr; /* the canvas's colours, with black and white at the end */
	u8 *m_base = nullptr, *m_ext = nullptr; u32 m_basebytes = 0; rgb_t (*m_func)(u32) = nullptr; u8 m_fbytes = 0;
	device_t *m_ibase = nullptr; void *m_iobj = nullptr; void *m_imf[2]; void (*m_icall)(void *, void *const *, palette_device &) = nullptr;
};
extern const device_creator<palette_device> PALETTE;

/* --- graphics ----------------------------------------------------------------- */
#define MAX_GFX_PLANES 8
#define MAX_GFX_SIZE 64
struct gfx_layout { u16 width, height; u32 total; u16 planes; u32 planeoffset[MAX_GFX_PLANES]; u32 xoffset[MAX_GFX_SIZE]; u32 yoffset[MAX_GFX_SIZE]; u32 charincrement; const u32 *extxoffs = nullptr, *extyoffs = nullptr; };
#define RGN_FRAC(n, d) (0x80000000u | (((n) & 15u) << 27) | (((d) & 15u) << 23))
#define IS_FRAC(o) (((o) & 0x80000000u) != 0)
#define FRAC_NUM(o) (((o) >> 27) & 15)
#define FRAC_DEN(o) (((o) >> 23) & 15)
#define FRAC_OFFSET(o) ((o) & 0x007fffffu)
#define STEP2(a, s) (a), (a) + (s)
#define STEP4(a, s) STEP2(a, s), STEP2((a) + 2 * (s), s)
#define STEP8(a, s) STEP4(a, s), STEP4((a) + 4 * (s), s)
#define STEP16(a, s) STEP8(a, s), STEP8((a) + 8 * (s), s)
#define STEP32(a, s) STEP16(a, s), STEP16((a) + 16 * (s), s)
#define EXTENDED_XOFFS { 0 }
#define EXTENDED_YOFFS { 0 }
#define GFX_RAW 0x12345678
struct gfx_decode_entry { const char *region; u32 start; const gfx_layout *layout; u16 color_base, colors; u32 flags; };
#define GFXDECODE_START(n) const gfx_decode_entry n[] = {
#define GFXDECODE_END {nullptr, 0, nullptr, 0, 0, 0} };
#define GFXDECODE_ENTRY(r, o, l, c, n) {r, o, &l, c, n, 0},
#define GFXDECODE_SCALE(r, o, l, c, n, x, y) {r, o, &l, c, n, 0}, /* the driver must not depend on it */
#define GFXDECODE_RAM(r, o, l, c, n) {r, o, &l, c, n, 1},
#define GFXDECODE_DEVICE(r, o, l, c, n) {r, o, &l, c, n, 0},
#define GFXDECODE_DEVICE_RAM(r, o, l, c, n) {r, o, &l, c, n, 1},
#define DECLARE_GFXDECODE_MEMBER(n) static const gfx_decode_entry n[]
#define GFXDECODE_MEMBER(n) const gfx_decode_entry n[] = {
extern const gfx_layout gfx_8x8x2_planar, gfx_8x8x3_planar, gfx_8x8x4_planar, gfx_8x8x4_packed_msb, gfx_8x8x4_packed_lsb, gfx_16x16x4_packed_lsb, gfx_16x16x4_planar, gfx_16x16x4_packed_msb, gfx_8x8x1, gfx_8x8x8_raw, gfx_16x16x8_raw, gfx_8x8x4_row_2x2_group_packed_lsb, gfx_8x8x4_row_2x2_group_packed_msb, gfx_8x8x4_col_2x2_group_packed_msb;

enum { DRAWMODE_NONE = 0, DRAWMODE_SOURCE, DRAWMODE_SHADOW, DRAWMODE_HIGHLIGHT };
extern u32 mm_shadow; /* a pixel in shadow is its pen plus this */
struct mm_clip { s32 x0, x1, y0, y1; };
class gfx_element
{
public:
	u16 m_w = 8, m_h = 8; u32 m_total = 0, m_colors = 1; u16 m_colorbase = 0, m_gran = 16, m_palbase = 0; /* of its palette, in the table of them all */ u8 m_bpp = 4; bool m_hotuse = false; u16 m_wpr = 1; /* 32-bit words a row */
	u32 m_words = 8; u32 *m_data = nullptr; u32 *m_usage = nullptr; palette_device *m_pal = nullptr; u8 *m_dirty = nullptr;
	u16 m_ox = 0, m_oy = 0, m_dw = 0, m_dh = 0; /* the part of an element that is drawn */
	void set_source_clip(int x, int w, int y, int h) { m_ox = u16(x); m_dw = u16(w); m_oy = u16(y); m_dh = u16(h); }
	const gfx_layout *m_layout = nullptr; const u8 *m_src = nullptr; u32 m_srclen = 0, m_whole = 0; u8 *m_raw8 = nullptr; u32 m_xorfix = 0;
	u16 width() const { return m_w; } u16 height() const { return m_h; } u32 elements() const { return m_total; } u32 colors() const { return m_colors; }
	u32 colorbase() const { return m_colorbase; } u16 granularity() const { return m_gran; } u16 depth() const { return m_gran; }
	palette_device &palette() const { return *m_pal; }
	void set_colorbase(u16 b) { m_colorbase = b; } void set_colors(u32 c) { m_colors = c; } void set_granularity(u16 g) { m_gran = g; } void set_palette(palette_device &p) { m_pal = &p; }
	void set_source(const u8 *s) { m_src = s; mark_all_dirty(); } void mark_dirty(u32 c); void mark_all_dirty(); void mark_all_dirty_() {}
	void decode(u32 first, u32 n); u32 usage(u32 c) { return m_usage ? m_usage[c] : ~0u; } u32 pen_usage(u32 c) { fresh(c); return usage(c); }
	/* scaled, and with a table of what each pen does; zx, zy: 16.16 */
	void zoom(bitmap_ind16 &d, const rectangle &r, u32 code, u32 color, int fx, int fy, s32 x, s32 y, u32 zx, u32 zy, u32 transmask, const u8 *table, bitmap_ind8 *pri, u32 pmask);
	void zoom_opaque(bitmap_ind16 &d, const rectangle &r, u32 c, u32 l, int fx, int fy, s32 x, s32 y, u32 zx, u32 zy) { zoom(d, r, c, l, fx, fy, x, y, zx, zy, 0, nullptr, nullptr, 0); }
	void zoom_transpen_raw(bitmap_ind16 &d, const rectangle &r, u32 c, u32 l, int fx, int fy, s32 x, s32 y, u32 zx, u32 zy, u32 tp) { const u16 a = m_colorbase, b = m_palbase; m_colorbase = u16(l); m_palbase = 0; zoom_transpen(d, r, c, 0, fx, fy, x, y, zx, zy, tp); m_colorbase = a; m_palbase = b; }
	void zoom_transpen(bitmap_ind16 &d, const rectangle &r, u32 c, u32 l, int fx, int fy, s32 x, s32 y, u32 zx, u32 zy, u32 tp) { zoom(d, r, c, l, fx, fy, x, y, zx, zy, tp < 32 ? 1u << tp : 0, nullptr, nullptr, 0); }
	void zoom_transtable(bitmap_ind16 &d, const rectangle &r, u32 c, u32 l, int fx, int fy, s32 x, s32 y, u32 zx, u32 zy, const u8 *t) { zoom(d, r, c, l, fx, fy, x, y, zx, zy, 0, t, nullptr, 0); }
	void transtable(bitmap_ind16 &d, const rectangle &r, u32 c, u32 l, int fx, int fy, s32 x, s32 y, const u8 *t) { zoom(d, r, c, l, fx, fy, x, y, 0x10000, 0x10000, 0, t, nullptr, 0); }
	void prio_opaque(bitmap_ind16 &d, const rectangle &r, u32 c, u32 l, int fx, int fy, s32 x, s32 y, bitmap_ind8 &p, u32 m) { draw(d, r, c, l, fx, fy, x, y, 0, &p, m | (1u << 31)); }
	void prio_transtable(bitmap_ind16 &d, const rectangle &r, u32 c, u32 l, int fx, int fy, s32 x, s32 y, bitmap_ind8 &p, u32 m, const u8 *t) { zoom(d, r, c, l, fx, fy, x, y, 0x10000, 0x10000, 0, t, &p, m | (1u << 31)); }
	void prio_zoom_transpen(bitmap_ind16 &d, const rectangle &r, u32 c, u32 l, int fx, int fy, s32 x, s32 y, u32 zx, u32 zy, bitmap_ind8 &p, u32 m, u32 tp) { zoom(d, r, c, l, fx, fy, x, y, zx, zy, tp < 32 ? 1u << tp : 0, nullptr, &p, m | (1u << 31)); }
	void prio_zoom_transtable(bitmap_ind16 &d, const rectangle &r, u32 c, u32 l, int fx, int fy, s32 x, s32 y, u32 zx, u32 zy, bitmap_ind8 &p, u32 m, const u8 *t) { zoom(d, r, c, l, fx, fy, x, y, zx, zy, 0, t, &p, m | (1u << 31)); }
	void merge(gfx_element &o, int shift, u32 mask); /* two sets of planes in one, of 8 bits */ void set_raw_layout(const u8 *, u32, u32, u32, u32) {} u32 rowbytes() const { return m_w; }
	bool has_pen_usage() const { return m_usage != nullptr; }
	inline void fresh(u32 c) { if (m_dirty && m_dirty[c]) { m_dirty[c] = 0; decode(c, 1); } }
	const u8 *get_data(u32 c); u8 getpixel(u32 c, int x, int y) const;
	void draw(bitmap_ind16 &d, const rectangle &r, u32 code, u32 color, int fx, int fy, s32 x, s32 y, u32 transmask, bitmap_ind8 *pri = nullptr, u32 pmask = 0);
	void opaque(bitmap_ind16 &d, const rectangle &r, u32 code, u32 color, int fx, int fy, s32 x, s32 y) { draw(d, r, code, color, fx, fy, x, y, 0); }
	void transpen(bitmap_ind16 &d, const rectangle &r, u32 code, u32 color, int fx, int fy, s32 x, s32 y, u32 tp) { draw(d, r, code, color, fx, fy, x, y, tp < 32 ? 1u << tp : 0); }
	void prio_transpen_raw(bitmap_ind16 &d, const rectangle &r, u32 code, u32 colr, int fx, int fy, s32 x, s32 y, bitmap_ind8 &p, u32 m, u32 tp);
	void transpen_raw(bitmap_ind16 &d, const rectangle &r, u32 code, u32 colr, int fx, int fy, s32 x, s32 y, u32 tp);
	void transmask(bitmap_ind16 &d, const rectangle &r, u32 code, u32 color, int fx, int fy, s32 x, s32 y, u32 tm) { draw(d, r, code, color, fx, fy, x, y, tm); }
	void prio_transpen(bitmap_ind16 &d, const rectangle &r, u32 code, u32 color, int fx, int fy, s32 x, s32 y, bitmap_ind8 &p, u32 pmask, u32 tp) { draw(d, r, code, color, fx, fy, x, y, tp < 32 ? 1u << tp : 0, &p, pmask | (1u << 31)); }
	void prio_transmask(bitmap_ind16 &d, const rectangle &r, u32 code, u32 color, int fx, int fy, s32 x, s32 y, bitmap_ind8 &p, u32 pmask, u32 tm) { draw(d, r, code, color, fx, fy, x, y, tm, &p, pmask | (1u << 31)); }
};
class gfxdecode_device : public device_t
{
public:
	gfxdecode_device(const machine_config &mc, const char *tag, device_t *o, u32 clk = 0);
	gfxdecode_device(const machine_config &mc, const char *tag, device_t *o, const char *pal, const gfx_decode_entry *e) : gfxdecode_device(mc, tag, o) { m_paltag = pal; m_info = e; }
	template <class U, bool R> gfxdecode_device(const machine_config &mc, const char *tag, device_t *o, const device_finder<U, R> &pal, const gfx_decode_entry *e) : gfxdecode_device(mc, tag, o, pal.finder_tag(), e) {}
	gfxdecode_device(const machine_config &mc, const char *tag, device_t *o, palette_device &pal, const gfx_decode_entry *e) : gfxdecode_device(mc, tag, o, pal.tag(), e) {}
	void set_info(const gfx_decode_entry *e) { m_info = e; }
	template <typename T> void set_palette(T &&p) { m_paltag = p.finder_tag(); }
	gfx_element *gfx(int n) const { return m_gfx[n]; }
	void device_post_config() override;
	const char *m_paltag = nullptr; const gfx_decode_entry *m_info = nullptr; gfx_element *m_gfx[26] = {}; palette_device *m_pal = nullptr;
};
extern const device_creator<gfxdecode_device> GFXDECODE;
using palette_finder_ = device_finder<palette_device, true>;
gfx_element *mm_new_gfx(const gfx_decode_entry &e, memory_region *r, palette_device *pal, bool alone);
class device_gfx_interface /* a device with graphics of its own */
{
public:
	device_gfx_interface(const machine_config &, device_t &d, const gfx_decode_entry *e = nullptr, const char *pal = nullptr) : m_dev(&d), m_info(e), m_paltag(pal) { d.m_gfxif = this; }
	void set_info(const gfx_decode_entry *e) { m_info = e; } template <class U, bool R> void set_palette(const device_finder<U, R> &p) { m_paltag = p.finder_tag(); } void set_palette(const char *p) { m_paltag = p; } void set_palette(palette_device &p) { m_paltag = p.tag(); }
	gfx_element *gfx(int n) const { return m_gfx[n]; } palette_device &palette() const { return *m_pal; } void decode_gfx(); void decode_gfx(const gfx_decode_entry *e) { if (e) m_info = e; decode_gfx(); }  void set_gfx(int n, gfx_element *g) { m_gfx[n] = g; }
	/* graphics that the program writes in its RAM */
	gfx_element *rom_gfx(int n, const gfx_layout &l, memory_region *r, u32 colors, u32 base) { gfx_decode_entry q = {"", 0, new gfx_layout(l), u16(base), u16(colors), 0}; return m_gfx[n] = mm_new_gfx(q, r, m_pal, true); }
	gfx_element *ram_gfx(int n, const gfx_layout &l, const void *src, u32 colors, u32 base, u32 fix = 1);
	device_t *m_dev; const gfx_decode_entry *m_info; const char *m_paltag; gfx_element *m_gfx[8] = {}; palette_device *m_pal = nullptr;
};
gfx_element *mm_new_gfx(const gfx_decode_entry &e, memory_region *r, palette_device *pal, bool alone);
extern bool mm_tight; /* a set that would not fit twice in the PSRAM */
u8 mm_gfx_byte(const u8 *base, u32 a); /* a byte of a region of graphics, wherever its pixels went */

extern const u16 *mm_need_x; extern int mm_need_n; /* video.cpp */
void copybitmap(bitmap_ind16 &d, const bitmap_ind16 &s, int fx, int fy, s32 x, s32 y, const rectangle &r);
void copyscrollbitmap(bitmap_ind16 &d, const bitmap_ind16 &s, u32 nr, const s32 *rs, u32 nc, const s32 *cs, const rectangle &r);
void copyscrollbitmap_trans(bitmap_ind16 &d, const bitmap_ind16 &s, u32 nr, const s32 *rs, u32 nc, const s32 *cs, const rectangle &r, u32 tp);
void draw_scanline16(bitmap_ind16 &d, s32 x, s32 y, s32 n, const u16 *src, const pen_t *pens);
void draw_scanline8(bitmap_ind16 &d, s32 x, s32 y, s32 n, const u8 *src, const pen_t *pens);
void copybitmap_trans(bitmap_ind16 &d, const bitmap_ind16 &s, int fx, int fy, s32 x, s32 y, const rectangle &r, u32 tp);

/* --- the screen ------------------------------------------------------------------- */
enum screen_type_enum { SCREEN_TYPE_RASTER };
#define VIDEO_UPDATE_BEFORE_VBLANK 0
#define VIDEO_UPDATE_AFTER_VBLANK 4
#define VIDEO_UPDATE_SCANLINE 0x100
#define VIDEO_ALWAYS_UPDATE 0x80 /* its drawing is seen by the game: collisions */
#define UPDATE_HAS_NOT_CHANGED 1
class screen_device : public device_t
{
public:
	screen_device(const machine_config &mc, const char *tag, device_t *o, screen_type_enum = SCREEN_TYPE_RASTER);
	screen_device &set_raw(u32 pclk, u16 ht, u16 hbe, u16 hbs, u16 vt, u16 vbe, u16 vbs)
	{ m_refresh_ps = s64(double(u32(ht) * vt) * 1e12 / pclk); m_w = ht; m_h = vt; m_vis.set(hbe, (hbs ? hbs : ht) - 1, vbe, (vbs ? vbs : vt) - 1); m_rawh = true; m_htotal = ht; m_pclk = pclk; return *this; }
	screen_device &set_raw(const XTAL &p, u16 a, u16 b, u16 c, u16 d, u16 e, u16 f) { return set_raw(p.value(), a, b, c, d, e, f); }
	template <typename T> screen_device &set_refresh_hz(T hz) { m_refresh_ps = s64(1e12 / double(hz)); return *this; }
	screen_device &set_refresh(attotime a) { m_refresh_ps = a.ps; return *this; }
	screen_device &set_vblank_time(attotime v) { m_vblank_ps = v.ps; m_vbl_given = true; return *this; } bool m_vbl_given = false; /* then the signal lasts that long, whatever lines there are out of the picture */
	screen_device &set_size(u16 w, u16 h) { m_w = w; m_h = h; return *this; }
	screen_device &set_visarea(s16 a, s16 b, s16 c, s16 d) { m_vis.set(a, b, c, d); return *this; }
	screen_device &set_visarea_full() { m_vis.set(0, m_w - 1, 0, m_h - 1); return *this; }
	void configure(int, int, const rectangle &, attotime) {} void set_visible_area(int a, int b, int c, int d) { m_vis.set(a, b, c, d); }
	template <class C> screen_device &set_screen_update(u32 (C::*f)(screen_device &, bitmap_ind16 &, const rectangle &), const char *)
	{
		m_ubase = g_machine->m_config.current_device(); m_ucast = &mm_cast<C>; memcpy(m_umf, (const void *)&f, sizeof f);
		m_ucall = [](void *o, void *const *mf, screen_device &s, bitmap_ind16 &b, const rectangle &r) { u32 (C::*g)(screen_device &, bitmap_ind16 &, const rectangle &); memcpy((void *)&g, mf, sizeof g); (static_cast<C *>(o)->*g)(s, b, r); };
		return *this;
	}
	template <class C> screen_device &set_screen_update(const char *tag, u32 (C::*f)(screen_device &, bitmap_ind16 &, const rectangle &), const char *n) { set_screen_update(f, n); m_utag = tag; return *this; }
	template <class C> screen_device &set_screen_update(u32 (C::*f)(screen_device &, bitmap_rgb32 &, const rectangle &), const char *)
	{
		m_ubase = g_machine->m_config.current_device(); m_ucast = &mm_cast<C>; memcpy(m_umf, (const void *)&f, sizeof f);
		m_ucall32 = [](void *o, void *const *mf, screen_device &s, bitmap_rgb32 &b, const rectangle &r) { u32 (C::*g)(screen_device &, bitmap_rgb32 &, const rectangle &); memcpy((void *)&g, mf, sizeof g); (static_cast<C *>(o)->*g)(s, b, r); };
		return *this;
	}
	template <class C> screen_device &set_screen_update(device_t &d, u32 (C::*f)(screen_device &, bitmap_ind16 &, const rectangle &), const char *n) { set_screen_update(f, n); m_ubase = &d; return *this; }
	bool has_screen_update() const { return m_ucall || m_ucall32; } u64 refresh_attoseconds() const { return m_rawh; }
	template <typename T> screen_device &set_palette(T &&) { return *this; }
	screen_device &set_no_palette() { return *this; } screen_device &set_video_attributes(u32 v) { m_always = v & VIDEO_ALWAYS_UPDATE; return *this; } bool m_always = false; screen_device &set_native_aspect() { return *this; } screen_device &set_orientation(int) { return *this; }
	screen_device &screen_vblank_self() { return *this; }
	devcb &screen_vblank() { return m_vbl; }
	const rectangle &visible_area() const { return m_vis; } const rectangle &cliprect() const { return m_strip; }
	bitmap_ind8 &priority() { return m_pri; }
	int vpos() const; int hpos() const; bool vblank() const; u64 frame_number() const { return m_frame; } attotime frame_period() const { return attotime(m_refresh_ps); }
	attotime time_until_pos(int v, int h = 0) const; attotime time_until_vblank_start() const { return time_until_pos(m_vis.max_y + 1); } attotime scan_period() const { return attotime(m_refresh_ps / m_h); }
	int width() const { return m_w; } int height() const { return m_h; }
	/* the picture is drawn when the frame is over: what a driver names here (its scroll registers) is
	   kept as it was at each update_partial(), for the lines above it */
	template <typename T> void raster(T &t) { if (m_rsn < 6) m_rs[m_rsn++] = rst{&t, u16(sizeof t)}; }
	struct rst { void *p; u16 n; } m_rs[6]; int m_rsn = 0, m_segs = 0, m_segmax = 24; struct seg { s16 end; u8 d[62]; } *m_seg = nullptr; void raster_put(const u8 *d); void raster_get(u8 *d);
	bool update_partial(int v); void update_now() {} void reset_partial_updates() {}
	void register_screen_bitmap(bitmap_ind16 &b);
	struct vbl_cb { mm_fn fn; vbl_cb *next; } *m_vcbs = nullptr; void vblank_state(bool s) { for (vbl_cb *c = m_vcbs; c; c = c->next) c->fn(0, s, 0xff); }
	void register_vblank_callback(const struct vblank_state_delegate &d);
	void device_start() override { m_vbl.resolve(); }
	void render(const rectangle &strip);
	s64 m_refresh_ps = 16683333333, m_vblank_ps = 0; u16 m_w = 256, m_h = 256; bool m_rawh = false; u16 m_htotal = 256; u32 m_pclk = 6000000; rectangle m_vis, m_strip; devcb m_vbl; u64 m_frame = 0;
	device_t *m_ubase = nullptr; const char *m_utag = nullptr; void *(*m_ucast)(device_t *) = nullptr; void *m_umf[2];
	void (*m_ucall)(void *, void *const *, screen_device &, bitmap_ind16 &, const rectangle &) = nullptr;
	void (*m_ucall32)(void *, void *const *, screen_device &, bitmap_rgb32 &, const rectangle &) = nullptr;
	bitmap_ind8 m_pri; bitmap_ind16 m_bm; bitmap_ind16 *m_regs = nullptr;
};
extern const device_creator<screen_device> SCREEN;
struct vblank_state_delegate
{
	template <class C, class D> vblank_state_delegate(void (C::*f)(screen_device &, bool), D *o)
	{ struct T { C *o; void (C::*f)(screen_device &, bool); void operator()(offs_t, u8 s) { (o->*f)(*g_machine->m_screen, s != 0); } }; mm_set_functor(fn, T{static_cast<C *>(o), f}); }
	template <class C, class D> vblank_state_delegate(void (C::*f)(screen_device &, bool), const char *, D *o) : vblank_state_delegate(f, o) {}
	mm_fn fn;
};
class device_video_interface /* there is one screen */
{
public:
	device_video_interface(const machine_config &, device_t &, bool required = true) : m_has(required) {}
	void set_screen(std::nullptr_t) { m_has = false; } template <typename T> void set_screen(T &&) { m_has = true; }
	bool has_screen() const { return m_has; } screen_device &screen() const { return *g_machine->m_screen; } bool m_has;
};

/* --- tilemaps ------------------------------------------------------------------------ */
enum { GFX_PMASK_1 = 0xaa, GFX_PMASK_2 = 0xcc, GFX_PMASK_4 = 0xf0, GFX_PMASK_8 = 0xff00 };
enum { TILE_FLIPX = 1, TILE_FLIPY = 2, TILE_FORCE_LAYER0 = 0x10, TILE_FORCE_LAYER1 = 0x20, TILE_FORCE_LAYER2 = 0x40, TILEMAP_FLIPX = 1, TILEMAP_FLIPY = 2 };
#define TILE_FLIPYX(x) ((x) & 3)
#define TILE_FLIPXY(x) ((((x) >> 1) & 1) | (((x) << 1) & 2))
enum : u32 { TILEMAP_DRAW_CATEGORY_MASK = 15, TILEMAP_DRAW_LAYER0 = 0x10, TILEMAP_DRAW_LAYER1 = 0x20, TILEMAP_DRAW_LAYER2 = 0x40, TILEMAP_DRAW_OPAQUE = 0x80, TILEMAP_DRAW_ALL_CATEGORIES = 0x200, TILE_LINE_DISABLED = 0x80000000 };
enum { TILEMAP_PIXEL_LAYER0 = 0x10, TILEMAP_PIXEL_LAYER1 = 0x20, TILEMAP_PIXEL_LAYER2 = 0x40 };
#define TILEMAP_DRAW_CATEGORY(x) (x)
#define TILEMAP_NUM_GROUPS 256
enum { TILEMAP_SCAN_ROWS = 0, TILEMAP_SCAN_ROWS_FLIP_X, TILEMAP_SCAN_ROWS_FLIP_Y, TILEMAP_SCAN_ROWS_FLIP_XY, TILEMAP_SCAN_COLS, TILEMAP_SCAN_COLS_FLIP_X, TILEMAP_SCAN_COLS_FLIP_Y, TILEMAP_SCAN_COLS_FLIP_XY };
using tilemap_standard_mapper = int; using tilemap_memory_index = u32;
extern u32 mm_tile_gen; /* changes with each picture, and where the registers change in it */
class tilemap_t;
struct tile_data
{
	gfx_element *const *dec; gfx_element *gfx; u32 code, pal; u8 category, group, flags;
	void set(int g, u32 c, u32 col, u8 f) { gfx = dec[g]; code = c % gfx->m_total; pal = gfx->m_palbase + gfx->m_colorbase + gfx->m_gran * (col % gfx->m_colors); flags = f; }
	const u8 *mask_data = nullptr, *pen_data = nullptr;
};
#define TILE_GET_INFO_MEMBER(n) void n(tilemap_t &tilemap, tile_data &tileinfo, tilemap_memory_index tile_index)
#define TILEMAP_MAPPER_MEMBER(n) tilemap_memory_index n(u32 col, u32 row, u32 num_cols, u32 num_rows)
struct tilemap_get_info_delegate
{
	template <class D, class C> tilemap_get_info_delegate(D &d, void (C::*f)(tilemap_t &, tile_data &, u32), const char *) : obj(static_cast<C *>(&d))
	{ memcpy(mf, (const void *)&f, sizeof f); call = &tr<C>; }
	template <class C> static void MM_HOTF(tr)(void *o, void *const *m, tilemap_t &t, tile_data &i, u32 x) { void (C::*g)(tilemap_t &, tile_data &, u32); memcpy((void *)&g, m, sizeof g); (static_cast<C *>(o)->*g)(t, i, x); }
	void *obj; void *mf[2]; void (*call)(void *, void *const *, tilemap_t &, tile_data &, u32);
};
struct tilemap_mapper_delegate
{
	tilemap_mapper_delegate() {}
	template <class D, class C> tilemap_mapper_delegate(D &d, u32 (C::*f)(u32, u32, u32, u32), const char *) : obj(static_cast<C *>(&d))
	{ memcpy(mf, (const void *)&f, sizeof f); call = [](void *o, void *const *m, u32 a, u32 b, u32 c, u32 e) -> u32 { u32 (C::*g)(u32, u32, u32, u32); memcpy((void *)&g, m, sizeof g); return (static_cast<C *>(o)->*g)(a, b, c, e); }; }
	void *obj = nullptr; void *mf[2]; u32 (*call)(void *, void *const *, u32, u32, u32, u32) = nullptr;
};
class tilemap_t
{
public:
	static void *operator new(size_t n) { return mm_alloc(n, MM_HOT); } static void operator delete(void *) {}
	void mark_tile_dirty(u32) {} void mark_all_dirty() {}
	void set_scrollx(int w, s32 v) { if (u32(w) < m_srows) m_rs[w] = v; } void set_scrolly(int w, s32 v) { if (u32(w) < m_scols) m_cs[w] = v; }
	void set_scrollx(s32 v) { m_rs[0] = v; } void set_scrolly(s32 v) { m_cs[0] = v; }
	s32 scrollx(int w = 0) const { return m_rs[w]; } s32 scrolly(int w = 0) const { return m_cs[w]; }
	void set_scroll_rows(u32 n); void set_scroll_cols(u32 n);
	void set_scrolldx(int d, int f) { m_dx = d; m_dxf = f; } void set_scrolldy(int d, int f) { m_dy = d; m_dyf = f; }
	int scrolldx() const { return m_dx; } int scrolldy() const { return m_dy; }
	void set_transparent_pen(u32 p) { m_trans = true; m_mask[0][0] = p < 32 ? 1u << p : 0; }
	void configure_groups(gfx_element &g, u32 t);
	void set_transmask(int g, u32 fg, u32 bg); void set_flip(u32 a) { m_flip = u8(a); } u32 flip() const { return m_flip; }
	void map_pens_to_layer(int g, u32 pen, u32 mask, u8 layer) { for (u32 i = 0; i < 32; i++) if ((i & mask) == pen) map_pen_to_layer(g, i, layer); }
	void draw_roz(screen_device &s, bitmap_ind16 &b, const rectangle &r, u32 startx, u32 starty, int incxx, int incxy, int incyx, int incyy, bool wrap, u32 flags, u8 pri = 0, u8 pmask = 0xff);
	void map_pen_to_layer(int g, u32 pen, u8 layer); void set_palette_offset(u32 o) { m_paloff = o; } u32 palette_offset() const { return m_paloff; }
	void enable(bool e = true) { m_on = e; } bool enabled() const { return m_on; } void set_user_data(void *p) { m_user = p; } void *user_data() const { return m_user; }
	void draw(screen_device &s, bitmap_ind16 &b, const rectangle &r, u32 flags = 0, u8 pri = 0, u8 pmask = 0xff);
	void one(screen_device &s, bitmap_ind16 &b, const rectangle &r, s32 xp, s32 yp, u32 flags, u8 pri, u8 pmask);
	u32 width() const { return m_w; } u32 height() const { return m_h; } u32 rows() const { return m_nr; } u32 cols() const { return m_nc; }
	/* the whole map as a bitmap, for the drivers that mix by hand: a window of it, made on demand */
	bitmap_ind16 &pixmap_window(const rectangle &r); u16 probe(u32 x, u32 y, bool &solid); u32 m_pcol = ~0u, m_prow = 0, m_pgen = 0; u8 m_pbuf[1]; tile_data m_ptd; /* a pixel of the map: its pen, and whether layer 0 shows it */
	void set_mapper(tilemap_mapper_delegate m) { m_map = m; }
	u32 index(u32 col, u32 row) const;
	tilemap_get_info_delegate m_info; tilemap_mapper_delegate m_map; int m_std = 0; gfx_element *const *m_dec = nullptr; u16 m_tw, m_th, m_nc, m_nr; u32 m_w, m_h;
	u32 m_srows = 1, m_scols = 1; s32 *m_rs, *m_cs; s32 m_rs0 = 0, m_cs0 = 0; int m_dx = 0, m_dxf = 0, m_dy = 0, m_dyf = 0; u8 m_flip = 0; bool m_on = true, m_trans = false; u32 m_paloff = 0; void *m_user = nullptr;
	u32 (*m_mask)[2]; /* per group: the pens transparent in layer 0 and layer 1 */ u32 m_mask0[1][2] = {{0, ~0u}}; tilemap_t *m_next = nullptr; bitmap_ind16 m_pm; u16 *m_pmem = nullptr; bool m_grp = false; u32 m_ngrp = 0;
	tilemap_t(tilemap_get_info_delegate i) : m_info(i) { m_rs = &m_rs0; m_cs = &m_cs0; m_mask = m_mask0; }
};
class tilemap_manager
{
public:
	tilemap_t &create(gfxdecode_device &d, tilemap_get_info_delegate i, int std, u16 tw, u16 th, u32 c, u32 r) { return add(d, i, tilemap_mapper_delegate(), std, tw, th, c, r); }
	tilemap_t &create(gfxdecode_device &d, tilemap_get_info_delegate i, tilemap_mapper_delegate m, u16 tw, u16 th, u32 c, u32 r) { return add(d, i, m, -1, tw, th, c, r); }
	void set_flip_all(u32 a) { for (tilemap_t *t = m_list; t; t = t->m_next) t->set_flip(a); } void mark_all_dirty() {}
	tilemap_t &create(device_gfx_interface &d, tilemap_get_info_delegate i, int std, u16 tw, u16 th, u32 c, u32 r) { return add(d.m_gfx, i, tilemap_mapper_delegate(), std, tw, th, c, r); }
	tilemap_t &create(device_gfx_interface &d, tilemap_get_info_delegate i, tilemap_mapper_delegate m, u16 tw, u16 th, u32 c, u32 r) { return add(d.m_gfx, i, m, -1, tw, th, c, r); }
	tilemap_t &add(gfxdecode_device &d, tilemap_get_info_delegate i, tilemap_mapper_delegate m, int std, u16 tw, u16 th, u32 c, u32 r) { return add(d.m_gfx, i, m, std, tw, th, c, r); }
	tilemap_t &add(gfx_element *const *d, tilemap_get_info_delegate i, tilemap_mapper_delegate m, int std, u16 tw, u16 th, u32 c, u32 r);
	tilemap_t *m_list = nullptr;
};
class buffered_spriteram8_device : public device_t
{
public:
	buffered_spriteram8_device(const machine_config &mc, const char *tag, device_t *o, u32 clk = 0);
	u8 *live() const { return m_live; } u8 *buffer() const { return m_buf; } u32 bytes() const { return m_bytes; }
	void vblank_copy_rising(int s) { if (s) copy(); } void vblank_copy_falling(int s) { if (!s) copy(); }
	void write(offs_t = 0, u8 = 0) { copy(); }
	void copy(int o, int n) { memcpy(m_buf + o, m_live + o, size_t(n)); } void copy(); void device_post_config() override; u8 *m_live = nullptr, *m_buf = nullptr; u32 m_bytes = 0;
};
class buffered_spriteram16_device : public buffered_spriteram8_device
{ public: using buffered_spriteram8_device::buffered_spriteram8_device; u16 *live() const { return (u16 *)m_live; } u16 *buffer() const { return (u16 *)m_buf; } void write(offs_t = 0, u16 = 0, u16 = 0) { copy(); } };
extern const device_creator<buffered_spriteram8_device> BUFFERED_SPRITERAM8;
extern const device_creator<buffered_spriteram16_device> BUFFERED_SPRITERAM16;
