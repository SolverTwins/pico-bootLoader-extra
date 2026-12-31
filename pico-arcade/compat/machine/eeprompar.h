#pragma once
#include "emu.h"
/* parallel EEPROMs that lock themselves after each write */
class eeprom_parallel_28xx_device : public device_t
{
public:
	eeprom_parallel_28xx_device(const machine_config &mc, const char *tag, device_t *o, u32 clk = 0);
	void lock_after_write(bool l) { m_lock = l; } void write(offs_t o, u8 d) { if (m_open || !m_lock) m_r[o & 0x7ff] = d; if (m_lock) m_open = false; } u8 read(offs_t o) { return m_r[o & 0x7ff]; } void unlock_write8(u8 = 0) { m_open = true; } void unlock_write16(u16 = 0) { m_open = true; } void device_start() override;
	bool m_lock = false, m_open = false; u8 *m_r = nullptr;
};
extern const device_creator<eeprom_parallel_28xx_device> EEPROM_2804;

#define EEPROM_2816 EEPROM_2804
