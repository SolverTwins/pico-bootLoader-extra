// license:BSD-3-Clause
/* TMS5220 fed by its CPU (speak external): the FIFO, its handshake and the frames;
 * the voice itself is in core/tms5220.h */
#pragma once
#include "emu.h"
class tms5220_device : public snd_device
{
public:
	tms5220_device(const machine_config &mc, const char *tag, device_t *o, u32 clk = 0);
	void data_w(u8 d) { m_latch = d; } u8 status_r() { return u8((m_talk ? 0x80 : 0) | (m_n <= 8 ? 0x40 : 0) | (!m_n ? 0x20 : 0)); }
	void wsq_w(int s) { if (m_ws && !s) take(m_latch); m_ws = s; } void rsq_w(int s) { m_rs = s; } int readyq_r() { return m_n >= 16; } int intq_r() { return 1; }
	void write(u8 d) { take(d); } void combined_rsq_wsq_w(u8 d) { if (d == 0) { stop(); m_ext = false; m_n = 0; } wsq_w(d & 1); rsq_w(d >> 1 & 1); } void set_unscaled_clock(u32 c); int m_pend = 0;
	void device_start() override; void device_reset() override;
private:
	void take(u8 d); void tick(s32); u32 bits(int n); void stop(); void rearm();
	u8 m_fifo[16], m_latch = 0, m_n = 0, m_rd = 0, m_bit = 0, m_p[13]; int m_ws = 1, m_rs = 1; bool m_ext = false, m_talk = false; emu_timer *m_t = nullptr; u32 m_clk = 640000;
};
extern const device_creator<tms5220_device> TMS5220C, TMS5220;
