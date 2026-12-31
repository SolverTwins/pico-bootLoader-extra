// license:BSD-3-Clause
// copyright-holders:Aaron Giles, Olivier Galibert
/* Atari's slapstic, chips 101 to 110, after MAME's slapstic.cpp: the driver
 * tells it each address read in its range (test()), as the chip sees it. */
#pragma once
#include "emu.h"
class atari_slapstic_device : public device_t
{
public:
	atari_slapstic_device(const machine_config &mc, const char *tag, device_t *o, u32 clk = 0); atari_slapstic_device(const machine_config &mc, const char *tag, device_t *o, int chip) : atari_slapstic_device(mc, tag, o, u32(0)) { m_chip = chip; }
	template <typename... A> void set_range(A &&...) {} template <typename... A> void set_bank(A &&...) {} void set_chipnum(int c) { m_chip = c; }
	void device_reset() override; void test(u32 a); void test_out(u32 a); /* a read somewhere else, that ends some sequences */ int bank() const { return m_bank; } bool listening() const { return m_st != 0; }
	cpu_device *m_cpu = nullptr; void set_cpu(cpu_device *c) { m_cpu = c; } bool alt68k(u32 a);
	int m_chip = 101, m_bank = 3, m_next = 3, m_st = 0;
};
extern const device_creator<atari_slapstic_device> SLAPSTIC;
