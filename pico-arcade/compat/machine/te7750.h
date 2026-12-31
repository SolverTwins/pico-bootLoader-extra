#pragma once
#include "emu.h"
/* Toshiba's I/O expander, its ports in the soft mode */
class te7750_device : public device_t
{
public:
	te7750_device(const machine_config &mc, const char *tag, device_t *o, u32 clk = 0);
#define P_(n) devcb &in_port##n##_cb() { return m_in[n - 1]; } devcb &out_port##n##_cb() { return m_out[n - 1]; }
	P_(1) P_(2) P_(3) P_(4) P_(5) P_(6) P_(7) P_(8) P_(9)
#undef P_
	void device_start() override { for (int i = 0; i < 9; i++) { m_in[i].resolve(); m_out[i].resolve(); } }
	void device_reset() override { for (int i = 0; i < 9; i++) { m_latch[i] = 0; m_dir[i] = 0xff; } }
	u8 read(offs_t o) { if (o > 8) return 0xff; return u8((m_latch[o] & ~m_dir[o]) | ((m_in[o].isnull() ? 0xff : m_in[o].read(0)) & m_dir[o])); }
	void write(offs_t o, u8 d)
	{
		if (o < 9) { m_latch[o] = d; if (m_dir[o] != 0xff) m_out[o](0, d | m_dir[o]); return; }
		if (o == 9) dir(7, d);
		else if (o == 10) { dir(0, d & 16 ? 255 : 0); dir(1, u8((d & 8 ? 0xf0 : 0) | (d & 1 ? 15 : 0))); dir(2, d & 2 ? 255 : 0); }
		else if (o == 11) { dir(3, d & 16 ? 255 : 0); dir(4, u8((d & 8 ? 0xf0 : 0) | (d & 1 ? 15 : 0))); dir(5, d & 2 ? 255 : 0); }
		else if (o == 12) { dir(6, d & 16 ? 255 : 0); dir(8, d & 2 ? 255 : 0); }
	}
	void dir(int p, u8 d) { const u8 old = m_dir[p]; m_dir[p] = d; if (old & ~d) m_out[p](0, m_latch[p] | d); }
	devcb m_in[9] = {*this, *this, *this, *this, *this, *this, *this, *this, *this}, m_out[9] = {*this, *this, *this, *this, *this, *this, *this, *this, *this}; u8 m_latch[9], m_dir[9];
};
extern const device_creator<te7750_device> TE7750;
