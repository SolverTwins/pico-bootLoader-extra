#pragma once
#include "emu.h"
/* parts of Seta's boards that none of the games here has */
#define X_ template <typename... A>
class stub_device_ : public device_t
{
public:
	stub_device_(const machine_config &mc, const char *tag, device_t *o, u32 clk = 0); X_ stub_device_(const machine_config &mc, const char *tag, device_t *o, u32 clk, A &&...) : stub_device_(mc, tag, o, clk) {}
	stub_device_(const machine_config &mc, const char *tag, device_t *o, const attotime &, int = 0, int = 0) : stub_device_(mc, tag, o, 0u) {}
	u8 read(offs_t = 0) { return 0xff; } void write(offs_t = 0, u8 = 0) {} int do_read() { return 1; } X_ void data_w(A &&...) {} X_ int sars_read(A &&...) { return 1; } X_ void cs_write(A &&...) {} X_ void clk_write(A &&...) {} X_ void di_write(A &&...) {} X_ void se_write(A &&...) {}
	X_ void set_input_callback(A &&...) {} X_ void motor_w(A &&...) {} int line_r() { return 1; } X_ u8 status_r(A &&...) { return 0xff; } X_ u8 data_r(A &&...) { return 0xff; } X_ void set_clk(A &&...) {} X_ void set_clock(A &&...) {} X_ void write_rxd(A &&...) {} X_ void write_rxc(A &&...) {} X_ void write_txc(A &&...) {} X_ void write_gate0(A &&...) {}
	X_ stub_device_ &set_x(A &&...) { return *this; } devcb &txd_handler() { return m_d; } devcb &irq_handler() { return m_d; } X_ devcb &out_handler() { return m_d; } template <unsigned N> devcb &out_handler() { return m_d; } template <unsigned N, typename T> void set_clk(T) {} devcb m_d{*this};
};
extern const device_creator<stub_device_> STUB_;
#undef X_
using adc083x_device = stub_device_; using upd4992_device = stub_device_; using ticket_dispenser_device = stub_device_; using ds2430a_device = stub_device_; using pit8254_device = stub_device_; using acia6850_device = stub_device_; using hopper_device = stub_device_;
#define ADC0834 STUB_
#define UPD4992 STUB_
#define TICKET_DISPENSER STUB_
#define HOPPER STUB_
#define DS2430A STUB_
#define PIT8254 STUB_
#define ACIA6850 STUB_
enum { ADC083X_CH0 = 0, ADC083X_CH1, ADC083X_CH2, ADC083X_CH3, ADC083X_AGND, ADC083X_VREF, TICKET_MOTOR_ACTIVE_HIGH = 0, TICKET_MOTOR_ACTIVE_LOW, TICKET_STATUS_ACTIVE_HIGH, TICKET_STATUS_ACTIVE_LOW };
#define ADC083X_INPUT_CB(n) double n(u8 input)
using ym3438_device = ym2203_device;
#define YM3438 YM2203
