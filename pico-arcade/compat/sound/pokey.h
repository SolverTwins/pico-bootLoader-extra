#pragma once
#include "emu.h"
/* Atari's POKEY: its sound, pots, switches and random numbers */
class pokey_device : public snd_device
{
public:
	pokey_device(const machine_config &mc, const char *tag, device_t *o, u32 clk);
	devcb &allpot_r() { return m_all; } template <int N> devcb &pot_r() { return m_pot[N]; } devcb &irq_w() { return m_irq; } devcb &serin_r() { return m_dummy; } devcb &serout_w() { return m_dummy; }
	void set_output_rc(double, double, double) {} void set_output_opamp(double, double, double) {} void set_output_opamp_low_pass(double, double, double) {} void set_output_discrete() {} void set_keyboard_callback(...) {}
	u8 read(offs_t o); void write(offs_t o, u8 d); void device_start() override; void device_reset() override;
	devcb m_all{*this}, m_irq{*this}, m_dummy{*this}, m_pot[8] = {*this, *this, *this, *this, *this, *this, *this, *this}; u8 m_ctl = 0, m_sk = 0, m_en = 0; u64 m_potgo = 0;
	u64 cycles() const;
};
extern const device_creator<pokey_device> POKEY;
