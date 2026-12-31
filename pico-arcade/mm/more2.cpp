#include "emu.h"
DEFINE_DEVICE_TYPE(I8031, i8031_device, "i8031", "") DEFINE_DEVICE_TYPE(I80C31, i8031_device, "i80c31", "") DEFINE_DEVICE_TYPE(I80C51, i8751_device, "i80c51", "") DEFINE_DEVICE_TYPE(I8051, i8751_device, "i8051", "")
DEFINE_DEVICE_TYPE(NSC8105, nsc8105_cpu_device, "nsc8105", "")
DEFINE_DEVICE_TYPE(DAC_4BIT_R2R, dac_8bit_r2r_device, "dac4", "") DEFINE_DEVICE_TYPE(DAC_1BIT, dac_8bit_r2r_device, "dac1", "") DEFINE_DEVICE_TYPE(DAC_2BIT_R2R, dac_8bit_r2r_device, "dac2", "")
DEFINE_DEVICE_TYPE(CLOCK, clock_device, "clock", "") clock_device::clock_device(const machine_config &mc, const char *tag, device_t *o, u32 clk) : device_t(mc, CLOCK, tag, o, clk) {}
void clock_device::device_start() { m_h.resolve(); m_t = timer_alloc(FUNC(clock_device::tick), this); clock_changed(); }
void clock_device::device_reset() { m_h(m_s); }
void clock_device::clock_changed() { if (!m_t) return; if (!m_clock) { m_t->adjust(attotime::never); return; } const attotime p = attotime::from_ticks(1, m_clock * 2); m_t->adjust(p, 0, p); }
void clock_device::tick(s32) { m_s ^= 1; m_h(m_s); }
mm_profiler g_profiler; DEFINE_DEVICE_TYPE(I8741A, upi41_cpu_device, "i8741a", "")
DEFINE_DEVICE_TYPE(MB14241, mb14241_device, "mb14241", "") mb14241_device::mb14241_device(const machine_config &mc, const char *tag, device_t *o, u32 clk) : device_t(mc, MB14241, tag, o, clk) {}
DEFINE_DEVICE_TYPE(TMS1024, tms1024_device, "tms1024", "") DEFINE_DEVICE_TYPE(TMS1025, tms1024_device, "tms1025", "") tms1024_device::tms1024_device(const machine_config &mc, const char *tag, device_t *o, u32 clk) : device_t(mc, TMS1024, tag, o, clk) {}
#include "machine/adc0804.h"
DEFINE_DEVICE_TYPE(ADC0804, adc0804_device, "adc0804", "ADC0804") adc0804_device::adc0804_device(const machine_config &mc, const char *tag, device_t *o, u32 clk) : device_t(mc, ADC0804, tag, o, clk) {}
#ifdef MM_PIXCHECK
void mm_debug_pcs(int f) { printf("%5d", f); for (cpu_device *c = g_machine->m_cpus; c; c = c->m_nextcpu) printf(" %s:%05x%s", c->tag(), c->pc(), ""); printf("\n"); }
#endif
DEFINE_DEVICE_TYPE(GENERIC_LATCH_16, generic_latch_16_device, "generic_latch_16", "") generic_latch_16_device::generic_latch_16_device(const machine_config &mc, const char *tag, device_t *o, u32 clk) : device_t(mc, GENERIC_LATCH_16, tag, o, clk) {}

#include "machine/te7750.h"
DEFINE_DEVICE_TYPE(TE7750, te7750_device, "te7750", "") te7750_device::te7750_device(const machine_config &mc, const char *tag, device_t *o, u32 clk) : device_t(mc, TE7750, tag, o, clk) {}
#include "machine/mb87078.h"
DEFINE_DEVICE_TYPE(MB87078, mb87078_device, "mb87078", "") mb87078_device::mb87078_device(const machine_config &mc, const char *tag, device_t *o, u32 clk) : device_t(mc, MB87078, tag, o, clk) {}
