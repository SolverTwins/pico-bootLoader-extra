/* Devices and names of the third batch of programs (mm/more2.cpp). */
namespace util { template <typename T, typename U> T *little_endian_cast(U *p) { return reinterpret_cast<T *>(p); }  template <typename T, typename U> constexpr T sext_(U v, unsigned n) { return T(s32(u32(v) << (32 - n)) >> (32 - n)); } template <typename U> constexpr s32 sext(U v, unsigned n) { return s32(u32(v) << (32 - n)) >> (32 - n); } }
template <unsigned N> using optional_memory_region_array = finder_array<optional_memory_region, N>; template <unsigned N> using required_memory_region_array = finder_array<required_memory_region, N>;
/* the 8031 and the 80C51 with a program of 64 KB */
class i8031_device : public i8751_device { public: i8031_device(const machine_config &mc, const char *tag, device_t *o, u32 clk) : i8751_device(mc, tag, o, clk) { m_romtop = 0x10000; } };
using i80c51_device = i8751_device; using i80c31_device = i8031_device; using i8052_device = i8751_device;
extern const device_creator<i8031_device> I8031, I80C31; extern const device_creator<i8751_device> I80C51, I8051;
/* a 6800 whose opcodes have bits 0 and 1 swapped */
class nsc8105_cpu_device : public m6802_cpu_device { public: nsc8105_cpu_device(const machine_config &mc, const char *tag, device_t *o, u32 clk) : m6802_cpu_device(mc, tag, o, clk) { m_ns = true; } };
extern const device_creator<nsc8105_cpu_device> NSC8105;
class clock_device : public device_t
{ public: clock_device(const machine_config &mc, const char *tag, device_t *o, u32 clk = 0); devcb::ref signal_handler() { return m_h.bind(); } int signal_r() { return m_s; } void device_start() override; void device_reset() override; void clock_changed() override; void tick(s32); devcb m_h{*this}; emu_timer *m_t = nullptr; int m_s = 0; };
extern const device_creator<clock_device> CLOCK;
extern const device_creator<dac_8bit_r2r_device> DAC_4BIT_R2R, DAC_1BIT, DAC_2BIT_R2R;
struct mm_profiler { template <typename... A> int start(A &&...) { return 0; } }; extern mm_profiler g_profiler; enum { PROFILER_USER1, PROFILER_USER2, PROFILER_VIDEO };
extern const device_creator<upi41_cpu_device> I8741A, I8042_; struct save_prepost_delegate { template <typename... A> save_prepost_delegate(A &&...) {} };
class mb14241_device : public device_t { public: mb14241_device(const machine_config &mc, const char *tag, device_t *o, u32 clk = 0); void shift_count_w(u8 d) { m_n = ~d & 7; } void shift_data_w(u8 d) { m_d = u16((m_d >> 8) | (u16(d) << 7)); } u8 shift_result_r() { return u8(m_d >> m_n); } u16 m_d = 0; u8 m_n = 0; };
extern const device_creator<mb14241_device> MB14241;
using upd775x_device = upd7759_device;
/* seven ports of four bits behind one: only what a driver reads */
class tms1024_device : public device_t
{ public: tms1024_device(const machine_config &mc, const char *tag, device_t *o, u32 clk = 0); void device_start() override { m_r.resolve_all(); m_w.resolve_all(); }
	devcb &read_port1_callback() { return m_r[0]; } devcb &read_port2_callback() { return m_r[1]; } devcb &read_port3_callback() { return m_r[2]; } devcb &read_port4_callback() { return m_r[3]; } devcb &read_port5_callback() { return m_r[4]; } devcb &read_port6_callback() { return m_r[5]; } devcb &read_port7_callback() { return m_r[6]; }
	void write_h(u8 d) { m_h = d & 15; } u8 read_h() { if (!m_ms && m_s) m_h = u8(m_r[m_s - 1].read(m_s - 1, 0xff)) & 15; return m_h; } void write_s(u8 d) { m_s = d & 7; } void write_ms(int s) { m_ms = s != 0; } void write_std(int s) { if (m_ms && !s && m_std && m_s) m_w[m_s - 1](offs_t(m_s - 1), m_h); m_std = s != 0; }
	devcb_array<7> m_r{*this}, m_w{*this}; u8 m_h = 0, m_s = 0; bool m_ms = false, m_std = false; };
using tms1025_device = tms1024_device; extern const device_creator<tms1024_device> TMS1024, TMS1025;
