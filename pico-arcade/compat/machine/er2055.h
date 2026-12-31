#pragma once
#include "emu.h"
/* 64 bytes of EAROM */
class er2055_device : public device_t
{
public:
	er2055_device(const machine_config &mc, const char *tag, device_t *o, u32 clk = 0);
	u8 data() const { return m_d; } void set_address(u8 a) { m_a = a & 63; } void set_data(u8 d) { m_d = d; }
	void set_control(u8 cs1, u8 cs2, u8 c1, u8 c2) { const u8 old = m_s; m_s = u8((old & 1) | (c1 ? 2 : 0) | (c2 ? 4 : 0) | (cs1 ? 8 : 0) | (cs2 ? 16 : 0)); if ((m_s & 24) == 24 && m_s != old) upd(); }
	void set_clk(int st) { const u8 old = m_s; m_s = u8(st ? old | 1 : old & ~1); if ((m_s & 24) == 24 && m_s != old && !st) { if (m_s & 2) m_d = m_r[m_a]; upd(); } }
	void upd() { if (!(m_s & 6)) m_r[m_a] &= m_d; else if ((m_s & 6) == 4) m_r[m_a] = 0xff; } void device_start() override;
	u8 m_s = 0, m_a = 0, m_d = 0, *m_r = nullptr;
};
extern const device_creator<er2055_device> ER2055;
