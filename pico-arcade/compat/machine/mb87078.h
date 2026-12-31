#pragma once
#include "emu.h"
/* the electronic volume control: four gains of 0 to -32 dB */
class mb87078_device : public device_t
{
public:
	mb87078_device(const machine_config &mc, const char *tag, device_t *o, u32 clk = 0);
	devcb &gain_changed() { return m_cb; } void device_start() override { m_cb.resolve(); }
	void data_w(offs_t o, u8 d) { if (o & 1) { m_c = d & 0x1f; } else { m_d = d & 0x3f; upd(); } }
	void upd() { m_l[m_c & 3] = m_d; m_cl[m_c & 3] = m_c; for (int i = 0; i < 4; i++) { const u8 g = gain(i); if (g != m_g[i]) { m_g[i] = g; m_cb(i, g); } } }
	u8 gain(int i) const { const int c = m_cl[i], l = m_l[i]; if (!(c & 4)) return 0; if (c & 16) return 2; if (c & 8) return 100; return u8(100 * powf(10, (l - 63) * 0.5f / 20) + 0.5f); }
	devcb m_cb{*this}; u8 m_c = 0, m_d = 0, m_l[4] = {63, 63, 63, 63}, m_cl[4] = {4, 4, 4, 4}, m_g[4] = {100, 100, 100, 100};
};
extern const device_creator<mb87078_device> MB87078;
