#pragma once
#include "emu.h"
/* 256 nibbles of NOVRAM: kept as they are, there is no power to fail */
class x2212_device : public device_t
{
public:
	x2212_device(const machine_config &mc, const char *tag, device_t *o, u32 clk = 0);
	void set_auto_save(bool) {} u8 read(address_space &, offs_t o) { return m_r[o & 255]; } u8 read(offs_t o) { return m_r[o & 255]; } void write(offs_t o, u8 d) { m_r[o & 255] = d & 15; } void store(int) {} void recall(int) {} void device_start() override; u8 *m_r = nullptr;
};
extern const device_creator<x2212_device> X2212;
