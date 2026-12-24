/* Devices of the second batch of programs. */
#include "emu.h"
#include "synth.h"
#include "mm_internal.h"
extern "C" {
#include "m6502.h"
}
DEFINE_DEVICE_TYPE(DECO_222, deco_222_device, "deco222", "") DEFINE_DEVICE_TYPE(DECO_C10707, deco_222_device, "decoc10707", "") DEFINE_DEVICE_TYPE(DECO16, deco16_device, "deco16", "") DEFINE_DEVICE_TYPE(DAC08, dac_8bit_r2r_device, "dac08", "")
void deco_222_device::bind_spaces()
{ m6502_device::bind_spaces(); c->fetch = [](m6502_t *c, uint16_t a) -> uint8_t { const uint8_t *p = c->rd_page[a >> 8]; const u8 d = p ? p[a & 255] : c->read(c, a); return u8((d & 0x9f) | ((d & 0x20) << 1) | ((d & 0x40) >> 1)); }; }
void deco16_device::bind_spaces()
{
	m6502_device::bind_spaces(); c->deco16 = 1;
	c->io_r = [](m6502_t *c, uint8_t p) -> uint8_t { address_space *s = static_cast<deco16_device *>(c->user)->m_space[AS_IO]; return s ? s->slow_r(p) : 0; };
	c->io_w = [](m6502_t *c, uint8_t d) { address_space *s = static_cast<deco16_device *>(c->user)->m_space[AS_IO]; if (s) s->slow_w(0, d); };
}
DEFINE_DEVICE_TYPE(INPUT_MERGER_ANY_LOW, input_merger_low_device, "input_merger_any_low", "")
DEFINE_DEVICE_TYPE(DECO_RMC3, deco_rmc3_device, "decrmc3", "")
static rgb_t rmc3(u32 raw)
{
	auto w = [](u32 v) { return u8(0x0e * BIT(v, 0) + 0x1f * BIT(v, 1) + 0x43 * BIT(v, 2) + 0x8f * BIT(v, 3)); };
	return rgb_t(w(raw), w(raw >> 4), w(raw >> 8));
}
deco_rmc3_device::deco_rmc3_device(const machine_config &mc, const char *tag, device_t *o, u32, u32 n) : palette_device(mc, tag, o) { set_format(2, rmc3, n); }
void deco_rmc3_device::device_start()
{
	palette_device::device_start(); if (!m_doinit || !m_reg) return; memory_region *r = m_owner->memregion(m_reg); if (!r) { mm_fatal("no colour PROMs", m_reg); return; }
	const u8 *c = r->base(); for (u32 i = 0; i < m_entries; i++) set_pen_color(i, rmc3(u32(c[i] | (c[i + m_entries] << 8))));
}
DEFINE_DEVICE_TYPE(MIXER, mixer_device, "mixer", "")
DEFINE_DEVICE_TYPE(MC6845, mc6845_device, "mc6845", "") DEFINE_DEVICE_TYPE(HD6845S, mc6845_device, "hd6845s", "") DEFINE_DEVICE_TYPE(HD6845, mc6845_device, "hd6845", "") mc6845_device::mc6845_device(const machine_config &mc, const char *tag, device_t *o, u32 clk) : device_t(mc, MC6845, tag, o, clk) {}
DEFINE_DEVICE_TYPE(MSM5232, msm5232_device, "msm5232", "") msm5232_device::msm5232_device(const machine_config &mc, const char *tag, device_t *o, u32 clk) : snd_device(mc, MSM5232, tag, o, clk, SYN_5232, 8) {}
DEFINE_DEVICE_TYPE(TA7630, ta7630_device, "ta7630", "") ta7630_device::ta7630_device(const machine_config &mc, const char *tag, device_t *o, u32 clk) : device_t(mc, TA7630, tag, o, clk)
{ float db = 0, st = 1.5f; for (int i = 0; i < 16; i++) { m_v[15 - i] = powf(10, -db / 20); db += st; st += 0.125f; } }
