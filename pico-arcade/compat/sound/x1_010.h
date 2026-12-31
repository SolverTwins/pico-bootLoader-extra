#pragma once
#include "emu.h"
/* Seta's X1-010: sixteen voices of samples or of drawn waves */
class x1_010_device : public snd_device
{
public:
	x1_010_device(const machine_config &mc, const char *tag, device_t *o, u32 clk);
	u8 read(offs_t o); void write(offs_t o, u8 d); u16 word_r(offs_t o) { return u16((m_hi[o & 0x1fff] << 8) | read(o)); } void word_w(offs_t o, u16 d) { m_hi[o & 0x1fff] = u8(d >> 8); write(o, u8(d)); } void enable_w(int) {}
	template <typename... A> void set_addrmap(A &&...) {} void set_rom_bank(int) {} void device_start() override; void device_reset() override;
	u8 *m_r = nullptr, *m_hi = nullptr; s64 m_until[16] = {}; u32 m_len = 0;
};
extern const device_creator<x1_010_device> X1_010;
