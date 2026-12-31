// license:BSD-3-Clause
// copyright-holders:Frank Palazzolo, Aaron Giles, Jonathan Gevaryahu, Raphael Nabet, Couriersud, Michael Zapf
/* See compat/sound/tms5220.h */
#include "emu.h"
#include "sound/tms5220.h"
#include "mm_internal.h"
#include "synth.h"
DEFINE_DEVICE_TYPE(TMS5220C, tms5220_device, "tms5220", "TMS5220C") DEFINE_DEVICE_TYPE(TMS5220, tms5220_device, "tms5220", "TMS5220")
tms5220_device::tms5220_device(const machine_config &mc, const char *tag, device_t *o, u32 clk) : snd_device(mc, TMS5220, tag, o, clk, SYN_TMS5220, 1), m_clk(clk) {}
void tms5220_device::device_start() { snd_device::device_start(); m_t = timer_alloc(FUNC(tms5220_device::tick), this); }
void tms5220_device::device_reset() { snd_device::device_reset(); m_n = m_rd = m_bit = 0; m_ext = m_talk = false; m_ws = m_rs = 1; memset(m_p, 0, sizeof m_p); m_t->adjust(attotime::never); }
void tms5220_device::set_unscaled_clock(u32 c) { if (c == m_clk) return; m_clk = c; put(13, u8((c + 2500) / 5000)); }
void tms5220_device::rearm() { m_t->adjust(attotime(s64(16000e12 / m_clk))); }
void tms5220_device::stop() { if (m_talk) { m_talk = false; m_p[12] = 0; put(12, 0); } m_ext = false; m_t->adjust(attotime::never); }
void tms5220_device::take(u8 d)
{
	if (!m_ext) { if ((d & 0x70) == 0x60) { m_ext = true; m_n = m_rd = m_bit = 0; } else if ((d & 0x70) == 0x70) stop(); return; }
	if (m_n < 16) { m_fifo[(m_rd + m_n) & 15] = d; m_n++; } if (!m_talk && m_n > 8) { m_talk = true; tick(0); }
}
u32 tms5220_device::bits(int n) { u32 v = 0; while (n--) { v <<= 1; if (m_n) { v |= m_fifo[m_rd] >> m_bit & 1; if (++m_bit == 8) { m_bit = 0; m_rd = (m_rd + 1) & 15; m_n--; } } } return v; }
void tms5220_device::tick(s32)
{
	static const u8 kb[10] = {5, 5, 4, 4, 4, 4, 4, 3, 3, 3}; u8 q[13]; memcpy(q, m_p, 13); q[12] = 1;
	if (!m_n) { stop(); m_ext = false; return; }
	const u32 e = bits(4); if (e == 15) { stop(); m_ext = false; m_n = 0; return; }
	q[0] = u8(e); if (e) { const u32 rep = bits(1); q[1] = u8(bits(6)); if (!rep) for (int i = 0; i < (q[1] ? 10 : 4); i++) q[2 + i] = u8(bits(kb[i])); }
	for (int i = 0; i < 12; i++) if (q[i] != m_p[i]) put(i, q[i]);
	put(12, 1); memcpy(m_p, q, 13); rearm();
}
