/* The CPU cores (core/) as devices. */
#include "emu.h"
#include "mm_internal.h"
extern "C" {
#include "m6502.h"
#include "mcs51.h"
#include "i8048.h"
}
#include "hd63701.h"

#define CPU_CTOR(C, T, S) C::C(const machine_config &mc, const char *tag, device_t *o, u32 clk) : cpu_device(mc, T, tag, o, clk) {}

/* --- Z80 --- */
DEFINE_DEVICE_TYPE(Z80, z80_device, "z80", "")
z80_device::z80_device(const machine_config &mc, device_type t, const char *tag, device_t *o, u32 clk) : cpu_device(mc, t, tag, o, clk) {}
z80_device::z80_device(const machine_config &mc, const char *tag, device_t *o, u32 clk) : cpu_device(mc, Z80, tag, o, clk) {}
static uint8_t MM_HOTF(z_rd)(z80_t *c, uint16_t a) { return static_cast<z80_device *>(c->user)->m_space[AS_PROGRAM]->slow_r(a); }
static void MM_HOTF(z_wr)(z80_t *c, uint16_t a, uint8_t d) { static_cast<z80_device *>(c->user)->m_space[AS_PROGRAM]->slow_w(a, d); }
static uint8_t MM_HOTF(z_in)(z80_t *c, uint16_t a) { address_space *s = static_cast<z80_device *>(c->user)->m_space[AS_IO]; return s ? s->slow_r(a) : 0; }
static void MM_HOTF(z_out)(z80_t *c, uint16_t a, uint8_t d) { address_space *s = static_cast<z80_device *>(c->user)->m_space[AS_IO]; if (s) s->slow_w(a, d); }
void z80_device::device_start() { cpu_device::device_start(); if (m_daisy && m_daisy->devname)
	{
		int n = 0; for (const z80_daisy_config *q = m_daisy; q->devname && n < 4; q++) if (device_t *d = m_owner->subdevice(q->devname)) m_chain[n++] = d;
		if (n) { c.irq_ack_ctx = this; c.irq_ack = [](void *x) -> uint8_t { for (device_t *d : static_cast<z80_device *>(x)->m_chain) { if (!d) break; const int s = d->daisy_state(); if (s & 2) return u8(d->daisy_ack()); if (s & 1) break; } return 0xff; }; c.reti = [](void *x) { for (device_t *d : static_cast<z80_device *>(x)->m_chain) if (d && d->daisy_served()) { d->daisy_reti(); return; } }; }
	}
 else if (m_hasack) { c.irq_ack_ctx = this; c.irq_ack = [](void *x) -> uint8_t { return u8(static_cast<z80_device *>(x)->irq_ack()); }; } }
void z80_device::bind_spaces()
{
	z80_init(&c); c.m1_wait = m_m1; c.user = this; c.read = z_rd; c.write = z_wr; c.in = z_in; c.out = z_out;
	m_space[AS_PROGRAM]->m_rd = c.rd_page; m_space[AS_PROGRAM]->m_wr = c.wr_page;
	if (m_space[AS_OPCODES]) { m_op = static_cast<const u8 **>(mm_alloc(256 * sizeof(u8 *), MM_HOT)); m_space[AS_OPCODES]->m_rd = m_op; c.op_page = m_op; }
}
void z80_device::device_reset() { const int ic = c.icount; z80_reset(&c); c.icount = ic; }
void z80_device::run(int n) { z80_run(&c, n); }
void z80_device::input(int line, int st)
{
	if (m_chain[0] && line == INPUT_LINE_IRQ0) { st = CLEAR_LINE; for (device_t *d : m_chain) { if (!d) break; const int q = d->daisy_state(); if (q & 2) st = ASSERT_LINE; if (q) break; } } /* all of them are on the same wire */
	if (line == INPUT_LINE_NMI) { if (st == HOLD_LINE) { z80_set_nmi_line(&c, 1); z80_set_nmi_line(&c, 0); } else z80_set_nmi_line(&c, st); return; }
	if (st == HOLD_LINE) z80_hold_irq(&c, u8(m_vector)); else { c.irq_hold = 0; c.irq_vector = u8(m_vector); z80_set_irq_line(&c, st); }
	if (m_vector_once) m_vector = 0xff;
}

/* --- 6809, 6309, KONAMI-1 --- */
DEFINE_DEVICE_TYPE(MC6809, mc6809_device, "mc6809", "") DEFINE_DEVICE_TYPE(MC6809E, mc6809e_device, "mc6809e", "") DEFINE_DEVICE_TYPE(KONAMI1, konami1_device, "konami1", "")
DEFINE_DEVICE_TYPE(HD6309, hd6309_device, "hd6309", "") DEFINE_DEVICE_TYPE(HD6309E, hd6309e_device, "hd6309e", "")
mc6809_device::mc6809_device(const machine_config &mc, device_type t, const char *tag, device_t *o, u32 clk, int div) : m6809_base_device(mc, t, tag, o, clk, div) {}
mc6809_device::mc6809_device(const machine_config &mc, const char *tag, device_t *o, u32 clk) : mc6809_device(mc, MC6809, tag, o, clk, 4) {}
mc6809e_device::mc6809e_device(const machine_config &mc, const char *tag, device_t *o, u32 clk) : mc6809_device(mc, MC6809E, tag, o, clk, 1) {}
konami1_device::konami1_device(const machine_config &mc, const char *tag, device_t *o, u32 clk) : mc6809_device(mc, KONAMI1, tag, o, clk, 1) {}
hd6309_device::hd6309_device(const machine_config &mc, device_type t, const char *tag, device_t *o, u32 clk, int div) : m6809_base_device(mc, t, tag, o, clk, div) {}
hd6309_device::hd6309_device(const machine_config &mc, const char *tag, device_t *o, u32 clk) : hd6309_device(mc, HD6309, tag, o, clk, 4) {}
hd6309e_device::hd6309e_device(const machine_config &mc, const char *tag, device_t *o, u32 clk) : hd6309_device(mc, HD6309E, tag, o, clk, 1) {}
static uint8_t MM_HOTF(m_rd)(void *x, uint16_t a) { return static_cast<m6809_base_device *>(x)->m_space[AS_PROGRAM]->slow_r(a); }
static void MM_HOTF(m_wr)(void *x, uint16_t a, uint8_t d) { m6809_base_device *b = static_cast<m6809_base_device *>(x); b->core().spin_break(); b->m_space[AS_PROGRAM]->slow_w(a, d); }
static void MM_HOTF(m_ack)(void *x, int l) { static_cast<m6809_base_device *>(x)->ack(l); }
void m6809_base_device::ack(int l) { const u8 b = l == INPUT_LINE_NMI ? 4 : u8(1 << l); if (m_hold & b) { m_hold &= ~b; core().set_input(l, CLEAR_LINE); } }
void m6809_base_device::bind_spaces()
{ m6809_mem &m = core().mem; m.read = m_rd; m.write = m_wr; m.ctx = this; m.irq_ack = m_ack; m_space[AS_PROGRAM]->m_rd = m.rd; m_space[AS_PROGRAM]->m_wr = m.wr; }
void mc6809_device::device_start() { cpu_device::device_start(); c.start(); }
DEFINE_DEVICE_TYPE(KONAMI, konami_cpu_device, "konami", "")
konami_cpu_device::konami_cpu_device(const machine_config &mc, const char *tag, device_t *o, u32 clk) : m6809_base_device(mc, KONAMI, tag, o, clk, 4) {}
void konami_cpu_device::device_start() { cpu_device::device_start(); c.start(); m_lines.resolve(); c.set_lines_cb = [](void *x, uint8_t d) { static_cast<konami_cpu_device *>(x)->m_lines(0, d); }; }
void hd6309_device::device_start() { cpu_device::device_start(); c.start(); }
void m6809_base_device::device_reset() { core().reset(); }
void m6809_base_device::input(int l, int st) { const u8 b = l == INPUT_LINE_NMI ? 4 : u8(1 << l); if (st == HOLD_LINE) m_hold |= b; else m_hold &= ~b; core().set_input(l, st == CLEAR_LINE ? CLEAR_LINE : ASSERT_LINE); }

/* --- 6502 --- */
DEFINE_DEVICE_TYPE(M6502, m6502_device, "m6502", "") CPU_CTOR(m6502_device, M6502, "")
static uint8_t MM_HOTF(s_rd)(m6502_t *c, uint16_t a) { return static_cast<m6502_device *>(c->user)->m_space[AS_PROGRAM]->slow_r(a); }
static void MM_HOTF(s_wr)(m6502_t *c, uint16_t a, uint8_t d) { static_cast<m6502_device *>(c->user)->m_space[AS_PROGRAM]->slow_w(a, d); }
void m6502_device::bind_spaces() { c = static_cast<m6502_t *>(mm_alloc(sizeof(m6502_t), MM_HOT)); c->user = this; c->read = s_rd; c->write = s_wr; m_space[AS_PROGRAM]->m_rd = c->rd_page; m_space[AS_PROGRAM]->m_wr = c->wr_page; }
void m6502_device::device_start() { cpu_device::device_start(); } void m6502_device::device_reset() { m6502_reset(c); } void m6502_device::run(int n) { m6502_run(c, n); }
void m6502_device::input(int l, int st) { if (l == INPUT_LINE_NMI) { if (st != CLEAR_LINE && !m_idle) c->nmi = 1; m_idle = st != CLEAR_LINE && st != HOLD_LINE; } else { c->irq = st != CLEAR_LINE; c->irq_hold = st == HOLD_LINE; } }
int m6502_device::left() { return c->icount > 0 ? c->icount : 0; } void m6502_device::eat(int n) { c->icount -= n; } u32 m6502_device::pc() { return c->pc; }

DEFINE_DEVICE_TYPE(M65C02, m65c02_device, "m65c02", "") m65c02_device::m65c02_device(const machine_config &mc, const char *tag, device_t *o, u32 clk) : m6502_device(mc, tag, o, clk) {}
void m65c02_device::device_start() { m6502_device::device_start(); c->c02 = 1; }

/* --- 8751 --- */
DEFINE_DEVICE_TYPE(I8751, i8751_device, "i8751", "") CPU_CTOR(i8751_device, I8751, "")
void i8751_device::bind_spaces()
{
	c = static_cast<mcs51_t *>(mm_alloc(sizeof(mcs51_t), MM_HOT)); memory_region *r = m_owner->memregion(basetag()); if (!r) { mm_fatal("no ROM for", tag()); return; }
	mcs51_init(c, r->base(), r->bytes() < m_romtop ? r->bytes() : m_romtop); c->user = this;
	c->port_r = [](void *u, int p) -> uint8_t { i8751_device *d = static_cast<i8751_device *>(u); return u8(d->m_in[p].read(0, 0xff)) & d->m_forced[p & 3]; }; c->port_w = [](void *u, int p, uint8_t d) { static_cast<i8751_device *>(u)->m_out[p](0, d); };
	c->xdata_r = [](void *u, uint16_t a) -> uint8_t { address_space *s = static_cast<i8751_device *>(u)->m_space[AS_IO]; return s ? s->slow_r(a) : 0; }; c->xdata_w = [](void *u, uint16_t a, uint8_t d) { address_space *s = static_cast<i8751_device *>(u)->m_space[AS_IO]; if (s) s->slow_w(a, d); };
}
void i8751_device::device_start() { cpu_device::device_start(); m_in.resolve_all(); m_out.resolve_all(); } void i8751_device::device_reset() { mcs51_reset(c); } void i8751_device::run(int n) { mcs51_run(c, n); }
void i8751_device::input(int l, int st) { mcs51_set_irq_line(c, l, st != CLEAR_LINE); } int i8751_device::left() { return c->icount > 0 ? c->icount : 0; } void i8751_device::eat(int n) { c->icount -= n; } u32 i8751_device::pc() { return c->pc; }

/* --- 8039, 8049 (one at a time: the core has its ROM in a global) --- */
DEFINE_DEVICE_TYPE(I8039, mcs48_cpu_device, "i8039", "") DEFINE_DEVICE_TYPE(I8049, mcs48_cpu_device, "i8049", "") DEFINE_DEVICE_TYPE(I8749, mcs48_cpu_device, "i8749", "") DEFINE_DEVICE_TYPE(I8748, mcs48_cpu_device, "i8748", "") DEFINE_DEVICE_TYPE(I8035, mcs48_cpu_device, "i8035", "") DEFINE_DEVICE_TYPE(I8048, mcs48_cpu_device, "i8048", "") CPU_CTOR(mcs48_cpu_device, I8039, "")
extern "C" { const unsigned char *dkong_rom_cpu2; }
static mcs48_cpu_device *s_48;
extern "C" void i8048_port_write(struct i8048_state_S *, unsigned char p, unsigned char d) { if (p < 3) s_48->m_out[p] = d; if (p == 1) s_48->m_p1(0, d); else if (p == 2) s_48->m_p2(0, d); else if (p == 0) s_48->m_bo(0, d); }
extern "C" { extern int (*i8048_test)(int); extern unsigned char (*i8048_latch)(int); }
static int t48(int w) { return w ? (s_48->m_t1.isnull() ? 1 : s_48->m_t1.read() & 1) : (s_48->m_t0.isnull() ? 1 : s_48->m_t0.read() & 1); }
static unsigned char l48(int p) { return s_48->m_out[p]; }
extern "C" unsigned char i8048_port_read(struct i8048_state_S *, unsigned char p) { return u8(p == 1 ? s_48->m_i1.read(0, 0xff) & s_48->m_out[1] : p == 2 ? s_48->m_i2.read(0, 0xff) & s_48->m_out[2] : s_48->m_b.read(0, 0xff)); }
extern "C" unsigned char i8048_xdm_read(struct i8048_state_S *, unsigned char a) { address_space *s = s_48->m_space[AS_IO]; return s ? s->slow_r(a) : 0xff; }
extern "C" void i8048_xdm_write(struct i8048_state_S *, unsigned char a, unsigned char d) { address_space *s = s_48->m_space[AS_IO]; if (s) s->slow_w(a, d); }
void mcs48_cpu_device::device_start()
{ cpu_device::device_start(); c = static_cast<i8048_state_S *>(mm_alloc(sizeof(i8048_state_S), MM_HOT)); s_48 = this; for (devcb *d : {&m_p1, &m_p2, &m_i1, &m_i2, &m_t0, &m_t1, &m_b, &m_bo, &m_pr}) d->resolve(); memory_region *r = m_owner->memregion(basetag()); dkong_rom_cpu2 = r ? r->base() : nullptr; if (!r) mm_fatal("no ROM for", tag()); }
void mcs48_cpu_device::device_reset() { i8048_reset(c); c->notINT = 1; m_out[0] = m_out[1] = m_out[2] = 0xff; i8048_test = t48; i8048_latch = l48; }
void mcs48_cpu_device::run(int n) { m_ic += n; while (m_ic > 0) { const unsigned long a = c->cycles; i8048_step(c); int k = int(c->cycles - a); m_ic -= k ? k : 1; } }
void mcs48_cpu_device::input(int, int st) { c->notINT = st == CLEAR_LINE; } u32 mcs48_cpu_device::pc() { return c->PC; }

/* --- 6800, 6802, 6808 --- */
#include "m6800.h"
DEFINE_DEVICE_TYPE(M6800, m6800_cpu_device, "m6800", "") DEFINE_DEVICE_TYPE(M6802, m6802_cpu_device, "m6802", "") DEFINE_DEVICE_TYPE(M6808, m6808_cpu_device, "m6808", "")
m6800_cpu_device::m6800_cpu_device(const machine_config &mc, const char *tag, device_t *o, u32 clk) : m6800_cpu_device(mc, M6800, tag, o, clk, 1, false) {}
m6802_cpu_device::m6802_cpu_device(const machine_config &mc, const char *tag, device_t *o, u32 clk) : m6800_cpu_device(mc, M6802, tag, o, clk, 4, true) {} m6808_cpu_device::m6808_cpu_device(const machine_config &mc, const char *tag, device_t *o, u32 clk) : m6800_cpu_device(mc, M6808, tag, o, clk, 4, false) {}
void m6800_cpu_device::bind_spaces()
{
	c = static_cast<m6800_cpu *>(mm_alloc(sizeof(m6800_cpu), MM_HOT)); memset(c, 0, sizeof *c); c->ns = m_ns; c->ctx = this; if (m_iram) { m_ram = static_cast<u8 *>(mm_alloc(128, MM_HOT)); memset(m_ram, 0, 128); }
	if (address_space *s = m_space[AS_PROGRAM]) { s->m_rd = c->rd; s->m_wr = c->wr; }
	c->read = [](void *x, uint16_t a) -> uint8_t { m6800_cpu_device *d = static_cast<m6800_cpu_device *>(x); return a < 128 && d->m_ram ? d->m_ram[a] : d->m_space[AS_PROGRAM]->slow_r(a); }; c->write = [](void *x, uint16_t a, uint8_t v) { m6800_cpu_device *d = static_cast<m6800_cpu_device *>(x); if (a < 128 && d->m_ram) d->m_ram[a] = v; else d->m_space[AS_PROGRAM]->slow_w(a, v); };
	c->ack = [](void *x) { m6800_cpu_device *d = static_cast<m6800_cpu_device *>(x); if (d->m_hold) { d->m_hold = 0; d->c->irq_line(0); } };
}
void m6800_cpu_device::device_reset() { c->reset(); } void MM_HOTF(m6800_cpu_device::run)(int n) { c->run(n); } int m6800_cpu_device::left() { return c->icount > 0 ? c->icount : 0; } void m6800_cpu_device::eat(int n) { c->icount -= n; } u32 m6800_cpu_device::pc() { return c->pc; }
void m6800_cpu_device::input(int l, int st) { if (l == INPUT_LINE_NMI) c->nmi_line(st != CLEAR_LINE); else { m_hold = st == HOLD_LINE; c->irq_line(st != CLEAR_LINE); } }

/* --- 6801, 6803, 63701 --- */
DEFINE_DEVICE_TYPE(HD63701V0, hd63701v0_cpu_device, "hd63701v0", "") DEFINE_DEVICE_TYPE(M6803, m6801_cpu_device, "m6803", "") DEFINE_DEVICE_TYPE(M6801, m6801_cpu_device, "m6801", "") CPU_CTOR(m6801_cpu_device, M6803, "")
void m6801_cpu_device::bind_spaces()
{
	c = new (mm_alloc(sizeof(hd63701_cpu), MM_HOT)) hd63701_cpu; c->ctx = this; for (int i = 0; i < 256; i++) { c->rd[i] = nullptr; c->wr[i] = nullptr; } c->rom = nullptr; if (m_internal) { memory_region *r = m_owner->memregion(basetag()); if (r) c->rom = r->base(); else mm_fatal("no ROM for", tag()); }
	if (address_space *s = m_space[AS_PROGRAM]) { s->m_rd = c->rd; s->m_wr = c->wr; }
	c->read = [](void *x, uint16_t a) -> uint8_t { return static_cast<m6801_cpu_device *>(x)->m_space[AS_PROGRAM]->slow_r(a); }; c->write = [](void *x, uint16_t a, uint8_t d) { static_cast<m6801_cpu_device *>(x)->m_space[AS_PROGRAM]->slow_w(a, d); };
	c->port_w = [](void *x, int p, uint8_t d) { static_cast<m6801_cpu_device *>(x)->m_out[p - 1](0, d); }; c->port_r = [](void *x, int p) -> uint8_t { return u8(static_cast<m6801_cpu_device *>(x)->m_in[p - 1].read(0, 0xff)); };
}
void m6801_cpu_device::device_start() { cpu_device::device_start(); m_in.resolve_all(); m_out.resolve_all(); c->start(); } void m6801_cpu_device::device_reset() { c->reset(); } void m6801_cpu_device::run(int n) { c->run(n); }
void m6801_cpu_device::input(int l, int st) { if (l == M6801_IS3_LINE) { c->is3_pulse(); return; } if (l == M6801_IRQ_LINE) c->irq_hold = st == HOLD_LINE; c->set_input(l, st != CLEAR_LINE); } int m6801_cpu_device::left() { return c->m_icount > 0 ? c->m_icount : 0; } void m6801_cpu_device::eat(int n) { c->m_icount -= n; } u32 m6801_cpu_device::pc() { return c->pc(); }

DEFINE_DEVICE_TYPE(M6801U4, m6801u4_cpu_device, "m6801u4", "") m6801u4_cpu_device::m6801u4_cpu_device(const machine_config &mc, const char *tag, device_t *o, u32 clk) : m6801_cpu_device(mc, tag, o, clk) { m_internal = true; }
void m6801u4_cpu_device::bind_spaces()
{
	m6801_cpu_device::bind_spaces(); c->u4 = true;
	c->read = [](void *x, uint16_t a) -> uint8_t { m6801u4_cpu_device *d = static_cast<m6801u4_cpu_device *>(x); if (a >= 0x40 && a < 0x80) return d->m_ram2[a - 0x40]; address_space *s = d->m_space[AS_PROGRAM]; return s ? s->slow_r(a) : 0xff; };
	c->write = [](void *x, uint16_t a, uint8_t v) { m6801u4_cpu_device *d = static_cast<m6801u4_cpu_device *>(x); if (a >= 0x40 && a < 0x80) d->m_ram2[a - 0x40] = v; else if (address_space *s = d->m_space[AS_PROGRAM]) s->slow_w(a, v); };
}
/* --- 8042 --- */
#include "upi41.h"
#define UPI(N) DEFINE_DEVICE_TYPE(N, upi41_cpu_device, #N, "")
UPI(I8742) UPI(I8042) UPI(I8041A) UPI(I8041AH) UPI(I8042AH) UPI(I8742AH) CPU_CTOR(upi41_cpu_device, I8742, "")
void upi41_cpu_device::bind_spaces()
{
	c = static_cast<upi41_cpu *>(mm_alloc(sizeof(upi41_cpu), MM_HOT)); c->ctx = this;
	c->port_r = [](void *x, int p) -> uint8_t { return u8(static_cast<upi41_cpu_device *>(x)->m_p[p - 1].read(0, 0xff)); }; c->port_w = [](void *x, int p, uint8_t d) { devcb &o = static_cast<upi41_cpu_device *>(x)->m_p[p + 1]; if (!o.isnull()) o.write(0, d, 0xff); };
	c->test = [](void *x, int n) -> int { return static_cast<upi41_cpu_device *>(x)->m_p[4 + n].read(0) & 1; };
}
void upi41_cpu_device::device_start() { cpu_device::device_start(); m_p.resolve_all(); memory_region *r = m_owner->memregion(basetag()); if (!r) { mm_fatal("no ROM for", tag()); return; } c->init(r->base(), int(r->bytes()), 256); }
void upi41_cpu_device::device_reset() { c->reset(); } void MM_HOTF(upi41_cpu_device::run)(int n) { c->run(n); } int upi41_cpu_device::left() { return c->icount > 0 ? c->icount : 0; } void upi41_cpu_device::eat(int n) { c->icount -= n; } u32 upi41_cpu_device::pc() { return c->pc; }
u8 upi41_cpu_device::p1_r(offs_t) { return c->p1; } u8 upi41_cpu_device::p2_r(offs_t) { return c->p2; }
u8 upi41_cpu_device::upi41_master_r(offs_t a) { return c->master_r(int(a & 1)); } void upi41_cpu_device::upi41_master_w(offs_t a, u8 d) { c->master_w(int(a & 1), d); }
DEFINE_DEVICE_TYPE(HD63701Y0, hd63701y0_cpu_device, "hd63701y0", "") hd63701y0_cpu_device::hd63701y0_cpu_device(const machine_config &mc, const char *tag, device_t *o, u32 clk) : m6801_cpu_device(mc, tag, o, clk) {}
void hd63701y0_cpu_device::bind_spaces()
{
	m6801_cpu_device::bind_spaces(); memset(m_ram2, 0, sizeof m_ram2); memory_region *r = m_owner->memregion(basetag()); if (!r || r->bytes() < 0x4000) { mm_fatal("no ROM for", tag()); return; } c->rom = r->base() + 0x3000;
	c->read = [](void *x, uint16_t a) -> uint8_t { return static_cast<hd63701y0_cpu_device *>(x)->yr(a); }; c->write = [](void *x, uint16_t a, uint8_t d) { static_cast<hd63701y0_cpu_device *>(x)->yw(a, d); };
}
void hd63701y0_cpu_device::device_start() { m6801_cpu_device::device_start(); m_y.resolve_all(); memory_region *r = m_owner->memregion(basetag()); for (int i = 0xc0; i < 0xf0; i++) c->rd[i] = r->base() + ((i - 0xc0) << 8); }
u8 hd63701y0_cpu_device::yr(u16 a)
{
	if (a >= 0x40 && a < 0x140) return m_ram2[a - 0x40]; if (a >= 0x100 || a < 0x15) return m_space[AS_PROGRAM]->slow_r(a);
	switch (a) { case 0x15: return u8((m_yd[0] & m_ydd[0]) | (m_y[0].read(0, 0xff) & ~m_ydd[0])); case 0x17: return u8((m_yd[1] & m_ydd[1]) | (m_y[1].read(0, 0xff) & ~m_ydd[1])); case 0x18: return m_yd[2]; case 0x21: return m_csr; default: return 0xff; }
}
void hd63701y0_cpu_device::yw(u16 a, u8 d)
{
	if (a >= 0x40 && a < 0x140) { m_ram2[a - 0x40] = d; return; } if (a >= 0x100 || a < 0x15) { m_space[AS_PROGRAM]->slow_w(a, d); return; }
	switch (a) { case 0x15: m_yd[0] = d; m_y[2](0, u8(d & m_ydd[0])); break; case 0x20: m_ydd[0] = d; m_y[2](0, u8(m_yd[0] & d)); break; case 0x17: m_yd[1] = d; m_y[3](0, u8(d & m_ydd[1])); break; case 0x16: m_ydd[1] = d; break; case 0x18: m_yd[2] = d; m_y[4](0, u8(d & 0x1f)); break; case 0x21: m_csr = d; break; }
}

/* --- 6805 --- */
#include "m6805.h"
#undef MM_6805
#define MM_6805(cls, N, kind) DEFINE_DEVICE_TYPE(N, cls, #N, "") cls::cls(const machine_config &mc, const char *tag, device_t *o, u32 clk) : m6805_hmos_device(mc, N, tag, o, clk, kind) {}
MM_6805(m68705p3_device, M68705P3, 3) MM_6805(m68705p5_device, M68705P5, 3) MM_6805(m68705u3_device, M68705U3, 2) MM_6805(m68705r3_device, M68705R3, 6) MM_6805(m6805p2_device, M6805P2, 1) MM_6805(m6805u2_device, M6805U2, 0) MM_6805(m6805r2_device, M6805R2, 4) MM_6805(m6805u3_device, M6805U3, 0) MM_6805(m6805r3_device, M6805R3, 4)
void m6805_hmos_device::device_start()
{
	cpu_device::device_start(); m_in.resolve_all(); m_out.resolve_all(); m_an.resolve_all(); memory_region *r = m_owner->memregion(basetag()); if (!r) { mm_fatal("no ROM for", tag()); return; }
	c = static_cast<m6805_cpu *>(mm_alloc(sizeof(m6805_cpu), MM_HOT)); const bool small = m_part & 1; const u32 mo = small ? 0x784 : 0xf38; u8 mor = (m_part & 2) && r->bytes() > mo ? r->base()[mo] : 0; if (!(m_part & 2)) mor = u8(0x40 | (m_div < 0 ? 7 : m_div) | (m_ext ? 0x30 : 0x10));
	c->init(r->base(), int(r->bytes()), small, m_part & 2, mor); c->analog = m_part & 4; c->ctx = this;
	c->port_r = [](void *x, int p, uint8_t m) -> uint8_t { m6805_hmos_device *d = static_cast<m6805_hmos_device *>(x); return d->m_in[p].isnull() ? d->m_set[p] : u8(d->m_in[p].read(0, m)); };
	c->port_w = [](void *x, int p, uint8_t v, uint8_t m) { if (p < 3 && !static_cast<m6805_hmos_device *>(x)->m_out[p].isnull()) static_cast<m6805_hmos_device *>(x)->m_out[p].write(0, v, m); };
	c->an_r = [](void *x, int n) -> uint8_t { return u8(static_cast<m6805_hmos_device *>(x)->m_an[n].read(0)); };
}
void m6805_hmos_device::device_reset() { c->reset(); } void MM_HOTF(m6805_hmos_device::run)(int n) { c->run(n); if (m_hold && !(c->pend & 1)) { m_hold = false; c->set_line(0, false); } }
void m6805_hmos_device::input(int l, int st) { if (l == 0) { m_hold = st == HOLD_LINE; c->set_line(0, st != CLEAR_LINE); } } int m6805_hmos_device::left() { return c->icount > 0 ? c->icount : 0; } void m6805_hmos_device::eat(int n) { c->icount -= n; } u32 m6805_hmos_device::pc() { return c->pc; }
void m6805_hmos_device::timer_w(int s) { c->timer_pin(s); }
