/* Address spaces of more than 64 KB, and the CPUs that have them: the 68000
 * (words, 24 bits) and the HuC6280 (bytes, 21 bits). */
#include "emu.h"
#include "mm_internal.h"
#include "m68k/rc_bus.h"
#include "v30.h"
extern "C" {
#include "m68k/m68k.h"
#include "h6280.h"
void mm_m68k_burn(int n);
int m68k_cycles_remaining(void); int m68k_execute(int);
}
using E = address_map_entry;
static inline bool covers(const E &e, offs_t a) { const offs_t b = a & ~e.m_mirror; return b >= e.m_start && b <= e.m_end; }

void address_space::widen(mm_block_s **t, bool words, bool le)
{
	m_blk = t; m_w16 = words; m_le = le; m_none = static_cast<mm_block_t *>(mm_alloc(sizeof(mm_block_t), MM_HOT)); memset(m_none, 0, sizeof *m_none);
	for (int i = 0; i < 256; i++) t[i] = m_none;
	m_pool.push_back(0xffff); /* list 0: nothing */
}
/* everything out, before other places are given (System 16's mapper) */
void address_space::clear_wide() { for (int i = 0; i < 256; i++) if (m_blk[i] != m_none) { mm_block_t *b = m_blk[i]; m_blk[i] = m_none; b->wr[0] = reinterpret_cast<u8 *>(m_spare); m_spare = b; } m_pool.resize(1); }
void address_space::compile_wide(offs_t from, offs_t to)
{
	const u32 gm = m_map->m_gmask & 0xffffff; const int p0 = int((from & 0xffffff) >> 11), p1 = std::min(int((to & 0xffffff) >> 11), int(gm >> 11)); u16 lists[2] = {0, 0};
	for (int p = p0; p <= p1; p++)
	{
		const u8 *direct[2] = {nullptr, nullptr}; const offs_t a0 = offs_t(p) << 11, a1 = a0 + 2047;
		for (int w = 0; w < 2; w++)
		{
			u16 l[64]; int n = 0; bool first = true;
			for (int i = int(m_map->m_e.size()) - 1; i >= 0 && n < 63; i--)
			{
				E &e = *m_map->m_e[i]; const int kind = w ? e.m_wk : e.m_rk;
				if (kind == E::M_NONE || (e.m_view && e.m_view->m_cur != e.m_viewn)) continue;
				const offs_t b0 = a0 & ~e.m_mirror, b1 = a1 & ~e.m_mirror; if (b1 < e.m_start || b0 > e.m_end) continue;
				const bool full = (e.m_mirror & 2047) == 0 && b0 >= e.m_start && b1 <= e.m_end; l[n++] = u16(i);
				if (full && first && (e.m_mask & 2047) == 2047 && e.m_mem && (kind == E::M_RAM || kind == E::M_ROM)) direct[w] = e.m_mem + ((b0 - e.m_start) & e.m_mask);
				first = false; if (full) break;
			}
			lists[w] = n ? list(l, n) : 0;
		}
		mm_block_t *&b = m_blk[p >> 5];
		if (b == m_none) { if (!lists[0] && !lists[1]) continue; if (m_spare) { b = m_spare; m_spare = reinterpret_cast<mm_block_t *>(b->wr[0]); } else b = static_cast<mm_block_t *>(mm_alloc(sizeof(mm_block_t), MM_HOT)); memset(b, 0, sizeof *b); }
		b->rd[p & 31] = direct[0]; b->wr[p & 31] = const_cast<u8 *>(direct[1]); b->rl[p & 31] = lists[0]; b->wl[p & 31] = lists[1];
	}
	if (gm < 0xffffff) for (u32 i = (gm >> 16) + 1; i < 256; i++) m_blk[i] = m_blk[i & (gm >> 16)];
	m_cpu->space_changed(this);
}
E *MM_HOTF(address_space::find_wide)(offs_t a, bool w)
{
	const mm_block_t *b = m_blk[(a >> 16) & 255]; const int p = (a >> 11) & 31;
	for (const u16 *l = &m_pool[w ? b->wl[p] : b->rl[p]]; *l != 0xffff; l++) { E &e = *m_map->m_e[*l]; if (covers(e, a) || (m_w16 && covers(e, a | 1))) return &e; }
	return nullptr;
}
/* a is even; words */
u32 MM_HOTF(address_space::wide_r16)(offs_t a, u32 mask)
{
	a &= m_map->m_gmask; E *q = find_wide(a, false); if (!q) { if (!m_fall) return 0; q = m_fall; } E &e = *q; const offs_t o = (((a - e.m_start) & ~e.m_mirror) & e.m_mask) | (a & e.m_sel);
	switch (e.m_rk)
	{
	case E::M_RAM: case E::M_ROM: return *reinterpret_cast<const u16 *>(e.m_mem + (o & ~1u));
	case E::M_PORT: return e.m_port->read() & 0xffff;
	case E::M_BANK: return e.m_rbank->m_base ? *reinterpret_cast<const u16 *>(e.m_rbank->m_base + (o & ~1u)) : 0;
	case E::M_FN:
		if (e.m_umask == 0xff) { const u32 v = e.m_rf(o >> 1, 0, 0xff) & 0xff; return e.m_cs16 ? v * 0x101 : v; } if (e.m_umask == 0xff00) return (e.m_rf(o >> 1, 0, 0xff) & 0xff) << 8;
		if (e.m_start == e.m_end) { const u32 v = e.m_rf(0, 0, 0xff) & 0xff; return (e.m_start & 1) != m_le ? v : v << 8; }
		if (e.m_r8) { u32 v = 0; const offs_t b = o & ~1u; if (mask & 0xff) v = e.m_rf(m_le ? b : b + 1, 0, 0xff) & 0xff; if (mask & 0xff00) v |= (e.m_rf(m_le ? b + 1 : b, 0, 0xff) & 0xff) << 8; return v; }
		return e.m_rf(o >> 1, 0, mask) & 0xffff;
	default: return 0;
	}
}
void MM_HOTF(address_space::wide_w16)(offs_t a, u32 d, u32 mask)
{
	a &= m_map->m_gmask; E *q = find_wide(a, true); if (!q) { if (!m_fall) return; q = m_fall; } E &e = *q; const offs_t o = (((a - e.m_start) & ~e.m_mirror) & e.m_mask) | (a & e.m_sel);
	switch (e.m_wk)
	{
	case E::M_RAM: { u16 *p = reinterpret_cast<u16 *>(e.m_mem + (o & ~1u)); *p = u16((*p & ~mask) | (d & mask)); break; }
	case E::M_BANK: if (e.m_wbank->m_base) { u16 *p = reinterpret_cast<u16 *>(e.m_wbank->m_base + (o & ~1u)); *p = u16((*p & ~mask) | (d & mask)); } break;
	case E::M_FN:
		if (e.m_umask == 0xff) { if (mask & 0xff) e.m_wf(o >> 1, d & 0xff, 0xff); else if (e.m_cs16) e.m_wf(o >> 1, (d >> 8) & 0xff, 0xff); /* a 68000 puts a byte on both halves */ } else if (e.m_umask == 0xff00) { if (mask & 0xff00) e.m_wf(o >> 1, (d >> 8) & 0xff, 0xff); }
		else if (e.m_start == e.m_end) { if ((e.m_start & 1) != m_le) { if (mask & 0xff) e.m_wf(0, d & 0xff, 0xff); } else if (mask & 0xff00) e.m_wf(0, (d >> 8) & 0xff, 0xff); }
		else if (e.m_w8) { const offs_t b = o & ~1u; if (mask & 0xff) e.m_wf(m_le ? b : b + 1, d & 0xff, 0xff); if (mask & 0xff00) e.m_wf(m_le ? b + 1 : b, (d >> 8) & 0xff, 0xff); }
		else e.m_wf(o >> 1, d, mask);
		break;
	default: break;
	}
}
u8 MM_HOTF(address_space::wide_r8)(offs_t a)
{
	a &= 0xffffff; const u8 *p = m_blk[a >> 16]->rd[(a >> 11) & 31];
	if (m_le) { if (p) return p[a & 2047]; const u32 v = wide_r16(a & ~1u, (a & 1) ? 0xff00 : 0xff); return u8((a & 1) ? v >> 8 : v); }
	if (m_w16) { if (p) return p[(a & 2047) ^ 1]; const u32 v = wide_r16(a & ~1u, (a & 1) ? 0xff : 0xff00); return u8((a & 1) ? v : v >> 8); }
	if (p) return p[a & 2047];
	a &= m_map->m_gmask; E *q = find_wide(a, false); if (!q) return m_map->m_unmap; E &e = *q; const offs_t o = (((a - e.m_start) & ~e.m_mirror) & e.m_mask) | (a & e.m_sel);
	switch (e.m_rk) { case E::M_RAM: case E::M_ROM: return e.m_mem[o]; case E::M_PORT: return u8(e.m_port->read()); case E::M_FN: return u8(e.m_rf(o, 0, 0xff)); default: return m_map->m_unmap; }
}
void MM_HOTF(address_space::wide_w8)(offs_t a, u8 d)
{
	a &= 0xffffff; u8 *p = m_blk[a >> 16]->wr[(a >> 11) & 31];
	if (m_le) { if (p) p[a & 2047] = d; else if (a & 1) wide_w16(a & ~1u, u32(d) << 8, 0xff00); else wide_w16(a, d, 0xff); return; }
	if (m_w16) { if (p) p[(a & 2047) ^ 1] = d; else if (a & 1) wide_w16(a & ~1u, d, 0xff); else wide_w16(a, u32(d) << 8, 0xff00); return; }
	if (p) { p[a & 2047] = d; return; }
	a &= m_map->m_gmask; E *q = find_wide(a, true); if (!q) return; E &e = *q; const offs_t o = (((a - e.m_start) & ~e.m_mirror) & e.m_mask) | (a & e.m_sel);
	switch (e.m_wk) { case E::M_RAM: e.m_mem[o] = d; break; case E::M_FN: e.m_wf(o, d, 0xff); break; default: break; }
}

/* --- 68000 (one: the core's state is global) ------------------------------------------------ */
DEFINE_DEVICE_TYPE(M68000, m68000_device, "m68000", "") DEFINE_DEVICE_TYPE(M68010, m68010_device, "m68010", "")
static m68000_device *s_68k;
#if MM_TWO_68K
mm_block_t **mm_m68k_blk;
extern "C" { extern rc_m68k_wlog_t rc_m68k_wlog; }
/* the core's state is this CPU's from now on */
void MM_HOTF(m68000_device::use)()
{
	if (s_68k == this) return;
	if (s_68k) { s_68k->m_pc = m68k_get_reg(nullptr, M68K_REG_PC); m68k_get_context(s_68k->m_ctx); }
	m68k_set_context(m_ctx); s_68k = this; mm_m68k_blk = m_tab; rc_m68k_changes++; rc_m68k_wlog.n = 0; rc_m68k_wlog.overflow = 0;
}
#else
mm_block_t *mm_m68k_blk[256];
#endif
m68000_device::m68000_device(const machine_config &mc, const char *tag, device_t *o, u32 clk) : cpu_device(mc, M68000, tag, o, clk) {}
extern "C" int MM_HOTF(rc_m68k_int_ack)(int l) { if (s_68k->m_hold & (1 << l)) { s_68k->m_hold &= ~(1 << l); s_68k->m_lines &= ~(1 << l); s_68k->level(); } return M68K_INT_ACK_AUTOVECTOR; }
extern "C" unsigned MM_HOTF(rc_m68k_read16_slow)(unsigned a) { rc_m68k_changes++; return s_68k->m_space[AS_PROGRAM]->wide_r16(a & ~1u, 0xffff); }
extern "C" unsigned MM_HOTF(rc_m68k_read8_slow)(unsigned a) { rc_m68k_changes++; const u32 v = s_68k->m_space[AS_PROGRAM]->wide_r16(a & ~1u, (a & 1) ? 0xff : 0xff00); return (a & 1) ? v & 0xff : (v >> 8) & 0xff; }
extern "C" void MM_HOTF(rc_m68k_write16_slow)(unsigned a, unsigned v) { rc_m68k_changes++; s_68k->m_space[AS_PROGRAM]->wide_w16(a & ~1u, v & 0xffff, 0xffff); }
/* a byte goes out on both halves of the bus, as on the real one: some boards store the whole word */
extern "C" void MM_HOTF(rc_m68k_write8_slow)(unsigned a, unsigned v) { rc_m68k_changes++; s_68k->m_space[AS_PROGRAM]->wide_w16(a & ~1u, (v & 0xff) * 0x101, (a & 1) ? 0xff : 0xff00); }
void m68000_device::bind_spaces()
{
#if MM_TWO_68K
	m_ctx = mm_alloc(m68k_context_size(), MM_HOT); m_tab = static_cast<mm_block_t **>(mm_alloc(256 * sizeof(void *), MM_HOT)); if (s_68k && s_68k->m_ctx) m68k_get_context(s_68k->m_ctx); s_68k = this; mm_m68k_blk = m_tab;
#else
	s_68k = this;
#endif
	m_space[AS_PROGRAM]->widen(mm_m68k_blk, true);
	/* its ROM as words */
	if (memory_region *r = m_owner->memregion(basetag())) { u8 *p = r->base(); for (u32 i = 0; i + 1 < r->bytes(); i += 2) std::swap(p[i], p[i + 1]); }
	m68k_init(); m68k_set_cpu_type(m_010 ? M68K_CPU_TYPE_68010 : M68K_CPU_TYPE_68000);
}
void m68000_device::device_start() { cpu_device::device_start(); }
#if MM_TWO_68K
void m68000_device::device_reset() { m_lines = m_hold = 0; m_ic = 0; if (s_68k != this && s_68k->m_run) { m_boot = true; return; } use(); m_boot = false; m68k_set_irq(0); m68k_pulse_reset(); }
#else
void m68000_device::device_reset() { m_lines = m_hold = 0; m_ic = 0; m68k_set_irq(0); m68k_pulse_reset(); }
#endif
void MM_HOTF(m68000_device::level)()
{
#if MM_TWO_68K
	if (s_68k != this) { m_late = true; return; }
#endif
	int l = 0; for (int i = 7; i > 0; i--) if (m_lines & (1 << i)) { l = i; break; } m68k_set_irq(unsigned(l)); }
void MM_HOTF(m68000_device::run)(int n)
{
#if MM_TWO_68K
	use(); if (m_boot) { const int a = m_lines, b = m_hold; device_reset(); m_lines = a; m_hold = b; m_late = true; } if (m_late) { m_late = false; level(); }
#endif
	m_ic += n; if (m_ic > 0) { m_run = true; m_ic -= m68k_execute(m_ic); m_run = false; } }
void MM_HOTF(m68000_device::input)(int l, int st) { if (l < 1 || l > 7) return; if (st == CLEAR_LINE) { m_lines &= ~(1 << l); m_hold &= ~(1 << l); } else { m_lines |= 1 << l; if (st == HOLD_LINE) m_hold |= 1 << l; } level(); }
int m68000_device::left() { const int k = m_run ? m68k_cycles_remaining() : m_ic; return k > 0 ? k : 0; }
void m68000_device::eat(int n) { if (m_run) mm_m68k_burn(n); else m_ic -= n; }
u32 m68000_device::pc()
{
#if MM_TWO_68K
	if (s_68k != this) return m_pc;
#endif
	return m68k_get_reg(nullptr, M68K_REG_PC); }

/* --- HuC6280 ----------------------------------------------------------------------------------- */
DEFINE_DEVICE_TYPE(H6280, h6280_device, "h6280", "")
h6280_device::h6280_device(const machine_config &mc, const char *tag, device_t *o, u32 clk) : cpu_device(mc, H6280, tag, o, clk) {}
void h6280_device::bind_spaces()
{
	c = static_cast<h6280_t *>(mm_alloc(sizeof(h6280_t), MM_HOT)); h6280_init(c); c->user = this; m_blk = static_cast<mm_block_s **>(mm_alloc(256 * sizeof(void *), MM_HOT)); m_space[AS_PROGRAM]->widen(m_blk, false); c->user = this;
	c->read = [](void *u, uint32_t a) -> uint8_t { return static_cast<h6280_device *>(u)->m_space[AS_PROGRAM]->wide_r8(a); }; c->write = [](void *u, uint32_t a, uint8_t d) { static_cast<h6280_device *>(u)->m_space[AS_PROGRAM]->wide_w8(a, d); };
}
void h6280_device::space_changed(address_space *s)
{
	if (s != m_space[AS_PROGRAM]) return;
	/* its banks of 8 KB that are plain memory */
	for (int b = 0; b < 255; b++)
	{
		const mm_block_t *k = m_blk[b >> 3]; const int p = (b & 7) * 4; const u8 *r = k->rd[p]; u8 *w = k->wr[p];
		for (int i = 1; i < 4; i++) { if (r && k->rd[p + i] != r + 2048 * i) r = nullptr; if (w && k->wr[p + i] != w + 2048 * i) w = nullptr; }
		c->read_bank[b] = r; c->write_bank[b] = w;
	}
}
void h6280_device::device_start() { cpu_device::device_start(); m_pi.resolve(); m_po.resolve(); if (!m_pi.isnull()) c->port_r = [](void *u) -> uint8_t { return u8(static_cast<h6280_device *>(u)->m_pi.read(0, 0xff)); }; if (!m_po.isnull()) c->port_w = [](void *u, uint8_t d) { static_cast<h6280_device *>(u)->m_po(0, d); }; } void h6280_device::device_reset() { h6280_reset(c); }
void MM_HOTF(h6280_device::run)(int n) { h6280_run(c, n); }
void h6280_device::input(int l, int st) { if (l == INPUT_LINE_NMI) h6280_set_irq_line(c, H6280_NMI_LINE, st != CLEAR_LINE); else h6280_set_irq_line(c, l, st != CLEAR_LINE); }
int h6280_device::left() { return c->icount > 0 ? c->icount : 0; } void h6280_device::eat(int n) { c->icount -= n; } u32 h6280_device::pc() { return c->pc; }

/* --- V30 (words, 20 bits, little endian; its ports as words too) -------------------------------- */
DEFINE_DEVICE_TYPE(V30, v30_device, "v30", "")
v30_device::v30_device(const machine_config &mc, const char *tag, device_t *o, u32 clk) : cpu_device(mc, V30, tag, o, clk) {}
/* the 8088 is this one with a bus of bytes, and slower: its clock counts for three fifths */
i8088_device::i8088_device(const machine_config &mc, const char *tag, device_t *o, u32 clk) : v30_device(mc, tag, o, clk / 5 * 3) { m_bytes8 = true; } const device_creator<i8088_device> I8088{"i8088"};
void v30_device::bind_spaces()
{
	c = static_cast<v30_cpu *>(mm_alloc(sizeof(v30_cpu), MM_HOT)); memset(&c->mem, 0, sizeof c->mem);
	for (int i : {AS_PROGRAM, AS_IO}) if (m_space[i]) { if (m_bytes8) m_space[i]->widen(static_cast<mm_block_s **>(mm_alloc(256 * sizeof(void *), MM_HOT)), false); else m_space[i]->widen(static_cast<mm_block_s **>(mm_alloc(256 * sizeof(void *), MM_HOT)), true, true); }
	v30_mem &m = c->mem; m.ctx = this;
#define SP(n) static_cast<v30_device *>(x)->m_space[n]
	m.read8 = [](void *x, uint32_t a) -> uint8_t { return SP(AS_PROGRAM)->wide_r8(a); }; m.read16 = [](void *x, uint32_t a) -> uint16_t { return u16(SP(AS_PROGRAM)->wide_r16(a, 0xffff)); };
	m.write8 = [](void *x, uint32_t a, uint8_t d) { SP(AS_PROGRAM)->wide_w8(a, d); }; m.write16 = [](void *x, uint32_t a, uint16_t d) { SP(AS_PROGRAM)->wide_w16(a, d, 0xffff); };
	m.in8 = [](void *x, uint32_t a) -> uint8_t { return SP(AS_IO)->wide_r8(a); }; m.in16 = [](void *x, uint32_t a) -> uint16_t { address_space *s = SP(AS_IO); if (a & 1) return u16(s->wide_r8(a) | (s->wide_r8(a + 1) << 8)); return u16(s->wide_r16(a, 0xffff)); };
	m.out8 = [](void *x, uint32_t a, uint8_t d) { SP(AS_IO)->wide_w8(a, d); }; m.out16 = [](void *x, uint32_t a, uint16_t d) { address_space *s = SP(AS_IO); if (a & 1) { s->wide_w8(a, u8(d)); s->wide_w8(a + 1, u8(d >> 8)); } else s->wide_w16(a, d, 0xffff); };
	if (m_bytes8) /* the 8088's: a word is two bytes, and each goes through the bus by itself */
	{
		m.read16 = [](void *x, uint32_t a) -> uint16_t { address_space *s = SP(AS_PROGRAM); const u8 l = s->wide_r8(a); return u16(l | (s->wide_r8(a + 1) << 8)); }; m.write16 = [](void *x, uint32_t a, uint16_t d) { address_space *s = SP(AS_PROGRAM); s->wide_w8(a, u8(d)); s->wide_w8(a + 1, u8(d >> 8)); };
		m.in16 = [](void *x, uint32_t a) -> uint16_t { address_space *s = SP(AS_IO); const u8 l = s->wide_r8(a); return u16(l | (s->wide_r8(a + 1) << 8)); }; m.out16 = [](void *x, uint32_t a, uint16_t d) { address_space *s = SP(AS_IO); s->wide_w8(a, u8(d)); s->wide_w8(a + 1, u8(d >> 8)); };
	}
	m.ack = [](void *x) -> int { v30_device *d = static_cast<v30_device *>(x); if (d->m_hold) { d->m_hold = false; d->c->set_irq(0); } return d->m_hasack ? d->irq_ack() : d->m_vector; };
#undef SP
}
void v30_device::space_changed(address_space *s) { if (s != m_space[AS_PROGRAM]) return; for (int p = 0; p < 512; p++) { const mm_block_t *k = s->m_blk[p >> 5]; c->mem.rd[p] = k->rd[p & 31]; c->mem.wr[p] = k->wr[p & 31]; } }
void v30_device::device_start() { cpu_device::device_start(); c->start(); } void v30_device::device_reset() { c->reset(); m_hold = false; }
void MM_HOTF(v30_device::run)(int n) { c->run(n); }
void v30_device::input(int l, int st) { if (l == INPUT_LINE_NMI) c->set_nmi(st != CLEAR_LINE); else if (l == 0) { m_hold = st == HOLD_LINE; c->set_irq(st != CLEAR_LINE); } else c->set_poll(st); }
int v30_device::left() { return c->m_icount > 0 ? c->m_icount : 0; } void v30_device::eat(int n) { c->m_icount -= n; } u32 v30_device::pc() { return c->pc(); }
