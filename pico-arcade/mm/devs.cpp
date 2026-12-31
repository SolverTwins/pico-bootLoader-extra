/* The other devices: latches, timers, and the sound chips' registers. */
#include "emu.h"
#include "synth.h"
extern "C" {
#include "upd7759.h"
}
#include "mm_internal.h"
#define DEV(N, C, s) DEFINE_DEVICE_TYPE(N, C, s, "")
#define PLAIN(C, N) C::C(const machine_config &mc, const char *tag, device_t *o, u32 clk) : device_t(mc, N, tag, o, clk) {}
DEV(GENERIC_LATCH_8, generic_latch_8_device, "latch") generic_latch_8_device::generic_latch_8_device(const machine_config &mc, const char *tag, device_t *o, u32 clk) : device_t(mc, GENERIC_LATCH_8, tag, o, clk), m_pend(*this) {}
DEV(LS259, addressable_latch_device, "ls259") addressable_latch_device::addressable_latch_device(const machine_config &mc, const char *tag, device_t *o, u32 clk) : device_t(mc, LS259, tag, o, clk), m_q(*this), m_par(*this) {}
DEV(LS157, ls157_device, "ls157") ls157_device::ls157_device(const machine_config &mc, const char *tag, device_t *o, u32 clk) : device_t(mc, LS157, tag, o, clk), m_a(*this), m_b(*this), m_o(*this) {}
DEV(INPUT_MERGER_ANY_HIGH, input_merger_device, "merger") input_merger_device::input_merger_device(const machine_config &mc, const char *tag, device_t *o, u32 clk) : device_t(mc, INPUT_MERGER_ANY_HIGH, tag, o, clk), m_o(*this) {}
DEFINE_DEVICE_TYPE(INPUT_MERGER_ALL_HIGH, input_merger_all_device, "input_merger_all_high", "") input_merger_all_device::input_merger_all_device(const machine_config &mc, const char *tag, device_t *o, u32 clk) : input_merger_device(mc, tag, o, clk) { m_all = true; m_used = 3; }
DEV(WATCHDOG_TIMER, watchdog_timer_device, "watchdog") PLAIN(watchdog_timer_device, WATCHDOG_TIMER) watchdog_timer_device *watchdog_timer_device::s_dog;
DEV(TIMER, timer_device, "timer") PLAIN(timer_device, TIMER)
void timer_device::device_start()
{
	m_t = new emu_timer; mm_set(m_t->m_fn, &timer_device::tick); m_t->m_fn.obj = this; m_t->m_next = g_machine->m_timers; g_machine->m_timers = m_t;
	if (m_period) m_t->adjust(attotime(m_period), 0, attotime(m_period));
	if (m_scan) { m_nexts = mm_scantimers; mm_scantimers = this; }
}
void MM_HOTF(timer_device::line)(int l) { if (l < m_first) return; if (m_incr ? (l - m_first) % m_incr == 0 : l == m_first) tick(l); }
DEV(SPEAKER, speaker_device, "speaker") speaker_device::speaker_device(const machine_config &mc, const char *tag, device_t *o, u32 clk) : device_t(mc, SPEAKER, tag, o, clk) { m_isspk = true; }
DEV(FILTER_RC, pass_device, "filter_rc") DEV(FILTER_VOLUME, pass_device, "filter_volume") DEV(DISCRETE, pass_device, "discrete") DEV(FILTER_BIQUAD, pass_device, "biquad") pass_device::pass_device(const machine_config &mc, const char *tag, device_t *o, u32 clk) : device_t(mc, FILTER_RC, tag, o, clk) { m_ispass = true; }
#define SND(C, N, s, kind, outs) DEV(N, C, s) C::C(const machine_config &mc, const char *tag, device_t *o, u32 clk) : snd_device(mc, N, tag, o, clk, kind, outs) {}
SND(k007232_device, K007232, "k007232", SYN_K007232, 2) SND(k053260_device, K053260, "k053260", SYN_K053260, 2) SND(k051649_device, K051649, "k051649", SYN_SCC, 1)
/* a second chip that nobody hears, to know when it is busy */
struct upd7759_t_ { upd7759_t u; };
void upd7759_device::device_start() { memory_region *r = memregion(""); if (!r) { mm_fatal("no samples for", tag()); return; } m_rom = r->base(); m_len = r->bytes(); m_sim = static_cast<upd7759_t_ *>(mm_alloc(sizeof(upd7759_t_), MM_HOT)); upd7759_init(&m_sim->u, m_rom, std::min<u32>(m_len, 0x20000), m_clock, 8000); add_chip(m_rom, std::min<u32>(m_len, 0x20000)); if (m_len > 0x20000) syn_rom(m_id, m_rom, m_len); }
void upd7759_device::device_reset() { snd_device::device_reset(); if (m_sim) upd7759_reset(&m_sim->u); m_at = machine().time().ps; }
int upd7759_device::sim(int reg, u8 d)
{
	const s64 now = machine().time().ps; s64 n = (now - m_at) / 125000000; int32_t b[32]; if (n > 8000) n = 8000; if (n < 0) n = 0; m_at = n ? m_at + n * 125000000 : m_at; if (now - m_at > 1000000000) m_at = now;
	while (n > 0 && !upd7759_busy_r(&m_sim->u)) { const int k = n > 32 ? 32 : int(n); for (int i = 0; i < k; i++) b[i] = 0; upd7759_render(&m_sim->u, b, k); n -= k; }
	switch (reg) { case 0: upd7759_port_w(&m_sim->u, d); break; case 1: upd7759_start_w(&m_sim->u, d); break; case 2: upd7759_reset_w(&m_sim->u, d); break; case 3: m_sim->u.rom = m_rom + ((u32(d) << 17) & (m_len - 1)); break; default: break; }
	return upd7759_busy_r(&m_sim->u);
}
void k007232_device::device_start() { m_pw.resolve(); memory_region *r = memregion(""); if (!r) { mm_fatal("no samples for", tag()); return; } add_chip(r->base(), r->bytes()); }
void k051649_device::scc_map(address_map &map) { map(0x00, 0x7f).rw(FUNC(k051649_device::k051649_waveform_r), FUNC(k051649_device::k051649_waveform_w)); map(0x80, 0x89).mirror(0x10).w(FUNC(k051649_device::k051649_frequency_w)); map(0x8a, 0x8e).mirror(0x10).w(FUNC(k051649_device::k051649_volume_w)); map(0x8f, 0x8f).mirror(0x10).w(FUNC(k051649_device::k051649_keyonoff_w)); map(0xe0, 0xe0).mirror(0x1f).rw(FUNC(k051649_device::k051649_test_r), FUNC(k051649_device::k051649_test_w)); }
void k053260_device::device_start() { m_sh1.resolve(); m_sh2.resolve(); memory_region *r = memregion(""); if (!r) { mm_fatal("no samples for", tag()); return; } m_rom = r->base(); m_len = r->bytes(); add_chip(m_rom, m_len); m_t = timer_alloc(&k053260_device::pulse, "", this); }
void k053260_device::device_reset() { snd_device::device_reset(); memset(m_r, 0, sizeof m_r); m_key = 0; for (s64 &u : m_until) u = 0; arm(); }
void k053260_device::pulse(s32) { m_sh1(1); m_sh1(0); m_sh2(1); m_sh2(0); }
void k053260_device::arm() { const u64 now = machine().time().as_ticks(m_clock) + 5; const u64 at = (now + 47) / 64 * 64 + 16; m_t->adjust(attotime::from_ticks(at, m_clock) - machine().time()); }
u8 k053260_device::read(offs_t o)
{
	o &= 63; if (o < 2) return m_port[o];
	if (o == 0x29) { u8 r = 0; const s64 now = machine().time().ps; for (int i = 0; i < 4; i++) if (((m_key >> i) & 1) && (((m_r[0x2a] >> i) & 1) || now < m_until[i])) r |= 1 << i; return r; }
	if (o == 0x2e && (m_r[0x2f] & 1)) { const u32 a = u32(m_r[12] | (m_r[13] << 8) | ((m_r[14] & 31) << 16)) + m_pos0; m_pos0 = (m_pos0 + 1) & 0xffff; return a < m_len ? m_rom[a] : 0; }
	return 0;
}
void k053260_device::write(offs_t o, u8 d)
{
	o &= 63; if (o == 2 || o == 3) { m_port[o] = d; return; }
	m_r[o] = d; put(o, d);
	if (o == 0x28) { const u8 up = d & u8(~m_key); m_key = d & 15; for (int i = 0; i < 4; i++) { const u8 *r = &m_r[8 + i * 8]; if ((up >> i) & 1) { const u32 n = u32(r[2] | (r[3] << 8)) + 1, p = 0x1000 - u32(r[0] | ((r[1] & 15) << 8)); m_until[i] = machine().time().ps + s64(double(n * (((m_r[0x2a] >> (i | 4)) & 1) ? 2 : 1)) * p * 1e12 / m_clock); if (!i) m_pos0 = 0; } } }
}
DEV(SAMPLES, samples_device, "samples") samples_device::samples_device(const machine_config &mc, const char *tag, device_t *o, u32 clk) : snd_device(mc, SAMPLES, tag, o, clk, SYN_PCM, 1) {}
void samples_device::device_start() { if (!m_f) return; (m_owner->*m_f)(); add_chip(); }
void samples_device::start_raw(int c, const s16 *p, u32 n, u32 rate, bool loop)
{ if (m_id < 0 || !p || !n) return; c &= 3; m_slot = u8((m_slot + 1) & 15); syn_pcm_slot(m_slot, p, n, rate, loop); m_until[c] = loop ? INT64_MAX : machine().time().ps + s64(n) * 1000000000000 / rate; put(u32(c), m_slot); }

/* --- the way from a chip's output to the speakers --- */
static void walk(device_t *d, int out, float g, float &l, float &r, int depth)
{
	for (device_t::route *w = d->m_routes; w; w = w->next)
	{
		if (w->output != ALL_OUTPUTS && w->output != out) continue;
		if (w->dev) { if (depth < 6) walk(w->dev, w->in, g * w->gain, l, r, depth + 1); continue; }
		device_t *t = w->base->subdevice(w->target); if (!t) t = d->owner() ? d->owner()->subdevice(w->target) : nullptr;
		if (!t) { mm_fatal("no speaker", w->target); return; }
		if (speaker_device *s = t->m_isspk ? static_cast<speaker_device *>(t) : nullptr) { l += g * w->gain * s->l; r += g * w->gain * s->r; }
		else if (depth < 6) walk(t, 0, g * w->gain * (t->m_ispass ? static_cast<pass_device *>(t)->m_gain : 1), l, r, depth + 1);
	}
}
void snd_device::add_chip(const u8 *rom, u32 len, int opt)
{ float l[8] = {}, r[8] = {}; for (int i = 0; i < m_outs && i < 8; i++) walk(this, i, 1, l[i], r[i], 0); m_id = syn_add(m_kind, m_clock, l, r, rom, len, opt); }
void snd_device::device_start() { add_chip(nullptr, 0, m_opt); }
void snd_device::set_output_gain(int, float) {}
void MM_HOTF(snd_device::put)(u32 reg, u32 data) { syn_put(m_id, reg, data); }
void snd_device::device_reset() {}

/* --- the Yamaha chips' timers --- */
void ym_device::device_start()
{
	snd_device::device_start(); m_irq.resolve();
	for (int i = 0; i < 2; i++) { emu_timer *t = new emu_timer; mm_set(t->m_fn, &ym_device::tick); t->m_fn.obj = this; t->m_param = i; t->m_next = g_machine->m_timers; g_machine->m_timers = t; m_t[i] = t; }
}
void ym_device::device_reset() { m_status = m_enable = 0; m_run[0] = m_run[1] = false; for (emu_timer *t : m_t) if (t) t->adjust(attotime::never, t->m_param); memset(m_reg, 0, sizeof m_reg); if (m_line) { m_line = false; m_irq(0); } }
void MM_HOTF(ym_device::upd)() { const bool l = (m_status & m_enable) != 0; if (l != m_line) { m_line = l; m_irq(l ? 1 : 0); } }
void MM_HOTF(ym_device::tick)(s32 n) { if (!m_run[n]) return; if (m_kind != SYN_OPL || true) m_status |= u8(1 << n); m_t[n]->adjust(attotime(period(n)), n); upd(); }
void ym_device::run_timer(int n, bool on) { if (on == m_run[n]) return; m_run[n] = on; m_t[n]->adjust(on ? attotime(period(n)) : attotime::never, n); }

DEV(YM2610, ym2610_device, "ym2610") DEV(YM2610B, ym2610b_device, "ym2610b")
ym2610_device::ym2610_device(const machine_config &mc, device_type t, const char *tag, device_t *o, u32 clk, int b) : ym_device(mc, t, tag, o, clk, SYN_OPNB, 3), m_b(b) {}
ym2610_device::ym2610_device(const machine_config &mc, const char *tag, device_t *o, u32 clk) : ym2610_device(mc, YM2610, tag, o, clk, 0) {}
ym2610b_device::ym2610b_device(const machine_config &mc, const char *tag, device_t *o, u32 clk) : ym2610_device(mc, YM2610B, tag, o, clk, 1) {}
void ym2610_device::device_start()
{
	m_opt = m_b; ym_device::device_start(); char t[64]; snprintf(t, sizeof t, "%s:adpcma", basetag()); memory_region *a = m_owner->memregion(t); snprintf(t, sizeof t, "%s:adpcmb", basetag()); memory_region *b = m_owner->memregion(t);
	if (a) syn_rom(m_id, a->base(), a->bytes()); if (!b) b = a; if (b) syn_rom2(m_id, b->base(), b->bytes());
}
void ym2610_device::device_reset() { ym_device::device_reset(); memset(m_hi, 0, sizeof m_hi); m_eos = 0; m_up = false; m_fmask = 0xbf; for (s64 &e : m_end) e = 0; }
s64 ym2610_device::period(int n) { const u32 c = n ? 2304u * (256 - m_reg[0x26]) : 144u * (1024 - ((u32(m_reg[0x24]) << 2) | (m_reg[0x25] & 3))); return s64(double(c) * 1e12 / m_clock); }
u8 ym2610_device::status_hi() { const s64 now = g_machine->time().ps; for (int i = 0; i < 7; i++) if (m_end[i] && now >= m_end[i]) { m_end[i] = 0; m_eos |= u8(i == 6 ? 0x80 : 1 << i); } return m_eos & m_fmask; }
u8 ym2610_device::read(offs_t o) { switch (o & 3) { case 0: return m_status & 3; case 1: return m_up ? 0 : m_addr < 14 ? m_reg[m_addr] : m_addr < 16 || m_addr == 0xff ? (m_addr == 0xff ? 1 : 0xff) : 0; case 2: return status_hi(); default: return 0; } }
void MM_HOTF(ym2610_device::write)(offs_t o, u8 d)
{
	o &= 3; if (!(o & 1)) { m_addr = d; m_up = o == 2; return; } if ((o == 3) != m_up) return;
	const s64 now = g_machine->time().ps;
	if (!m_up)
	{
		m_reg[m_addr] = d;
		switch (m_addr)
		{
		case 0x10: m_end[6] = 0; if ((d & 0x80) && !(d & 0x11)) { const double r = double(m_reg[0x19] | (m_reg[0x1a] << 8)) / 65536 * m_clock / 144; const int n = (m_reg[0x14] | (m_reg[0x15] << 8)) + 1 - (m_reg[0x12] | (m_reg[0x13] << 8)); if (r > 0 && n > 0) m_end[6] = now + s64(n * 512 / r * 1e12); } break;
		case 0x1c: status_hi(); m_fmask = u8(~d & 0xbf); m_eos &= u8(~d); return;
		case 0x24: case 0x25: case 0x26: return;
		case 0x27: run_timer(0, d & 1); run_timer(1, d & 2); m_enable = (d >> 2) & 3; if (d & 0x10) m_status &= ~1; if (d & 0x20) m_status &= ~2; upd(); break;
		}
		put(m_addr, d); return;
	}
	if (m_addr < 0x30)
	{
		m_hi[m_addr] = d; if (!m_addr) for (int i = 0; i < 6; i++) if ((d >> i) & 1) { m_end[i] = 0; if (!(d & 0x80)) { const int n = (m_hi[0x20 + i] | (m_hi[0x28 + i] << 8)) + 1 - (m_hi[0x10 + i] | (m_hi[0x18 + i] << 8)); if (n > 0) m_end[i] = now + s64(n * 512.0 * 432 / m_clock * 1e12); } }
	}
	put(0x100 | m_addr, d);
}

DEV(YM2203, ym2203_device, "ym2203") ym2203_device::ym2203_device(const machine_config &mc, const char *tag, device_t *o, u32 clk) : ym_device(mc, YM2203, tag, o, clk, SYN_OPN, 4) {}
void ym2203_device::device_start() { ym_device::device_start(); m_ar.resolve(); m_br.resolve(); m_aw.resolve(); m_bw.resolve(); }
s64 ym2203_device::period(int n) { const u32 c = n ? 1152u * (256 - m_reg[0x26]) : 72u * (1024 - ((u32(m_reg[0x24]) << 2) | (m_reg[0x25] & 3))); return s64(double(c * u32(m_pre)) / 6.0 * 1e12 / m_clock); }
void ym2203_device::address_w(u8 d) { m_addr = d; if (d >= 0x2d && d <= 0x2f) { put(d, 0); m_pre = d == 0x2d ? 6 : d == 0x2e ? 3 : 2; } }
void MM_HOTF(ym2203_device::data_w)(u8 d)
{
	m_reg[m_addr] = d;
	switch (m_addr)
	{
	case 0x0e: m_aw(0, d); return; case 0x0f: m_bw(0, d); return; case 0x24: case 0x25: case 0x26: return;
	case 0x27: run_timer(0, d & 1); run_timer(1, d & 2); m_enable = (d >> 2) & 3; if (d & 0x10) m_status &= ~1; if (d & 0x20) m_status &= ~2; upd(); break;
	}
	put(m_addr, d);
}
u8 ym2203_device::data_r() { if (m_addr == 0x0e) return m_ar.isnull() ? 0xff : u8(m_ar.read()); if (m_addr == 0x0f) return m_br.isnull() ? 0xff : u8(m_br.read()); return m_addr < 16 ? m_reg[m_addr] : 0; }

DEV(YM2151, ym2151_device, "ym2151") ym2151_device::ym2151_device(const machine_config &mc, const char *tag, device_t *o, u32 clk) : ym_device(mc, YM2151, tag, o, clk, SYN_OPM, 2) {}
s64 ym2151_device::period(int n) { const u32 c = n ? 1024u * (256 - m_reg[0x12]) : 64u * (1024 - ((u32(m_reg[0x10]) << 2) | (m_reg[0x11] & 3))); return s64(double(c) * 1e12 / m_clock); }
void MM_HOTF(ym2151_device::data_w)(u8 d)
{
	m_reg[m_addr] = d; if (m_addr >= 0x10 && m_addr <= 0x12) return;
	if (m_addr == 0x14) { run_timer(0, d & 1); run_timer(1, d & 2); m_enable = (d >> 2) & 3; if (d & 0x10) m_status &= ~1; if (d & 0x20) m_status &= ~2; upd(); return; }
	if (m_addr == 0x1b) m_pw(0, d >> 6);
	put(m_addr, d);
}
DEV(YM3526, ym3526_device, "ym3526") DEV(YM3812, ym3812_device, "ym3812")
ym3526_device::ym3526_device(const machine_config &mc, device_type t, const char *tag, device_t *o, u32 clk) : ym_device(mc, t, tag, o, clk, SYN_OPL, 1) {}
ym3526_device::ym3526_device(const machine_config &mc, const char *tag, device_t *o, u32 clk) : ym3526_device(mc, YM3526, tag, o, clk) {}
ym3812_device::ym3812_device(const machine_config &mc, const char *tag, device_t *o, u32 clk) : ym3526_device(mc, YM3812, tag, o, clk) {}
s64 ym3526_device::period(int n) { return s64(double((n ? 1152u : 288u) * (256u - m_reg[2 + n])) * 1e12 / m_clock); }
void MM_HOTF(ym3526_device::data_w)(u8 d)
{
	m_reg[m_addr] = d;
	if (m_addr == 2 || m_addr == 3) return;
	if (m_addr == 4) { if (d & 0x80) { m_status = 0; upd(); return; } m_enable = u8((d & 0x40 ? 0 : 1) | (d & 0x20 ? 0 : 2)); m_status &= m_enable; run_timer(0, d & 1); run_timer(1, d & 2); upd(); return; }
	put(m_addr, d);
}
/* --- Y8950 --- */
DEV(SNKWAVE, snkwave_device, "snkwave") PLAIN(snkwave_device, SNKWAVE)
DEV(Y8950, y8950_device, "y8950") y8950_device::y8950_device(const machine_config &mc, const char *tag, device_t *o, u32 clk) : ym3526_device(mc, Y8950, tag, o, clk) {}
void y8950_device::device_start()
{
	m_opt = 1; ym3526_device::device_start(); memory_region *r = memregion(""); if (r) syn_rom(m_id, r->base(), r->bytes()); m_k.resolve_all(); m_end = timer_alloc(&y8950_device::ended, "", this);
}
void y8950_device::device_reset() { ym3526_device::device_reset(); m_ad = 0x08; m_mask = 0; }
void y8950_device::irq() { const bool l = ((m_status & m_enable & 3) || (m_ad & 0x18 & ~m_mask)); if (l != m_line) { m_line = l; m_irq(l ? 1 : 0); } }
void y8950_device::ended(s32) { m_ad = u8((m_ad & ~1) | 0x10); irq(); }
u8 y8950_device::status_r() { const u8 t = u8(((m_status & 1) ? 0x40 : 0) | ((m_status & 2) ? 0x20 : 0) | (m_ad & 0x19)); return u8(t | (m_line ? 0x80 : 0)); }
void MM_HOTF(y8950_device::data_w)(u8 d)
{
	const u8 a = m_addr;
	if (a == 4) { ym3526_device::data_w(d); if (d & 0x80) m_ad &= ~0x18; else m_mask = d & 0x18; irq(); return; }
	if (a < 7 || a > 0x1a) { if (a != 6) ym3526_device::data_w(d); return; }
	m_reg[a] = d; put(0x100 + a, d);
	if (a == 7)
	{
		if ((d & 0xa0) == 0xa0 && !(d & 0x41))
		{
			const int sh = (m_reg[8] & 3) ? 5 : 2; const u32 s = u32(m_reg[9] | (m_reg[10] << 8)) << sh, e = u32((m_reg[11] | (m_reg[12] << 8)) + 1) << sh, dn = m_reg[0x10] | (m_reg[0x11] << 8);
			m_ad = 0x09; m_end->adjust(dn && e > s && !(d & 0x10) ? attotime(s64(double(e - s) * 2.0 * 65536.0 / dn * 72.0 / m_clock * 1e12)) : attotime::never);
		}
		else { m_end->adjust(attotime::never); m_ad = (d & 1) ? 0x08 : m_ad & ~0x11; }
		irq();
	}
}
/* --- YM2413 --- */
DEV(YM2413, ym2413_device, "ym2413") ym2413_device::ym2413_device(const machine_config &mc, const char *tag, device_t *o, u32 clk) : ym3526_device(mc, YM2413, tag, o, clk) {}
static const u8 s_opll[19][8] = { /* David Viens, Hubert Lamontagne: from ymfm */
	{}, {0x71, 0x61, 0x1E, 0x17, 0xEF, 0x7F, 0x00, 0x17}, {0x13, 0x41, 0x1A, 0x0D, 0xF8, 0xF7, 0x23, 0x13}, {0x13, 0x01, 0x99, 0x00, 0xF2, 0xC4, 0x11, 0x23}, {0x31, 0x61, 0x0E, 0x07, 0x98, 0x64, 0x70, 0x27},
	{0x22, 0x21, 0x1E, 0x06, 0xBF, 0x76, 0x00, 0x28}, {0x31, 0x22, 0x16, 0x05, 0xE0, 0x71, 0x0F, 0x18}, {0x21, 0x61, 0x1D, 0x07, 0x82, 0x8F, 0x10, 0x07}, {0x23, 0x21, 0x2D, 0x14, 0xFF, 0x7F, 0x00, 0x07},
	{0x41, 0x61, 0x1B, 0x06, 0x64, 0x65, 0x10, 0x17}, {0x61, 0x61, 0x0B, 0x18, 0x85, 0xFF, 0x81, 0x07}, {0x13, 0x01, 0x83, 0x11, 0xFA, 0xE4, 0x10, 0x04}, {0x17, 0x81, 0x23, 0x07, 0xF8, 0xF8, 0x22, 0x12},
	{0x61, 0x50, 0x0C, 0x05, 0xF2, 0xF5, 0x29, 0x42}, {0x01, 0x01, 0x54, 0x03, 0xC3, 0x92, 0x03, 0x02}, {0x41, 0x41, 0x89, 0x03, 0xF1, 0xE5, 0x11, 0x13}, {0x01, 0x01, 0x18, 0x0F, 0xDF, 0xF8, 0x6A, 0x6D},
	{0x01, 0x01, 0x00, 0x00, 0xC8, 0xD8, 0xA7, 0x48}, {0x05, 0x01, 0x00, 0x00, 0xF8, 0xAA, 0x59, 0x55}};
static const u8 s_opm[9] = {0, 1, 2, 8, 9, 10, 16, 17, 18};
const u8 *ym2413_device::patch(int ch) const { const int i = m_ri[ch]; return i ? s_opll[i] : r; }
void ym2413_device::device_reset() { ym3526_device::device_reset(); memset(r, 0, sizeof r); memset(m_ri, 0, sizeof m_ri); put(1, 0x20); for (int i = 0; i < 9; i++) inst(i); }
void MM_HOTF(ym2413_device::inst)(int ch)
{
	const u8 *p = patch(ch); const int m = s_opm[ch], c = m + 3; const u8 v = r[0x30 + ch] & 15, tl = ch == 7 && (r[14] & 0x20) ? u8((r[0x37] >> 4) << 2) : ch == 8 && (r[14] & 0x20) ? u8((r[0x38] >> 4) << 2) : u8(p[2] & 0x3f);
	put(0x20 + m, p[0]); put(0x20 + c, p[1]); put(0x40 + m, u8((p[2] & 0xc0) | tl)); put(0x40 + c, u8((p[3] & 0xc0) | (v << 2))); put(0x60 + m, p[4]); put(0x60 + c, p[5]); put(0x80 + m, p[6]); put(0x80 + c, p[7]);
	put(0xe0 + m, (p[3] >> 3) & 1); put(0xe0 + c, (p[3] >> 4) & 1); put(0xc0 + ch, u8((p[3] & 7) << 1)); key(ch);
}
void MM_HOTF(ym2413_device::key)(int ch)
{
	const u8 *p = patch(ch); const u8 h = r[0x20 + ch]; const u32 f = u32(((h & 1) << 8) | r[0x10 + ch]) << 1; const bool on = h & 0x10; const int c = s_opm[ch] + 3;
	put(0x80 + c, u8((p[7] & 0xf0) | (on ? p[7] & 15 : (h & 0x20) ? 5 : (p[1] & 0x20) ? p[7] & 15 : 7))); put(0xa0 + ch, u8(f)); put(0xb0 + ch, u8((on ? 0x20 : 0) | ((h >> 1 & 7) << 2) | (f >> 8)));
}
void ym2413_device::drums(u8 d)
{
	/* the drum channels' own instruments; bass drum and tom tom as notes */
	const bool was = r[14] & 0x20, is = d & 0x20; r[14] = d; if (was != is) for (int i = 6; i < 9; i++) { m_ri[i] = is ? u8(16 + i - 6) : u8(r[0x30 + i] >> 4); inst(i); } if (!is) return;
	for (int i = 6; i < 9; i++) { const u8 on = i == 6 ? d & 0x10 : i == 7 ? d & 0x09 : d & 0x06; const u32 f = u32(((r[0x20 + i] & 1) << 8) | r[0x10 + i]) << 1; put(0xb0 + i, u8((on ? 0x20 : 0) | ((r[0x20 + i] >> 1 & 7) << 2) | (f >> 8))); }
}
void MM_HOTF(ym2413_device::data_w)(u8 d)
{
	const u8 a = m_addr & 0x3f, o = r[a], ch = a & 15; if (a == 14) { drums(d); return; } r[a] = d;
	if (a < 8) { if (o != d) for (int i = 0; i < 9; i++) if (!m_ri[i]) inst(i); return; }
	if (a < 0x10 || ch > 8) return;
	if (a < 0x20) put(0xa0 + ch, u8((((r[0x20 + ch] & 1) << 8) | d) << 1)), put(0xb0 + ch, u8(((r[0x20 + ch] & 0x10) << 1) | ((r[0x20 + ch] >> 1 & 7) << 2) | ((((r[0x20 + ch] & 1) << 8) | d) >> 7)));
	else if (a < 0x30) key(ch);
	else { const u8 n = d >> 4; if (n != m_ri[ch] && !((r[14] & 0x20) && ch > 5)) { m_ri[ch] = n; inst(ch); } else if ((r[14] & 0x20) && ch > 5) inst(ch); else put(0x43 + s_opm[ch], u8((patch(ch)[3] & 0xc0) | ((d & 15) << 2))); }
}
/* --- the simpler chips --- */
DEV(AY8910, ay8910_device, "ay8910") DEV(YM2149, ay8910_device, "ym2149") DEV(AY8912, ay8910_device, "ay8912") ay8910_device::ay8910_device(const machine_config &mc, const char *tag, device_t *o, u32 clk) : snd_device(mc, AY8910, tag, o, clk, SYN_SSG, 3) {}
void ay8910_device::device_start() { if (m_flags & YM2149_PIN26_LOW) m_clock /= 2; m_opt = (m_flags & AY8910_SINGLE_OUTPUT) ? 0 : 1; snd_device::device_start(); m_ar.resolve(); m_br.resolve(); m_aw.resolve(); m_bw.resolve(); }
void MM_HOTF(ay8910_device::data_w)(u8 d) { m_r[m_a] = d; if (m_a == 14) { if (m_r[7] & 0x40) m_aw(0, d); } else if (m_a == 15) { if (m_r[7] & 0x80) m_bw(0, d); } else put(m_a, d); }
u8 ay8910_device::data_r() { static const u8 mk[16] = {0xff, 15, 0xff, 15, 0xff, 15, 31, 0xff, 31, 31, 31, 0xff, 0xff, 15, 0xff, 0xff}; if (m_a == 14) { return m_ar.isnull() ? 0xff : u8(m_ar.read()); } if (m_a == 15) return m_br.isnull() ? 0xff : u8(m_br.read()); return m_r[m_a] & mk[m_a]; }
DEV(SN76489, sn76489_device, "sn76489") DEV(SN76489A, sn76489a_device, "sn76489a") DEV(SN76496, sn76489a_device, "sn76496")
sn76489_device::sn76489_device(const machine_config &mc, const char *tag, device_t *o, u32 clk) : snd_device(mc, SN76489, tag, o, clk, SYN_SN, 1) {} sn76489a_device::sn76489a_device(const machine_config &mc, const char *tag, device_t *o, u32 clk) : sn76489_device(mc, tag, o, clk) { m_opt = 1; }
DEV(DAC_8BIT_R2R, dac_8bit_r2r_device, "dac") dac_8bit_r2r_device::dac_8bit_r2r_device(const machine_config &mc, const char *tag, device_t *o, u32 clk) : snd_device(mc, DAC_8BIT_R2R, tag, o, clk, SYN_DAC, 1) {}
DEV(MSM5205, msm5205_device, "msm5205") msm5205_device::msm5205_device(const machine_config &mc, const char *tag, device_t *o, u32 clk) : snd_device(mc, MSM5205, tag, o, clk, SYN_MSM, 1) {}
void msm5205_device::device_start() { snd_device::device_start(); m_vck.resolve(); m_vck2.resolve(); m_t = timer_alloc(&msm5205_device::tick, "", nullptr); retune(); }
void msm5205_device::retune() { static const u8 pre[4] = {96, 48, 64, 0}; const int p = pre[m_sel & 3]; if (p) { const s64 t = s64(1e12 * p / m_clock); m_t->adjust(attotime(t), 0, attotime(t)); } else m_t->adjust(attotime::never); }
void MM_HOTF(msm5205_device::tick)(s32) { if (!m_vck.isnull()) m_vck(1); m_vck2(1); if (m_rst) put(1, 0); else put(0, (m_sel & 4) ? m_data & 15 : (m_data & 7) << 1); m_vck2(0); }
void msm5205_device::vclk_w(int s) { if (s != m_vclk) { m_vclk = s; if (!s) { if (m_rst) put(1, 0); else put(0, (m_sel & 4) ? m_data & 15 : (m_data & 7) << 1); } } }
DEV(OKIM6295, okim6295_device, "okim6295") okim6295_device::okim6295_device(const machine_config &mc, const char *tag, device_t *o, u32 clk, int p) : snd_device(mc, OKIM6295, tag, o, clk, SYN_OKI, 1), m_pin7(p) {}
void okim6295_device::device_start() { memory_region *r = m_owner->memregion(m_romtag ? m_romtag : basetag()); if (!r) { mm_fatal("no samples", tag()); return; } m_whole = m_rom = r->base(); m_all = m_len = r->bytes(); u32 n = 0x40000; while (n > m_len) n >>= 1; m_len = n; add_chip(m_rom, n, m_pin7); }
void okim6295_device::write(u8 d)
{
	put(0, d); const s64 now = g_machine->time().ps;
	if (m_cmd >= 0) { for (int v = 0; v < 4; v++) if ((d >> (4 + v)) & 1) if (m_until[v] <= now) { const u8 *p = m_rom + ((u32(m_cmd) * 8) & (m_len - 1)); const u32 a = (u32(p[0] << 16) | u32(p[1] << 8) | p[2]) & 0x3ffff, b = (u32(p[3] << 16) | u32(p[4] << 8) | p[5]) & 0x3ffff; if (a < b) m_until[v] = now + s64(double(2 * (b - a + 1)) * (m_pin7 ? 132 : 165) * 1e12 / m_clock); } m_cmd = -1; }
	else if (d & 0x80) m_cmd = d & 0x7f; else for (int v = 0; v < 4; v++) if ((d >> (3 + v)) & 1) m_until[v] = 0;
}
u8 okim6295_device::read() { const s64 now = g_machine->time().ps; u8 r = 0xf0; for (int v = 0; v < 4; v++) if (m_until[v] > now) r |= u8(1 << v); return r; }
DEV(VLM5030, vlm5030_device, "vlm5030") vlm5030_device::vlm5030_device(const machine_config &mc, const char *tag, device_t *o, u32 clk) : snd_device(mc, VLM5030, tag, o, clk, SYN_VLM, 1) {}
void vlm5030_device::device_start() { memory_region *r = m_owner->memregion(basetag()); if (!r) { mm_fatal("no samples", tag()); return; } m_rom = r->base(); m_len = r->bytes(); add_chip(m_rom, m_len, 0); }
/* how long a phrase lasts: its frames are walked once, as the chip will */
void vlm5030_device::st(int s)
{
	if (s == m_st) return;
	m_st = s; put(2, s);
	if (!s)
	{
		u32 a = m_vcu ? m_hi + m_latch : (m_latch & 0xfe) + (((m_latch & 1)) << 8); if (m_vcu) { m_hi = 0; } else { a = (u32(m_rom[a & (m_len - 1)]) << 8) | m_rom[(a + 1) & (m_len - 1)]; }
		int frames = 0; while (frames < 2000) { const u8 c = m_rom[a & (m_len - 1)]; if (c & 1) { if (((c >> 1) & 1)) break; frames += ((c >> 2) + 1) * 2; a++; } else { a += 6; frames++; } }
		m_until = g_machine->time().ps + s64(frames) * s64(1e12 * 160 * 440 / m_clock) + s64(1e10);
	}
	else if (m_vcu) m_hi = u16(m_latch << 8);
}
int vlm5030_device::bsy() { return m_st || g_machine->time().ps < m_until; }
DEV(UPD7759, upd7759_device, "upd7759") upd7759_device::upd7759_device(const machine_config &mc, const char *tag, device_t *o, u32 clk) : snd_device(mc, UPD7759, tag, o, clk, SYN_UPD, 1) {}
DEV(NAMCO_15XX, namco_15xx_device, "namco_15xx") namco_15xx_device::namco_15xx_device(const machine_config &mc, const char *tag, device_t *o, u32 clk) : snd_device(mc, NAMCO_15XX, tag, o, clk, SYN_WSG, 1) {}
void namco_15xx_device::device_start() { memory_region *r = m_owner->memregion(basetag()); if (!r) { mm_fatal("no waveforms", tag()); return; } add_chip(r->base(), r->bytes(), m_nv); }
void namco_15xx_device::device_reset() { memset(m_r, 0, sizeof m_r); }
DEV(NAMCO_CUS30, namco_cus30_device, "cus30") namco_cus30_device::namco_cus30_device(const machine_config &mc, const char *tag, device_t *o, u32 clk) : snd_device(mc, NAMCO_CUS30, tag, o, clk, SYN_CUS30, 1) {}
void namco_cus30_device::device_start() { snd_device::device_start(); m_ram = static_cast<u8 *>(mm_alloc(0x400, MM_HOT)); }
void MM_HOTF(namco_cus30_device::namcos1_cus30_w)(offs_t o, u8 d) { if (o < 0x140 && m_ram[o] != d) put(o, d); m_ram[o] = d; }
DEV(NAMCO_63701X, namco_63701x_device, "namco_63701x") namco_63701x_device::namco_63701x_device(const machine_config &mc, const char *tag, device_t *o, u32 clk) : snd_device(mc, NAMCO_63701X, tag, o, clk, SYN_63701X, 2) {}
void namco_63701x_device::device_start() { memory_region *r = m_owner->memregion(basetag()); add_chip(r ? r->base() : nullptr, r ? r->bytes() : 0, 0); } void namco_63701x_device::write(offs_t o, u8 d) { put(o & 3, d); }
DEV(ANALOG_DRUMS, analog_drums_device, "drums") analog_drums_device::analog_drums_device(const machine_config &mc, const char *tag, device_t *o, u32 clk) : snd_device(mc, ANALOG_DRUMS, tag, o, clk, SYN_DRUMS, 1) {}

/* --- small memories --- */
DEV(NVRAM, nvram_device, "nvram") PLAIN(nvram_device, NVRAM)
void nvram_device::device_post_config() { memory_share *s = m_owner ? m_owner->memshare(m_tag) : nullptr; if (s && m_v == DEFAULT_ALL_1) memset(s->ptr(), 0xff, s->bytes()); if (s) g_machine->add_nv(static_cast<u8 *>(s->ptr()), u32(s->bytes())); }
#define EE(N, c, b, a, er) const eeprom_creator N = {#N, c, b, a, er, {#N}};
EE(EEPROM_ER5911_8BIT, 128, 8, 9, true) EE(EEPROM_ER5911_16BIT, 64, 16, 8, true) EE(EEPROM_93C46_16BIT, 64, 16, 6, false) EE(EEPROM_93C46_8BIT, 128, 8, 7, false) EE(EEPROM_93C56_16BIT, 128, 16, 8, false) EE(EEPROM_93C66_16BIT, 256, 16, 8, false)
void eeprom_serial_device::device_start()
{
	const u32 n = u32(m_cells * m_bits / 8); m_data = static_cast<u8 *>(mm_alloc(n, MM_COLD)); memset(m_data, 0xff, n); g_machine->add_nv(m_data, n);
	if (memory_region *r = memregion("")) { memcpy(m_data, r->base(), std::min(n, r->bytes())); if (m_bits == 16 && r->m_width == 2) for (u32 i = 0; i + 1 < n; i += 2) std::swap(m_data[i], m_data[i + 1]); /* words of this machine */ } else if (m_def) memcpy(m_data, m_def, std::min(n, m_defn)); else if (m_defv != ~0u) for (int i = 0; i < m_cells; i++) set(u32(i), m_defv);
}
int eeprom_serial_device::ready_read() { return machine().time().ps >= m_busy; } void eeprom_serial_device::busy(int us) { m_busy = machine().time().ps + s64(us) * 1000000; }
void eeprom_serial_device::cs_write(int s) { s &= 1; if (s == m_cs) return; m_cs = s; if (s) { m_state = 1; m_cst = machine().time().ps; } else m_state = 0; }
void eeprom_serial_device::clk_write(int s)
{
	s &= 1; if (s == m_clk) return; m_clk = s; if (!s) return;
	switch (m_state)
	{
	case 1: if (m_di && machine().time().ps > m_cst && ready_read()) { m_acc = 0; m_n = 0; m_state = 2; } break;
	case 2:
	{
		m_acc = (m_acc << 1) | u32(m_di); if (++m_n < 2 + m_abits) break;
		const u32 op = m_acc >> m_abits; m_addr = m_acc & ((1u << m_abits) - 1); m_n = 0; m_sh = 0; m_all = false; const u32 ext = m_addr >> (m_abits - 2);
		switch (op)
		{
		case 0:
			if (ext == 0) { m_lock = true; m_state = 0; } else if (ext == 3) { m_lock = false; m_state = 0; } else if (ext == 2) { if (!m_lock) for (int i = 0; i < m_cells; i++) set(u32(i), ~0u); m_state = 5; busy(8000); } else { m_all = true; m_state = 4; } break;
		case 1: m_state = 4; break; case 2: m_state = 3; break; default: if (m_er) m_state = 4; else { if (!m_lock) set(m_addr, ~0u); m_state = 5; busy(1000); }
		}
		break;
	}
	case 3: { const int k = m_n++; if (k % m_bits == 0 && (k == 0 || m_stream)) m_sh = cell(m_addr + u32(k / m_bits)) << (32 - m_bits); else m_sh = (m_sh << 1) | 1; break; }
	case 4: m_sh = (m_sh << 1) | u32(m_di); if (++m_n == m_bits) { if (!m_lock) { if (m_all) for (int i = 0; i < m_cells; i++) set(u32(i), m_sh); else set(m_addr, m_sh); busy(m_all ? 8000 : 1750); } m_state = 5; } break;
	default: break;
	}
}

/* --- Z80 CTC (after MAME's z80ctc.cpp, BSD-3-Clause, copyright-holders couriersud) --- */
DEV(Z80CTC, z80ctc_device, "z80ctc") z80ctc_device::z80ctc_device(const machine_config &mc, const char *tag, device_t *o, u32 clk) : device_t(mc, Z80CTC, tag, o, clk) {}
void z80ctc_device::device_start() { m_intr.resolve(); m_zc.resolve_all(); for (emu_timer *&t : m_t) t = timer_alloc(FUNC(z80ctc_device::fire), this); }
void z80ctc_device::device_reset() { for (int i = 0; i < 4; i++) { m_c[i] = ch{2, 0x100, 0, m_c[i].ext, 0}; m_t[i]->adjust(attotime::never); } check(); }
void z80ctc_device::check() { int s = 0; for (int i = 0; i < 4 && !(m_c[i].irq & 2); i++) s |= m_c[i].irq; m_intr(s & 1); }
void z80ctc_device::reti() { for (int i = 0; i < 4; i++) if (m_c[i].irq & 2) { m_c[i].irq &= 1; check(); return; } }
int z80ctc_device::ack() { for (int i = 0; i < 4; i++) if (m_c[i].irq & 1) { m_c[i].irq = 2; check(); return m_vec + 2 * i; } return m_vec; }
u8 z80ctc_device::read(offs_t o) { ch &c = m_c[o & 3]; if (!m_t[o & 3]->enabled() || (c.mode & 0x100)) return u8(c.down); return u8(m_t[o & 3]->remaining().ps / tick(o & 3) + 1); }
void z80ctc_device::write(offs_t o, u8 d)
{
	const int i = o & 3; ch &c = m_c[i];
	if (c.mode & 4)
	{
		c.tc = d ? d : 0x100; c.mode &= ~6; c.down = c.tc;
		if (!(c.mode & 0x40)) { if (c.mode & 8) c.mode |= 0x100; else { const attotime p(tick(i) * c.tc); m_t[i]->adjust(p, i, p); } }
	}
	else if (!(d & 1)) { if (!i) m_vec = d & 0xf8; }
	else
	{
		if ((d & 2) || (!(c.mode & 0x40) && (d & 0x40))) { c.down = read(i); m_t[i]->adjust(attotime::never); }
		c.mode = d; if (!(d & 0x80) && (c.irq & 1)) { c.irq &= 2; check(); }
	}
}
void z80ctc_device::trg(int i, int s)
{
	ch &c = m_c[i]; if (bool(s) == c.ext) return; c.ext = s; if (bool(c.mode & 0x10) != c.ext) return;
	if ((c.mode & 0x140) == 0x100) { const attotime p(tick(i) * c.tc); m_t[i]->adjust(p, i, p); }
	c.mode &= ~0x100; if ((c.mode & 0x40) && !(c.mode & 2) && --c.down == 0) fire(i);
}
void z80ctc_device::fire(s32 i) { ch &c = m_c[i]; if (c.mode & 0x80) { c.irq |= 1; check(); } if (!m_zc[i].isnull()) { m_zc[i](1); m_zc[i](0); } c.down = c.tc; }

/* --- HC55516 (after MAME's hc55516.cpp, BSD-3-Clause, copyright-holders Aaron Giles, Jonathan Gevaryahu) --- */
DEV(HC55516, hc55516_device, "hc55516") hc55516_device::hc55516_device(const machine_config &mc, const char *tag, device_t *o, u32 clk) : snd_device(mc, HC55516, tag, o, clk, SYN_DAC, 1) {}
void hc55516_device::device_reset() { snd_device::device_reset(); m_clk = 0; m_syl = 0x3f; m_int = 0; }
void hc55516_device::clock_w(int s)
{
	s &= 1; if (s == m_clk) return; m_clk = s; const bool frozen = (m_int >= 0x180 && !m_bit) || (m_int <= -0x180 && m_bit); int sum;
	if (s)
	{
		m_sh = (m_sh << 1) | m_bit; const int k = m_sh & 7; if (!frozen) m_syl += ((~m_syl & 0xfc0) >> 6) + (k == 0 || k == 7 ? 0 : 0xfc1);
		m_syl &= 0xfff; sum = ((~m_int >> 4) + 1) & 0x3ff;
	}
	else { const int v = std::max(2, m_syl >> 6); sum = (m_sh & 1 ? ~v + 1 : v) & 0x3ff; }
	if (sum & 0x200) sum |= ~0x3ff; if (!frozen) { m_int = (m_int + sum) & 0x3ff; if (m_int & 0x200) m_int |= ~0x3ff; }
	const int v = m_int * 64 + ((((m_int & 0x3ff) ^ 0x200) >> 4) & 63); put(0x100 | ((v >> 8) & 0xff), v & 0xff);
}
DEV(MC1408, dac_8bit_r2r_device, "mc1408") DEV(AD7533, dac_word_interface, "ad7533") dac_word_interface::dac_word_interface(const machine_config &mc, const char *tag, device_t *o, u32 clk) : snd_device(mc, AD7533, tag, o, clk, SYN_DAC, 1) {}
