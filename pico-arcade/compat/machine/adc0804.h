/* ADC0804: the pedal and the wheel, ready at once */
#ifndef MM_ADC0804_H
#define MM_ADC0804_H
#include "emu.h"
class adc0804_device : public device_t
{
public:
	adc0804_device(const machine_config &mc, const char *tag, device_t *o, u32 clk = 0);
	adc0804_device(const machine_config &mc, const char *tag, device_t *o, double, double) : adc0804_device(mc, tag, o, u32(0)) {}
	devcb &vin_callback() { return m_vin; } devcb &intr_callback() { return m_intr; }
	u8 read() { m_ready = 0; return m_v; } void write(u8 = 0) { m_v = u8(m_vin()); m_ready = 1; m_intr(1); }
	int intr_r() { return m_ready; }
	void device_start() override { m_vin.resolve(); m_intr.resolve(); }
	devcb m_vin{*this}, m_intr{*this}; u8 m_v = 0; int m_ready = 0;
};
DECLARE_DEVICE_TYPE(ADC0804, adc0804_device)
#endif
