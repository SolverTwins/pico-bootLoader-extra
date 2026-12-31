/* The devices the drivers ask for. */

/* --- small logic ------------------------------------------------------------- */
class generic_latch_8_device : public device_t
{
public:
	generic_latch_8_device(const machine_config &mc, const char *tag, device_t *o, u32 clk = 0);
	devcb &data_pending_callback() { return m_pend; }
	void set_separate_acknowledge(bool a) { m_sep = a; }
	/* the other CPU may still be living a moment before the write: for it, it has not happened yet */
	/* (unless it has been told of it: by the line, or by asking) */
	u8 &now() { if (m_now || !m_late && (m_told || !m_pend.isnull())) return m_v; const s64 t = machine().time().ps + 3000000; int i = 0; while (i < 3 && t < m_ht[i]) i++; return i ? m_hv[i] : m_v; }
	void write(u8 d) { m_hv[0] = m_v; for (int i = 3; i > 0; i--) { m_hv[i] = m_hv[i - 1]; m_ht[i] = m_ht[i - 1]; } m_ht[0] = machine().time().ps; m_v = d; m_told = false; set(true); }
	u8 read() { u8 &v = now(); if (&v == &m_v && !m_sep && m_full) set(false); return v; }
	void preset_w(u8 = 0) { now() = 0xff; } void clear_w(u8 = 0) { now() = 0; }
	void acknowledge_w(u8 = 0) { set(false); } u8 acknowledge_r() { set(false); return 0; } int pending_r() { m_told |= m_full; return m_full; }
	void device_start() override { m_pend.resolve(); }
	void set(bool f) { if (f != m_full) { m_full = f; m_pend(f ? 1 : 0); } }
	bool m_told = false, m_late = false; void set_late() { m_late = true; } bool m_now = false; void set_now() { m_now = true; } devcb m_pend; s64 m_ht[4] = {}; u8 m_hv[4] = {}; u8 m_v = 0; bool m_full = false, m_sep = false;
};
extern const device_creator<generic_latch_8_device> GENERIC_LATCH_8;
class generic_latch_16_device : public device_t
{
public:
	generic_latch_16_device(const machine_config &mc, const char *tag, device_t *o, u32 clk = 0);
	devcb &data_pending_callback() { return m_pend; } void set_separate_acknowledge(bool a) { m_sep = a; }
	u16 read() { if (!m_sep && m_full) set(false); return m_v; } void write(u16 d) { m_v = d; set(true); } int pending_r() { return m_full; } void acknowledge_w(u16 = 0) { set(false); }
	void device_start() override { m_pend.resolve(); } void set(bool f) { if (f != m_full) { m_full = f; m_pend(f ? 1 : 0); } }
	devcb m_pend{*this}; u16 m_v = 0; bool m_full = false, m_sep = false;
};
extern const device_creator<generic_latch_16_device> GENERIC_LATCH_16;
class addressable_latch_device : public device_t
{
public:
	addressable_latch_device(const machine_config &mc, const char *tag, device_t *o, u32 clk = 0);
	template <unsigned N> devcb &q_out_cb() { return m_q[N]; } devcb &parallel_out_cb() { return m_par; }
	void write_bit(u32 o, int d) { o &= 7; u8 n = u8((m_v & ~(1 << o)) | ((d & 1) << o)); if (n != m_v) { m_v = n; m_q[o](d & 1); m_par(0, n); } }
	void write_d0(offs_t o, u8 d) { write_bit(o, d & 1); } void write_d1(offs_t o, u8 d) { write_bit(o, (d >> 1) & 1); } void write_d7(offs_t o, u8 d) { write_bit(o, d >> 7); }
	void write_a0(offs_t o, u8 = 0) { write_bit(o >> 1, o & 1); } void write_a3(offs_t o, u8 = 0) { write_bit(o & 7, (o >> 3) & 1); } void write_nibble_d0(u8 d) { write_bit(d >> 1, d & 1); }
	template <unsigned B> void q_w(int s) { write_bit(B, s); } u8 output_state() const { return m_v; } int q0_r() { return m_v & 1; } int q1_r() { return BIT(m_v, 1); } int q2_r() { return BIT(m_v, 2); } int q3_r() { return BIT(m_v, 3); } int q4_r() { return BIT(m_v, 4); } int q5_r() { return BIT(m_v, 5); } int q6_r() { return BIT(m_v, 6); } int q7_r() { return BIT(m_v, 7); }
	void clear_w(int s) { if (!s) clear(); } void clear() { for (int i = 0; i < 8; i++) write_bit(i, 0); }
	void device_start() override { m_q.resolve_all(); m_par.resolve(); } void device_reset() override { m_v = 0; for (int i = 0; i < 8; i++) m_q[i](0); }
	devcb_array<8> m_q; devcb m_par; u8 m_v = 0;
};
using ls259_device = addressable_latch_device;
extern const device_creator<addressable_latch_device> LS259;
class ls157_device : public device_t
{
public:
	ls157_device(const machine_config &mc, const char *tag, device_t *o, u32 clk = 0);
	devcb &a_in_callback() { return m_a; } devcb &b_in_callback() { return m_b; } devcb &out_callback() { return m_o; }
	void a_w(u8 d) { m_av = d; } void bit_(u8 &v, int b, int s) { v = u8((v & ~(1 << b)) | ((s ? 1 : 0) << b)); upd(); } void a0_w(int s) { bit_(m_av, 0, s); } void a1_w(int s) { bit_(m_av, 1, s); } void a2_w(int s) { bit_(m_av, 2, s); } void a3_w(int s) { bit_(m_av, 3, s); } void b0_w(int s) { bit_(m_bv, 0, s); } void b1_w(int s) { bit_(m_bv, 1, s); } void b2_w(int s) { bit_(m_bv, 2, s); } void b3_w(int s) { bit_(m_bv, 3, s); } void b_w(u8 d) { m_bv = d; } void ab_w(u8 d) { m_av = d & 15; m_bv = d >> 4; upd(); } void ba_w(u8 d) { m_bv = d & 15; m_av = d >> 4; upd(); } void select_w(int s) { m_s = s; upd(); }
	u8 output_r() { return m_s ? (m_b.isnull() ? m_bv : u8(m_b.read())) : (m_a.isnull() ? m_av : u8(m_a.read())); }
	void upd() { m_o(0, output_r() & 15); } void device_start() override { m_a.resolve(); m_b.resolve(); m_o.resolve(); }
	devcb m_a, m_b, m_o; u8 m_av = 0, m_bv = 0; int m_s = 0;
};
extern const device_creator<ls157_device> LS157; using ls157_x2_device = ls157_device;
#define LS157_X2 LS157
using hc157_device = ls157_device;
#define HC157 LS157
class watchdog_timer_device : public device_t
{
public:
	watchdog_timer_device(const machine_config &mc, const char *tag, device_t *o, u32 clk = 0);
	template <typename... A> watchdog_timer_device &set_vblank_count(A &&...) { return *this; } template <typename... A> watchdog_timer_device &set_time(A &&...) { return *this; }
	void reset_w(u8 = 0) { m_left = m_n; } void reset_line_w(int) { m_left = m_n; } u8 reset_r() { m_left = m_n; return 0xff; } void reset16_w(u16 = 0) { m_left = m_n; } u16 reset16_r() { m_left = m_n; return 0xffff; } void watchdog_reset() { m_left = m_n; }
	/* it only bites in the few games that need to be reset by it to start (biting()) */
	watchdog_timer_device &biting(int frames) { m_n = frames; return *this; } void device_reset() override { m_left = m_n; if (m_n) s_dog = this; } static watchdog_timer_device *s_dog; int m_n = 0, m_left = 0;
};
extern const device_creator<watchdog_timer_device> WATCHDOG_TIMER;
class timer_device : public device_t
{
public:
	timer_device(const machine_config &mc, const char *tag, device_t *o, u32 clk = 0);
	template <class C> static void put(timer_device &t, void (C::*f)(timer_device &, s32)) { t.m_base = g_machine->m_config.current_device(); t.m_cast = &mm_cast<C>; memcpy(t.m_mf, (const void *)&f, sizeof f);
		t.m_call = [](void *o, void *const *mf, timer_device &x, s32 p) { void (C::*g)(timer_device &, s32); memcpy((void *)&g, mf, sizeof g); (static_cast<C *>(o)->*g)(x, p); }; }
	template <class C> timer_device &configure_scanline(void (C::*f)(timer_device &, s32), const char *, const char *, int first, int inc) { put(*this, f); m_first = first; m_incr = inc; m_scan = true; return *this; }
	template <class C, typename T> timer_device &configure_scanline(void (C::*f)(timer_device &, s32), const char *n, T &&, int first, int inc) { return configure_scanline(f, n, "", first, inc); }
	template <class C> void set_callback(void (C::*f)(timer_device &, s32), const char *) { put(*this, f); }
	template <class C> timer_device &configure_periodic(void (C::*f)(timer_device &, s32), const char *, attotime p) { put(*this, f); m_period = p.ps; return *this; }
	template <class C> timer_device &configure_generic(void (C::*f)(timer_device &, s32), const char *) { put(*this, f); return *this; }
	void adjust(attotime d, s32 p = 0, attotime per = attotime::never) { m_t->adjust(d, p, per); } void reset() { m_t->adjust(attotime::never); }
	void tick(s32 p) { if (m_call) m_call(m_cast(m_base), m_mf, *this, p); }
	void device_start() override; void line(int l); /* the start of a scanline */
	device_t *m_base = nullptr; void *(*m_cast)(device_t *) = nullptr; void *m_mf[2]; void (*m_call)(void *, void *const *, timer_device &, s32) = nullptr;
	int m_first = 0, m_incr = 0; bool m_scan = false; s64 m_period = 0; emu_timer *m_t = nullptr; timer_device *m_nexts = nullptr;
};
extern const device_creator<timer_device> TIMER;
class input_merger_device : public device_t
{
public:
	input_merger_device(const machine_config &mc, const char *tag, device_t *o, u32 clk = 0);
	bool m_all = false, m_inv = false; void all(u32 n) { const bool a = (m_s & m_used) == m_used, b = (n & m_used) == m_used; m_s = n; if (a != b) m_o(b); } u32 m_used = 0; template <unsigned B> void in_w(int s) { if (m_inv) s = !s; if (m_all) { all((m_s & ~(1u << B)) | (u32(s & 1) << B)); return; } u32 n = (m_s & ~(1u << B)) | (u32(s & 1) << B); if ((n != 0) != (m_s != 0)) { m_s = n; m_o(n != 0); } m_s = n; } template <unsigned B> void in_set(u8 = 0) { in_w<B>(1); } template <unsigned B> void in_clear(u8 = 0) { in_w<B>(0); } devcb &output_handler() { return m_o; }
	void device_start() override { m_o.resolve(); } devcb m_o; u32 m_s = 0;
};
using input_merger_any_high_device = input_merger_device; extern const device_creator<input_merger_device> INPUT_MERGER_ANY_HIGH;
class input_merger_all_device : public input_merger_device { public: input_merger_all_device(const machine_config &mc, const char *tag, device_t *o, u32 clk = 0); };
extern const device_creator<input_merger_all_device> INPUT_MERGER_ALL_HIGH;
class input_merger_low_device : public input_merger_device { public: input_merger_low_device(const machine_config &mc, const char *tag, device_t *o, u32 clk = 0) : input_merger_device(mc, tag, o, clk) { m_inv = true; } };
extern const device_creator<input_merger_low_device> INPUT_MERGER_ANY_LOW; using input_merger_any_low_device = input_merger_low_device;

/* --- small memories ---------------------------------------------------------------- */
class nvram_device : public device_t
{ public: enum default_value { DEFAULT_ALL_0, DEFAULT_ALL_1, DEFAULT_RANDOM, DEFAULT_NONE }; nvram_device(const machine_config &mc, const char *tag, device_t *o, u32 clk = 0); nvram_device(const machine_config &mc, const char *tag, device_t *o, default_value v) : nvram_device(mc, tag, o) { m_v = v; } void device_post_config() override; default_value m_v = DEFAULT_ALL_0; template <typename... A> void set_custom_handler(A &&...) {} void set_base(void *, size_t) {} };
extern const device_creator<nvram_device> NVRAM;
/* serial EEPROMs: the 93Cxx family and Rohm's ER5911 */
class eeprom_serial_device : public device_t
{
public:
	eeprom_serial_device(const machine_config &mc, device_type t, const char *tag, device_t *o, int cells, int bits, int abits, bool er) : device_t(mc, t, tag, o, 0), m_cells(cells), m_bits(bits), m_abits(abits), m_er(er) {}
	eeprom_serial_device &default_data(const void *d, u32 n) { m_def = static_cast<const u8 *>(d); m_defn = n; return *this; } template <typename T> eeprom_serial_device &default_data(const T &d) { return default_data(d, sizeof d); } eeprom_serial_device &default_value(u32 v) { m_defv = v; return *this; } template <typename... A> eeprom_serial_device &erase_time(A &&...) { return *this; } template <typename... A> eeprom_serial_device &write_time(A &&...) { return *this; } eeprom_serial_device &enable_streaming() { m_stream = true; return *this; }
	u16 internal_read(offs_t a) { return u16(cell(a)); } void internal_write(offs_t a, u16 d) { set(a, d); } int do_read() { return m_state == 3 ? int(m_sh >> 31) : m_state == 1 && !m_er ? ready_read() : 1; } int ready_read(); s64 m_busy = 0; void busy(int us); void cs_write(int s); void clk_write(int s); void di_write(int s) { m_di = s & 1; }
	void device_start() override; u32 cell(u32 a) { a &= u32(m_cells - 1); return m_bits == 16 ? u32((m_data[2 * a] << 8) | m_data[2 * a + 1]) : m_data[a]; } void set(u32 a, u32 d) { a &= u32(m_cells - 1); if (m_bits == 16) { m_data[2 * a] = u8(d >> 8); m_data[2 * a + 1] = u8(d); } else m_data[a] = u8(d); }
	int m_cells, m_bits, m_abits; bool m_er, m_stream = false; const u8 *m_def = nullptr; u32 m_defn = 0, m_defv = ~0u; u8 *m_data = nullptr; int m_state = 0 /* reset, start, command, reading, data, done */, m_cs = 0, m_clk = 0, m_di = 0, m_n = 0; u32 m_acc = 0, m_sh = 0, m_addr = 0; bool m_lock = true, m_all = false; s64 m_cst = 0;
};
using eeprom_serial_er5911_device = eeprom_serial_device; using eeprom_serial_93cxx_device = eeprom_serial_device;
struct eeprom_creator { const char *n; int c, b, a; bool er; device_type_impl ty; template <typename T> eeprom_serial_device &operator()(machine_config &mc, T &&f) const { return make(mc, std::forward<T>(f)); }
	eeprom_serial_device &make(machine_config &mc, const char *tag) const { auto *d = new eeprom_serial_device(mc, ty, tag, mc.current_device(), c, b, a, er); mc.add(d); return *d; }
	template <class U, bool R> eeprom_serial_device &make(machine_config &mc, device_finder<U, R> &f) const { eeprom_serial_device &d = make(mc, f.finder_tag()); f.m_p = &d; return d; } };
extern const eeprom_creator EEPROM_ER5911_8BIT, EEPROM_ER5911_16BIT, EEPROM_93C46_16BIT, EEPROM_93C46_8BIT, EEPROM_93C56_16BIT, EEPROM_93C66_16BIT;

/* --- sound --------------------------------------------------------------------- */
class speaker_device : public device_t
{
public:
	speaker_device(const machine_config &mc, const char *tag, device_t *o, u32 clk = 0);
	speaker_device &front_center() { l = r = 1; return *this; } speaker_device &rear_center() { return front_center(); } speaker_device &front_left() { l = 1; r = 0; return *this; } speaker_device &front_right() { l = 0; r = 1; return *this; }
	float l = 1, r = 1;
};
extern const device_creator<speaker_device> SPEAKER;
class snd_device : public device_t /* a chip of synth.cpp */
{
public:
	snd_device(const machine_config &mc, device_type t, const char *tag, device_t *o, u32 clk, int kind, int outs) : device_t(mc, t, tag, o, clk), m_kind(kind), m_outs(outs) {}
	void device_start() override; void add_chip(const u8 *rom = nullptr, u32 len = 0, int opt = 0);
	void put(u32 reg, u32 data); virtual void set_output_gain(int o, float g);
	void device_reset() override;
	int m_kind, m_outs, m_id = -1; int m_opt = 0;
};
/* passes its inputs on: filters, mixers and the discrete circuits (as a gain of one) */
class pass_device : public device_t
{
public:
	pass_device(const machine_config &mc, const char *tag, device_t *o, u32 clk = 0);
	template <class T> pass_device(const machine_config &mc, const char *tag, device_t *o, const T &) : pass_device(mc, tag, o) { m_gain = 1.25f; /* Iron Horse's mixer */ }
	template <typename... A> pass_device &set_lowpass(A &&...) { return *this; } template <typename... A> pass_device &set_ac(A &&...) { return *this; } template <typename... A> pass_device &set_rc(A &&...) { return *this; } template <typename... A> void filter_rc_set_RC(A &&...) {}
	float m_gain = 1;
	enum { LOWPASS_3R = 0, LOWPASS_3R_VREF, LOWPASS_4R, HIGHPASS, AC };
	template <unsigned N> void write_line(int) {} void write(offs_t, u8) {} void flt_volume_set_volume(float) {} void set_gain(float) {}
	void filter_volume(float) {} void set_output_gain(int, float) {} template <typename... A> pass_device &opamp_sk_lowpass_setup(A &&...) { return *this; } template <typename... A> pass_device &opamp_mfb_lowpass_setup(A &&...) { return *this; } template <typename... A> pass_device &opamp_mfb_bandpass_setup(A &&...) { return *this; } template <typename... A> pass_device &opamp_sk_highpass_setup(A &&...) { return *this; }
};
#define CAP_P(x) (x)
#define CAP_N(x) (x)
#define CAP_U(x) (x)
#define RES_K(x) (x)
#define RES_M(x) (x)
#define RES_R(x) (x)
using filter_rc_device = pass_device; using filter_volume_device = pass_device; using discrete_device = pass_device; using discrete_sound_device = pass_device; using filter_biquad_device = pass_device;
extern const device_creator<pass_device> FILTER_RC, FILTER_VOLUME, DISCRETE, FILTER_BIQUAD;

class ym_timers /* the two timers of a Yamaha chip */
{
public:
	void init(device_t *d, void (*cb)(void *, int), void *arg);
	emu_timer *t[2];
};
class ym_device : public snd_device
{
public:
	using snd_device::snd_device;
	virtual void write(offs_t, u8) {} virtual u8 read(offs_t) { return 0; }
	devcb &irq_handler() { return m_irq; } u8 status() const { return m_status; }
	void device_start() override; void device_reset() override; void tick(s32 n); virtual void upd();
	virtual s64 period(int n) = 0; void run_timer(int n, bool on);
	template <typename... A> void set_dummy(A &&...) {}
	devcb m_irq{*this}; emu_timer *m_t[2] = {}; bool m_run[2] = {}; u8 m_status = 0, m_enable = 0, m_reg[256] = {}, m_addr = 0; bool m_line = false;
};
using ym_generic_device = ym_device;
class ym2610_device : public ym_device
{
public:
	ym2610_device(const machine_config &mc, const char *tag, device_t *o, u32 clk); ym2610_device(const machine_config &mc, device_type t, const char *tag, device_t *o, u32 clk, int b);
	void write(offs_t o, u8 d); u8 read(offs_t o); void device_start() override; void device_reset() override; s64 period(int n) override; void set_flags(int) {} void set_adpcm_banks(...) {}
	u8 status_hi(); u8 m_hi[0x30] = {}, m_eos = 0, m_fmask = 0xbf; bool m_up = false; s64 m_end[7] = {}; int m_b;
};
extern const device_creator<ym2610_device> YM2610;
class ym2610b_device : public ym2610_device { public: ym2610b_device(const machine_config &mc, const char *tag, device_t *o, u32 clk); };
extern const device_creator<ym2610b_device> YM2610B;
class namco_15xx_device : public snd_device /* eight voices of 32 steps, their registers in its RAM */
{
public:
	namco_15xx_device(const machine_config &mc, const char *tag, device_t *o, u32 clk);
	void set_voices(int n) { m_nv = n; } void device_start() override; void device_reset() override; void sound_enable_w(int s) { put(0x3ff, s ? 1 : 0); }
	u8 sharedram_r(offs_t o) { return m_r[o & 0x3ff]; } void sharedram_w(offs_t o, u8 d) { o &= 0x3ff; if (m_r[o] == d) return; m_r[o] = d; if (o < 0x40) put(o, d); } void namco_15xx_w(offs_t o, u8 d) { sharedram_w(o, d); }
	u8 m_r[0x400] = {}; int m_nv = 8;
};
extern const device_creator<namco_15xx_device> NAMCO_15XX;
class ym2203_device : public ym_device
{
public:
	ym2203_device(const machine_config &mc, const char *tag, device_t *o, u32 clk);
	void write(offs_t o, u8 d) { if (o & 1) data_w(d); else address_w(d); } void address_w(u8 d); void data_w(u8 d);
	void control_port_w(u8 d) { address_w(d); } void write_port_w(u8 d) { data_w(d); }
	u8 read(offs_t o) { return (o & 1) ? data_r() : status_r(); } u8 status_r() { return m_status & 3; } u8 data_r(); u8 read_port_r() { return data_r(); }
	devcb &port_a_read_callback() { return m_ar; } devcb &port_b_read_callback() { return m_br; } devcb &port_a_write_callback() { return m_aw; } devcb &port_b_write_callback() { return m_bw; }
	void device_start() override; s64 period(int n) override; void set_flags(int) {}
	devcb m_ar{*this}, m_br{*this}, m_aw{*this}, m_bw{*this}; int m_pre = 6;
};
class ym2151_device : public ym_device
{
public:
	ym2151_device(const machine_config &mc, const char *tag, device_t *o, u32 clk);
	void write(offs_t o, u8 d) { if (o & 1) data_w(d); else m_addr = d; } void register_w(u8 d) { m_addr = d; } void address_w(u8 d) { m_addr = d; } void data_w(u8 d);
	u8 read(offs_t o) { return (o & 1) ? (m_status & 3) : 0xff; } u8 status_r() { return m_status & 3; } devcb &port_write_handler() { return m_pw; } void reset_w(int s) { if (!s) reset(); }
	void device_start() override { ym_device::device_start(); m_pw.resolve(); } s64 period(int n) override; devcb m_pw{*this};
};
class ym3526_device : public ym_device
{
public:
	ym3526_device(const machine_config &mc, const char *tag, device_t *o, u32 clk);
	ym3526_device(const machine_config &mc, device_type t, const char *tag, device_t *o, u32 clk);
	void write(offs_t o, u8 d) { if (o & 1) data_w(d); else m_addr = d; } void address_w(u8 d) { m_addr = d; } void data_w(u8 d);
	void control_port_w(u8 d) { m_addr = d; } void write_port_w(u8 d) { data_w(d); }
	u8 read(offs_t) { return status_r(); } u8 status_r() { return u8((m_status & m_enable ? 0x80 : 0) | (m_status & 1 ? 0x40 : 0) | (m_status & 2 ? 0x20 : 0)) | 6; } s64 period(int n) override;
};
class ym3812_device : public ym3526_device { public: ym3812_device(const machine_config &mc, const char *tag, device_t *o, u32 clk); };
/* Y8950: an OPL and one ADPCM voice, whose end is worked out here */
class y8950_device : public ym3526_device
{
public:
	y8950_device(const machine_config &mc, const char *tag, device_t *o, u32 clk);
	void device_start() override; void device_reset() override; void write(offs_t o, u8 d) { if (o & 1) data_w(d); else m_addr = d; } void address_w(u8 d) { m_addr = d; } void data_w(u8 d); u8 status_r(); u8 read(offs_t o) { return o & 1 ? 0xff : status_r(); } void ended(s32); void irq(); void upd() override { irq(); }
	devcb &keyboard_write() { return m_k[0]; } devcb &keyboard_read() { return m_k[1]; } devcb &io_write() { return m_k[2]; } devcb &io_read() { return m_k[3]; } devcb_array<4> m_k{*this}; emu_timer *m_end = nullptr; u8 m_ad = 0x08, m_mask = 0; bool m_l2 = false;
};
extern const device_creator<y8950_device> Y8950;
class snkwave_device : public device_t { public: snkwave_device(const machine_config &mc, const char *tag, device_t *o, u32 clk = 0); void snkwave_w(offs_t, u8) {} }; /* not played */
extern const device_creator<snkwave_device> SNKWAVE;
/* YM2413: its registers and its instruments' ROM played by an OPL2 */
class ym2413_device : public ym3526_device
{
public:
	ym2413_device(const machine_config &mc, const char *tag, device_t *o, u32 clk);
	void device_reset() override; void write(offs_t o, u8 d) { if (o & 1) data_w(d); else m_addr = d; } void address_w(u8 d) { m_addr = d; } void data_w(u8 d);
	void inst(int ch); void key(int ch); const u8 *patch(int ch) const; u8 m_ri[9]; u8 r[0x40]; void drums(u8 d);
};
extern const device_creator<ym2413_device> YM2413; extern const device_creator<ym2203_device> YM2203; extern const device_creator<ym2151_device> YM2151; extern const device_creator<ym3526_device> YM3526; extern const device_creator<ym3812_device> YM3812;

enum { AY8910_LEGACY_OUTPUT = 1, AY8910_SINGLE_OUTPUT = 2, AY8910_DISCRETE_OUTPUT = 4, AY8910_RESISTOR_OUTPUT = 8, YM2149_PIN26_LOW = 16 };
class ay8910_device : public snd_device
{
public:
	ay8910_device(const machine_config &mc, const char *tag, device_t *o, u32 clk);
	void address_w(u8 d) { m_a = d & 15; } void data_w(u8 d); u8 data_r();
	void data_address_w(offs_t o, u8 d) { if (o & 1) address_w(d); else data_w(d); } void address_data_w(offs_t o, u8 d) { if (o & 1) data_w(d); else address_w(d); }
	void write_bc1_bc2(offs_t o, u8 d) { switch (o & 3) { case 0: address_w(d); break; case 1: break; case 2: data_w(d); break; default: address_w(d); } }
	void set_volume(int ch, int v) { put(0x100 | (ch & 3), u8(v)); } /* 0 to 100 */ void set_output_gain(int o, float g) override { for (int i = 0; i < 3; i++) if (o < 0 || o == i) set_volume(i, int(g * 100)); }
	void reset_w(u8 = 0) { device_reset(); } devcb &port_a_read_callback() { return m_ar; } devcb &port_b_read_callback() { return m_br; } devcb &port_a_write_callback() { return m_aw; } devcb &port_b_write_callback() { return m_bw; }
	void set_flags(int f) { m_flags = f; } template <typename... A> void set_resistors_load(A &&...) {} void device_start() override; void device_reset() override { snd_device::device_reset(); memset(m_r, 0, sizeof m_r); m_a = 0; }
	devcb m_ar{*this}, m_br{*this}, m_aw{*this}, m_bw{*this}; u8 m_a = 0, m_r[16] = {}; int m_flags = AY8910_LEGACY_OUTPUT;
};
using ym2149_device = ay8910_device; using ay8912_device = ay8910_device;
extern const device_creator<ay8910_device> AY8910, YM2149, AY8912;
class sn76489_device : public snd_device
{ public: sn76489_device(const machine_config &mc, const char *tag, device_t *o, u32 clk); void write(u8 d) { put(0, d); } devcb &ready_cb() { return m_rdy; } int ready_r() { return 1; } devcb m_rdy{*this}; };
class sn76489a_device : public sn76489_device { public: sn76489a_device(const machine_config &mc, const char *tag, device_t *o, u32 clk); };
using sn76496_device = sn76489a_device; using sn76496_base_device = sn76489_device;
extern const device_creator<sn76489_device> SN76489; extern const device_creator<sn76489a_device> SN76489A, SN76496;
class dac_8bit_r2r_device : public snd_device
{ public: dac_8bit_r2r_device(const machine_config &mc, const char *tag, device_t *o, u32 clk = 0); void write(u8 d) { put(0, d); } void data_w(u8 d) { put(0, d); } };
using dac_byte_interface = dac_8bit_r2r_device; extern const device_creator<dac_8bit_r2r_device> DAC_8BIT_R2R, MC1408;
class dac_word_interface : public snd_device { public: dac_word_interface(const machine_config &mc, const char *tag, device_t *o, u32 clk = 0); void write(u16 d) { data_w(d); } void data_w(u16 d) { const int v = int(d & 0x3ff) * 64 - 32768 + 32; put(0x100 | ((v >> 8) & 0xff), v & 0xff); } };
extern const device_creator<dac_word_interface> AD7533;
enum { msm5205_S96_3B = 0, msm5205_S48_3B, msm5205_S64_3B, msm5205_SEX_3B, msm5205_S96_4B, msm5205_S48_4B, msm5205_S64_4B, msm5205_SEX_4B };
class msm5205_device : public snd_device
{
public:
	enum { S96_3B = 0, S48_3B, S64_3B, SEX_3B, S96_4B, S48_4B, S64_4B, SEX_4B };
	msm5205_device(const machine_config &mc, const char *tag, device_t *o, u32 clk);
	void set_prescaler_selector(int s) { m_sel = s; } devcb &vck_legacy_callback() { return m_vck; } devcb &vck_callback() { return m_vck2; }
	void data_w(u8 d) { m_data = d; } void write_data(int d) { m_data = u8(d); } void reset_w(int s) { m_rst = s; } void playmode_w(int s) { m_sel = s; retune(); } void vclk_w(int s); void s1_w(int) {} void s2_w(int) {}
	void device_start() override; void device_reset() override { snd_device::device_reset(); m_data = 0; m_rst = 0; } void tick(s32); void retune(); void clock_changed() override { if (m_t) retune(); }
	devcb m_vck{*this}, m_vck2{*this}; int m_sel = 4; u8 m_data = 0; int m_rst = 0, m_vclk = 0; emu_timer *m_t = nullptr;
};
extern const device_creator<msm5205_device> MSM5205;
class okim6295_device : public snd_device
{
public:
	enum { PIN7_LOW = 0, PIN7_HIGH };
	void bank_w(u32 lo, u32 at) { if (at >= m_all) return; put(0x100 | (lo >> 16), at >> 16); if (!lo && m_whole != nullptr) m_rom = m_whole + at; } const u8 *m_whole = nullptr; u32 m_all = 0; /* 64 KB at least: what is from lo on in its 256 KB comes from there */
	okim6295_device(const machine_config &mc, const char *tag, device_t *o, u32 clk, int pin7);
	u8 read(); void write(u8 d); void set_pin7(int p) {} void set_rom_bank(int) {} void set_device_rom_tag(const char *t) { m_romtag = t; } template <class U, bool R> void set_device_rom_tag(const device_finder<U, R> &f) { m_romtag = f.finder_tag(); } const char *m_romtag = nullptr; void set_addrmap_(...) {} void device_start() override;
	int m_pin7; int m_cmd = -1; s64 m_until[4] = {}; const u8 *m_rom = nullptr; u32 m_len = 0;
};
extern const device_creator<okim6295_device> OKIM6295;
class vlm5030_device : public snd_device
{
public:
	vlm5030_device(const machine_config &mc, const char *tag, device_t *o, u32 clk);
	void data_w(u8 d) { put(0, d); m_latch = d; } void rst(int s) { put(1, s); m_rst = s; } void st(int s); void vcu(int s) { put(3, s); m_vcu = s; } int bsy(); void set_addrmap_(...) {} void device_start() override;
	u8 m_latch = 0; int m_rst = 0, m_vcu = 0, m_st = 0; s64 m_until = 0; const u8 *m_rom = nullptr; u32 m_len = 0; u16 m_hi = 0;
};
extern const device_creator<vlm5030_device> VLM5030;
class upd7759_device : public snd_device
{ public: upd7759_device(const machine_config &mc, const char *tag, device_t *o, u32 clk = 640000); void port_w(u8 d) { sim(0, d); put(0, d); } void start_w(int s) { sim(1, u8(s)); put(1, u8(s)); } void reset_w(int s) { sim(2, u8(s)); put(2, u8(s)); } int busy_r() { return sim(-1, 0); } void set_rom_bank(int b) { sim(3, u8(b)); put(3, u8(b)); }
	void device_start() override; void device_reset() override; int sim(int reg, u8 d); struct upd7759_t_ *m_sim = nullptr; const u8 *m_rom = nullptr; u32 m_len = 0; s64 m_at = 0; void set_start_delay(int) {} };
extern const device_creator<upd7759_device> UPD7759;
class k007232_device : public snd_device
{
public:
	k007232_device(const machine_config &mc, const char *tag, device_t *o, u32 clk); devcb::ref port_write() { return m_pw.bind(); }
	void write(offs_t o, u8 d) { if (o < 14) put(o, d); if (o == 12) m_pw(0, d); } u8 read(offs_t o) { if (o == 5 || o == 11) put(o, 0); return 0; }
	void set_volume(int c, int a, int b) { put(0x20 + c * 2, u8(a)); put(0x21 + c * 2, u8(b)); } void set_bank(int a, int b) { put(0x10, u8((a & 15) | (b << 4))); }
	void device_start() override; devcb m_pw{*this};
};
extern const device_creator<k007232_device> K007232;
class k053260_device : public snd_device
{
public:
	k053260_device(const machine_config &mc, const char *tag, device_t *o, u32 clk); devcb::ref sh1_cb() { return m_sh1.bind(); } devcb::ref sh2_cb() { return m_sh2.bind(); }
	u8 main_read(offs_t o) { return m_port[2 + (o & 1)]; } void main_write(offs_t o, u8 d) { m_port[o & 1] = d; } u8 read(offs_t o); void write(offs_t o, u8 d);
	void device_start() override; void device_reset() override; void pulse(s32); void arm(); /* the next of the pulses that MAME sends all the time */
	devcb m_sh1{*this}, m_sh2{*this}; u8 m_port[4] = {}, m_r[64] = {}; u8 m_key = 0; s64 m_until[4] = {}; u32 m_pos0 = 0; const u8 *m_rom = nullptr; u32 m_len = 0; emu_timer *m_t = nullptr;
};
extern const device_creator<k053260_device> K053260;
class k051649_device : public snd_device
{
public:
	k051649_device(const machine_config &mc, const char *tag, device_t *o, u32 clk);
	void k051649_waveform_w(offs_t o, u8 d) { m_w[o & 0x7f] = d; put(o, d); if (o >= 0x60) put(o + 0x20, d); } u8 k051649_waveform_r(offs_t o) { return m_w[o & 0x7f]; } void k051649_volume_w(offs_t o, u8 d) { put(0x110 + o, d); } void k051649_frequency_w(offs_t o, u8 d) { put(0x100 + o, d); } void k051649_keyonoff_w(u8 d) { put(0x118, d); }
	void k051649_test_w(u8) {} u8 k051649_test_r() { return 0xff; } void k052539_waveform_w(offs_t o, u8 d) { put(o, d); }
	u8 m_w[128] = {}; void scc_map(address_map &map);
};
extern const device_creator<k051649_device> K051649;
/* bass drum, snare, open and closed hi-hat: struck by a bit each */
class analog_drums_device : public snd_device
{ public: analog_drums_device(const machine_config &mc, const char *tag, device_t *o, u32 clk = 0); void write(u8 d) { if (d != m_v) { put(0, d); m_v = d; } } u8 m_v = 0; };
extern const device_creator<analog_drums_device> ANALOG_DRUMS;
#define SAMPLES_START_CB_MEMBER(n) void n()
/* sounds the driver has decoded, played at a rate; the files of MAME's samples are not */
class samples_device : public snd_device
{
public:
	samples_device(const machine_config &mc, const char *tag, device_t *o, u32 clk = 0); void set_channels(int) {} void set_samples_names(const char *const *) {} template <typename... A> void start(A &&...) {}
	void stop(int c) { if (m_id >= 0 && m_until[c & 3]) { m_until[c & 3] = 0; put(u32(c & 3), 255); } } bool playing(int c) const { return m_until[c & 3] > machine().time().ps; }
	template <class C> void set_samples_start_callback(void (C::*f)(), const char *) { m_obj = m_owner; m_f = reinterpret_cast<void (device_t::*)()>(f); }
	void start_raw(int c, const s16 *p, u32 n, u32 rate, bool loop = false); void device_start() override;
	device_t *m_obj = nullptr; void (device_t::*m_f)() = nullptr; s64 m_until[4] = {}; u8 m_slot = 0;
};
extern const device_creator<samples_device> SAMPLES;
/* Namco's CUS30: eight wave voices, their registers and waves in RAM the CPUs share */
class namco_cus30_device : public snd_device
{
public:
	namco_cus30_device(const machine_config &mc, const char *tag, device_t *o, u32 clk);
	void set_voices(int) {} void set_stereo(bool) {} void namcos1_cus30_w(offs_t o, u8 d); u8 namcos1_cus30_r(offs_t o) { return m_ram[o]; } void sound_enable_w(int s) { put(0x3ff, s); }
	void pacman_sound_w(offs_t, u8) {} void device_start() override; u8 *m_ram = nullptr;
};
extern const device_creator<namco_cus30_device> NAMCO_CUS30;
class namco_63701x_device : public snd_device
{ public: namco_63701x_device(const machine_config &mc, const char *tag, device_t *o, u32 clk); void write(offs_t o, u8 d); void device_start() override; int m_sel[2] = {}; };
extern const device_creator<namco_63701x_device> NAMCO_63701X;

extern "C" {
#include "mcs51.h"
struct i8048_state_S; struct m6502_s;
}
/* Z80 CTC: four counters or timers and their interrupts. */
struct z80_daisy_config { const char *devname; };
class z80ctc_device : public device_t
{
public:
	z80ctc_device(const machine_config &mc, const char *tag, device_t *o, u32 clk);
	devcb::ref intr_callback() { return m_intr.bind(); } template <int C> devcb::ref zc_callback() { return m_zc[C].bind(); }
	u8 read(offs_t o); void write(offs_t o, u8 d); void trg(int c, int s); void trg0(int s) { trg(0, s); } void trg1(int s) { trg(1, s); } void trg2(int s) { trg(2, s); } void trg3(int s) { trg(3, s); }
	int ack(); void reti(); int daisy_state() override { for (const ch &q : m_c) { if (q.irq & 2) return 1; if (q.irq & 1) return 2; } return 0; } bool daisy_served() override { for (const ch &q : m_c) if (q.irq & 2) return true; return false; } int daisy_ack() override { return ack(); } void daisy_reti() override { reti(); } void device_start() override; void device_reset() override; void fire(s32 c); void check(); s64 tick(int c) const { return s64(1e12 / m_clock * (m_c[c].mode & 0x20 ? 256 : 16)); }
	struct ch { u16 mode, tc, down; bool ext; u8 irq; /* 1: asked for, 2: being served */ } m_c[4] = {}; emu_timer *m_t[4] = {}; devcb m_intr{*this}; devcb_array<4> m_zc{*this}; u8 m_vec = 0;
};
extern const device_creator<z80ctc_device> Z80CTC;
/* Harris's speech chip, clocked by the program */
class hc55516_device : public snd_device
{ public: hc55516_device(const machine_config &mc, const char *tag, device_t *o, u32 clk); void digit_w(int s) { m_bit = s & 1; } void clock_w(int s); void device_reset() override; int m_bit = 0, m_clk = 0, m_sh = 0, m_syl = 0x3f, m_int = 0; };
extern const device_creator<hc55516_device> HC55516;

/* --- CPUs ------------------------------------------------------------------------- */
enum { Z80_BC = 0, Z80_DE, Z80_HL, Z80_SP, Z80_IM };
class z80_device : public cpu_device
{
public:
	z80_device(const machine_config &mc, const char *tag, device_t *o, u32 clk);
	z80_device(const machine_config &mc, device_type t, const char *tag, device_t *o, u32 clk);
	void run(int cy) override; void input(int line, int st) override; int left() override { return c.icount > 0 ? c.icount : 0; } void eat(int n) override { c.icount -= n; }
	u32 pc() override { return c.pc.w; } void bind_spaces() override; void device_reset() override; void device_start() override; void z80_set_cycle_tables(...) {} u32 state_int(int n) override { return n == 0 ? c.bc.w : n == 1 ? c.de.w : n == 2 ? c.hl.w : n == 4 ? c.im : c.sp.w; }
	/* a CPU whose ROM is encrypted: fills the opcodes (32 KB) from the ROM, and decrypts the data in place */
	void set_daisy_config(const struct z80_daisy_config *d) { m_daisy = d; } const struct z80_daisy_config *m_daisy = nullptr; device_t *m_chain[4] = {}; /* who interrupts, the one before the others first */
	/* the only driver with a refresh callback adds two fifths of a cycle there */
	struct m1cb { z80_device *d; template <typename... A> void set(A &&...) { d->m_m1 = 2; } }; m1cb refresh_cb() { return {this}; }
	u8 m_m1 = 0; z80_t c; const u8 **m_op = nullptr;
};
extern const device_creator<z80_device> Z80;
class m6809_base_device : public cpu_device
{
public:
	m6809_base_device(const machine_config &mc, device_type t, const char *tag, device_t *o, u32 clk, int div) : cpu_device(mc, t, tag, o, clk), m_div(div) {}
	bool bigend() const override { return true; } u32 cpu_clock() const override { return m_clock / m_div; } void bind_spaces() override; void device_reset() override; void input(int line, int st) override; virtual m6809_base &core() = 0;
	u32 pc() override { return core().pc(); } int left() override { return core().m_icount > 0 ? core().m_icount : 0; } void eat(int n) override { core().m_icount -= n; }
	int m_div; u8 m_hold = 0; void ack(int l);
};
class mc6809_device : public m6809_base_device
{ public: mc6809_device(const machine_config &mc, const char *tag, device_t *o, u32 clk); mc6809_device(const machine_config &mc, device_type t, const char *tag, device_t *o, u32 clk, int div); void device_start() override; void run(int n) override { c.run(n); } m6809_base &core() override { return c; } m6809_cpu c; };
class mc6809e_device : public mc6809_device { public: mc6809e_device(const machine_config &mc, const char *tag, device_t *o, u32 clk); };
class konami1_device : public mc6809_device { public: konami1_device(const machine_config &mc, const char *tag, device_t *o, u32 clk); void device_start() override { mc6809_device::device_start(); c.m_konami1 = true; } void set_encryption_boundary(u16 b) { c.m_k1_boundary = b; } };
class hd6309_device : public m6809_base_device
{ public: hd6309_device(const machine_config &mc, const char *tag, device_t *o, u32 clk); hd6309_device(const machine_config &mc, device_type t, const char *tag, device_t *o, u32 clk, int div); void device_start() override; void run(int n) override { c.run(n); } m6809_base &core() override { return c; } hd6309_cpu c; };
class hd6309e_device : public hd6309_device { public: hd6309e_device(const machine_config &mc, const char *tag, device_t *o, u32 clk); };
class konami_cpu_device : public m6809_base_device
{ public: konami_cpu_device(const machine_config &mc, const char *tag, device_t *o, u32 clk); devcb::ref line() { return m_lines.bind(); } void device_start() override; void run(int n) override { c.run(n); } m6809_base &core() override { return c; } konami_cpu c; devcb m_lines{*this}; };
extern const device_creator<konami_cpu_device> KONAMI;
#define HD6309_IRQ_LINE M6809_IRQ_LINE
#define HD6309_FIRQ_LINE M6809_FIRQ_LINE
#define KONAMI_IRQ_LINE M6809_IRQ_LINE
#define KONAMI_FIRQ_LINE M6809_FIRQ_LINE
extern const device_creator<mc6809_device> MC6809; extern const device_creator<mc6809e_device> MC6809E; extern const device_creator<konami1_device> KONAMI1; extern const device_creator<hd6309_device> HD6309; extern const device_creator<hd6309e_device> HD6309E;
class m6502_device : public cpu_device
{ public: m6502_device(const machine_config &mc, const char *tag, device_t *o, u32 clk); void run(int) override; void input(int, int) override; int left() override; void eat(int) override; u32 pc() override; void bind_spaces() override; void device_reset() override; void device_start() override; struct m6502_s *c = nullptr; };
extern const device_creator<m6502_device> M6502;
class m65c02_device : public m6502_device { public: enum { IRQ_LINE = 0, NMI_LINE = INPUT_LINE_NMI }; m65c02_device(const machine_config &mc, const char *tag, device_t *o, u32 clk); void device_start() override; };
extern const device_creator<m65c02_device> M65C02;
 enum { M6502_IRQ_LINE = 0, M6502_NMI_LINE = INPUT_LINE_NMI, W65C02_IRQ_LINE = 0 };
class i8751_device : public cpu_device
{
public:
	i8751_device(const machine_config &mc, const char *tag, device_t *o, u32 clk);
	template <int P> devcb &port_in_cb() { return m_in[P]; } template <int P> devcb &port_out_cb() { return m_out[P]; }
	u32 cpu_clock() const override { return m_clock / 12; } void run(int) override; void input(int, int) override; int left() override; void eat(int) override; u32 pc() override; void device_reset() override; void device_start() override; void bind_spaces() override;
	devcb_array<4> m_in{*this}, m_out{*this}; u32 m_romtop = 0x1000; mcs51_t *c = nullptr; u8 m_forced[4] = {0xff, 0xff, 0xff, 0xff}; void set_port_forced_input(int p, u8 d) { m_forced[p & 3] = d; }
};
using mcs51_cpu_device = i8751_device; using i8751_cpu_device = i8751_device;
extern const device_creator<i8751_device> I8751;
class mcs48_cpu_device : public cpu_device
{
public:
	mcs48_cpu_device(const machine_config &mc, const char *tag, device_t *o, u32 clk);
	devcb &p1_out_cb() { return m_p1; } devcb &p2_out_cb() { return m_p2; } devcb &p1_in_cb() { return m_i1; } devcb &p2_in_cb() { return m_i2; } devcb &t0_in_cb() { return m_t0; } devcb &t1_in_cb() { return m_t1; } devcb &bus_in_cb() { return m_b; } devcb &bus_out_cb() { return m_bo; } devcb &prog_out_cb() { return m_pr; }
	u32 cpu_clock() const override { return m_clock / 15; } void run(int) override; void input(int, int) override; int left() override { return m_ic > 0 ? m_ic : 0; } u32 pc() override; void device_reset() override; void device_start() override;
	template <typename T> void set_t0_clk_cb(T &&) {} void set_irq_hold(bool) {}
	devcb m_p1{*this}, m_p2{*this}, m_i1{*this}, m_i2{*this}, m_t0{*this}, m_t1{*this}, m_b{*this}, m_bo{*this}, m_pr{*this}; struct i8048_state_S *c = nullptr; u8 m_out[4] = { 0xff, 0xff, 0xff, 0xff }; int m_ic = 0; const u8 *m_rom = nullptr;
};
using i8039_device = mcs48_cpu_device; using i8049_device = mcs48_cpu_device; using i8749_device = mcs48_cpu_device;
#define MCS48_INPUT_IRQ 0
extern const device_creator<mcs48_cpu_device> I8039, I8049, I8749, I8035, I8048, I8748; using i8748_device = mcs48_cpu_device;
class m6800_cpu_device : public cpu_device
{
public:
	m6800_cpu_device(const machine_config &mc, const char *tag, device_t *o, u32 clk); m6800_cpu_device(const machine_config &mc, device_type t, const char *tag, device_t *o, u32 clk, int div, bool ram) : cpu_device(mc, t, tag, o, clk), m_div(div), m_iram(ram) {}
	bool bigend() const override { return true; } u32 cpu_clock() const override { return m_clock / m_div; } void run(int) override; void input(int, int) override; int left() override; void eat(int) override; u32 pc() override; void bind_spaces() override; void device_reset() override;
	struct m6800_cpu *c = nullptr; int m_div = 1; bool m_iram = false, m_ns = false; void set_ram_enable(bool e) { m_iram = e; } u8 m_hold = 0; u8 *m_ram = nullptr;
};
class m6802_cpu_device : public m6800_cpu_device { public: m6802_cpu_device(const machine_config &mc, const char *tag, device_t *o, u32 clk); };
class m6808_cpu_device : public m6800_cpu_device { public: m6808_cpu_device(const machine_config &mc, const char *tag, device_t *o, u32 clk); };
enum { M6800_IRQ_LINE = 0, M6802_IRQ_LINE = 0, M6808_IRQ_LINE = 0 }; extern const device_creator<m6800_cpu_device> M6800; extern const device_creator<m6802_cpu_device> M6802; extern const device_creator<m6808_cpu_device> M6808;
class m6801_cpu_device : public cpu_device
{
public:
	m6801_cpu_device(const machine_config &mc, const char *tag, device_t *o, u32 clk);
	devcb &in_p1_cb() { return m_in[0]; } devcb &in_p2_cb() { return m_in[1]; } devcb &in_p3_cb() { return m_in[2]; } devcb &in_p4_cb() { return m_in[3]; } devcb &out_p1_cb() { return m_out[0]; } devcb &out_p2_cb() { return m_out[1]; } devcb &out_p3_cb() { return m_out[2]; } devcb &out_p4_cb() { return m_out[3]; }
	bool bigend() const override { return true; } u32 cpu_clock() const override { return m_clock / 4; } void run(int) override; void input(int, int) override; int left() override; void eat(int) override; u32 pc() override; void bind_spaces() override; void device_reset() override; void device_start() override; void m6801_clock_serial() {}
	void m6801_io(address_map &) {} void hd63701v0_mem(address_map &) {} 
	devcb_array<4> m_in{*this}, m_out{*this}; hd63701_cpu *c = nullptr; u8 m_hold = 0; bool m_internal = false;
};
/* with its own ROM at f000 */
class hd63701v0_cpu_device : public m6801_cpu_device { public: hd63701v0_cpu_device(const machine_config &mc, const char *tag, device_t *o, u32 clk) : m6801_cpu_device(mc, tag, o, clk) { m_internal = true; } };
using m6803_cpu_device = m6801_cpu_device;
/* 63701Y0: 16 KB of ROM, 256 bytes of RAM and ports 5 to 7 */
class hd63701y0_cpu_device : public m6801_cpu_device
{
public:
	hd63701y0_cpu_device(const machine_config &mc, const char *tag, device_t *o, u32 clk); void bind_spaces() override; void device_start() override; u8 yr(u16 a); void yw(u16 a, u8 d);
	devcb &in_p5_cb() { return m_y[0]; } devcb &in_p6_cb() { return m_y[1]; } devcb &out_p5_cb() { return m_y[2]; } devcb &out_p6_cb() { return m_y[3]; } devcb &out_p7_cb() { return m_y[4]; }
	devcb_array<5> m_y{*this}; u8 m_ram2[256]; u8 m_yd[3] = {}, m_ydd[2] = {}, m_csr = 7;
};
extern const device_creator<hd63701y0_cpu_device> HD63701Y0;
class m6801u4_cpu_device : public m6801_cpu_device { public: u8 m_ram2[64] = {}; m6801u4_cpu_device(const machine_config &mc, const char *tag, device_t *o, u32 clk); void bind_spaces() override; };
extern const device_creator<m6801u4_cpu_device> M6801U4;
/* 8042, 8742 and their family */
class upi41_cpu_device : public cpu_device
{
public:
	upi41_cpu_device(const machine_config &mc, const char *tag, device_t *o, u32 clk); void bind_spaces() override; void device_start() override; void device_reset() override; void run(int n) override; void input(int, int) override {} int left() override; void eat(int) override; u32 pc() override;
	u32 cpu_clock() const override { return m_clock / 15; } u8 upi41_master_r(offs_t a); void upi41_master_w(offs_t a, u8 d);
	devcb &p1_in_cb() { return m_p[0]; } devcb &p2_in_cb() { return m_p[1]; } devcb &p1_out_cb() { return m_p[2]; } devcb &p2_out_cb() { return m_p[3]; } devcb &t0_in_cb() { return m_p[4]; } devcb &t1_in_cb() { return m_p[5]; } devcb &prog_out_cb() { return m_p[6]; }
	devcb_array<7> m_p{*this}; struct upi41_cpu *c = nullptr; u8 p1_r(offs_t = 0); u8 p2_r(offs_t = 0);
};
extern const device_creator<upi41_cpu_device> I8742, I8042, I8041A, I8041AH, I8042AH, I8742AH;
extern const device_creator<hd63701v0_cpu_device> HD63701V0; extern const device_creator<m6801_cpu_device> M6803, M6801;
/* 68000: mm/wide.cpp */
class m68000_device : public cpu_device
{
public:
	m68000_device(const machine_config &mc, const char *tag, device_t *o, u32 clk);
	void run(int) override; void input(int, int) override; int left() override; void eat(int) override; u32 pc() override; void bind_spaces() override; void device_reset() override; void device_start() override; void level();
	int m_lines = 0, m_hold = 0, m_ic = 0; bool m_run = false, m_010 = false;
#if MM_TWO_68K
	void use(); void *m_ctx = nullptr; struct mm_block_s **m_tab = nullptr; bool m_late = false, m_boot = false; u32 m_pc = 0;
#endif
};
extern const device_creator<m68000_device> M68000; class m68010_device : public m68000_device { public: m68010_device(const machine_config &mc, const char *tag, device_t *o, u32 clk) : m68000_device(mc, tag, o, clk) { m_010 = true; } }; extern const device_creator<m68010_device> M68010;
/* 68705P3, P5, U3, R3 and the mask parts of the family */
class m6805_hmos_device : public cpu_device
{
public:
	m6805_hmos_device(const machine_config &mc, device_type t, const char *tag, device_t *o, u32 clk, int kind) : cpu_device(mc, t, tag, o, clk), m_part(kind) {}
	devcb &porta_r() { return m_in[0]; } devcb &portb_r() { return m_in[1]; } devcb &portc_r() { return m_in[2]; } devcb &portd_r() { return m_in[3]; }
	devcb &porta_w() { return m_out[0]; } devcb &portb_w() { return m_out[1]; } devcb &portc_w() { return m_out[2]; } template <int N> devcb &portan_r() { return m_an[N]; }
	void pa_w(u8 d) { m_set[0] = d; } void pb_w(u8 d) { m_set[1] = d; } void pc_w(u8 d) { m_set[2] = d; } void pd_w(u8 d) { m_set[3] = d; } void timer_w(int s);
	void set_timer_divisor(unsigned d) { m_div = int(d); } void set_timer_external_source(bool e) { m_ext = e; }
	bool bigend() const override { return true; } u32 cpu_clock() const override { return m_clock / 4; } void run(int) override; void input(int, int) override; int left() override; void eat(int) override; u32 pc() override; void device_reset() override; void device_start() override;
	devcb_array<4> m_in{*this}, m_out{*this}, m_an{*this}; u8 m_set[4] = {0xff, 0xff, 0xff, 0xff}; int m_part, m_div = -1; bool m_ext = false, m_hold = false; struct m6805_cpu *c = nullptr;
};
#define MM_6805(cls, N, kind) class cls : public m6805_hmos_device { public: cls(const machine_config &mc, const char *tag, device_t *o, u32 clk); }; extern const device_creator<cls> N;
/* kind: 1 the small part (28 pins), 2 EPROM, 4 analogue inputs */
MM_6805(m68705p3_device, M68705P3, 3) MM_6805(m68705p5_device, M68705P5, 3) MM_6805(m68705u3_device, M68705U3, 2) MM_6805(m68705r3_device, M68705R3, 6) MM_6805(m6805p2_device, M6805P2, 1) MM_6805(m6805u2_device, M6805U2, 0) MM_6805(m6805r2_device, M6805R2, 4) MM_6805(m6805u3_device, M6805U3, 0) MM_6805(m6805r3_device, M6805R3, 4)
using m68705_device = m6805_hmos_device; using m68705p_device = m6805_hmos_device; using m68705u_device = m6805_hmos_device; using m68705r_device = m6805_hmos_device;
enum { M6805_IRQ_LINE = 0, M68705_IRQ_LINE = 0, M6805_INT_TIMER = 1, M68705_INT_TIMER = 1 };
class v30_device : public cpu_device
{
public:
	v30_device(const machine_config &mc, const char *tag, device_t *o, u32 clk);
	void run(int) override; void input(int, int) override; int left() override; void eat(int) override; u32 pc() override; void bind_spaces() override; void device_reset() override; void device_start() override; void space_changed(address_space *) override;
	class v30_cpu *c = nullptr; bool m_hold = false, m_bytes8 = false;
};
class i8088_device : public v30_device { public: i8088_device(const machine_config &mc, const char *tag, device_t *o, u32 clk); }; extern const device_creator<i8088_device> I8088;
extern const device_creator<v30_device> V30;
#define NEC_INPUT_LINE_POLL 20
enum { M68K_IRQ_1 = 1, M68K_IRQ_2, M68K_IRQ_3, M68K_IRQ_4, M68K_IRQ_5, M68K_IRQ_6, M68K_IRQ_7 };
struct h6280; struct mm_block_s;
class h6280_device : public cpu_device
{
public:
	h6280_device(const machine_config &mc, const char *tag, device_t *o, u32 clk);
	void run(int) override; void input(int, int) override; int left() override; void eat(int) override; u32 pc() override; void bind_spaces() override; void device_reset() override; void device_start() override; void space_changed(address_space *) override;
	template <typename... A> h6280_device &add_route(A &&...) { return *this; } /* its own sound: not used by these boards */
	devcb &port_in_cb() { return m_pi; } devcb &port_out_cb() { return m_po; } devcb m_pi{*this}, m_po{*this};
	struct h6280 *c = nullptr; mm_block_s **m_blk = nullptr;
};
extern const device_creator<h6280_device> H6280;
#define M6801_TIN_LINE 3
#define M6801_IRQ_LINE 0
