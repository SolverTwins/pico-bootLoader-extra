/* Devices of the second batch of programs (mm/more.cpp). */
/* the bus of Data East's encrypted 6502s: bits 5 and 6 of the opcodes swapped */
class deco_222_device : public m6502_device { public: using m6502_device::m6502_device; void bind_spaces() override; };
using deco_c10707_device = deco_222_device; extern const device_creator<deco_222_device> DECO_222, DECO_C10707;
/* DECO16: other vectors, and two input ports and one output port of its own */
class deco16_device : public m6502_device { public: using m6502_device::m6502_device; void bind_spaces() override; };
extern const device_creator<deco16_device> DECO16;
/* the RM-C3 palette: a palette with its own weights and start-up colours from PROMs */
class deco_rmc3_device : public palette_device
{
public:
	deco_rmc3_device(const machine_config &mc, const char *tag, device_t *o, u32 clk, u32 entries);
	void set_prom_region(const char *t) { m_reg = t; } template <typename T, typename F> void set_init(T &&, F, const char *) { m_doinit = true; }
	void palette_init_proms(deco_rmc3_device &) {} void device_start() override; void refresh() { for (u32 i = 0; i < m_entries; i++) palette_device::update(i); }
	const char *m_reg = nullptr; bool m_doinit = false;
};
extern const device_creator<deco_rmc3_device> DECO_RMC3;
extern const device_creator<dac_8bit_r2r_device> DAC08; using dac08_device = dac_8bit_r2r_device;
/* a mixer with a gain for each input: the gains are taken as they are when the game starts */
class mixer_device : public pass_device { public: mixer_device(const machine_config &mc, const char *tag, device_t *o, u32 clk = 0) : pass_device(mc, tag, o, clk) {} void set_output_gain(int, float) {} }; extern const device_creator<mixer_device> MIXER;
/* TMS32010 (mm/tms32010.cpp) */
class tms32010_device : public cpu_device
{ public: tms32010_device(const machine_config &mc, const char *tag, device_t *o, u32 clk); devcb &bio() { return m_bio; } u32 cpu_clock() const override { return m_clock / 4; } void run(int) override; void input(int, int) override; int left() override; void eat(int) override; u32 pc() override; void device_reset() override; void device_start() override; devcb m_bio{*this}; struct tms_core *c = nullptr; };
extern const device_creator<tms32010_device> TMS32010;
/* a CRT controller whose picture the driver knows already */
class mc6845_device : public device_t
{ public: mc6845_device(const machine_config &mc, const char *tag, device_t *o, u32 clk = 0); void address_w(u8) {} void register_w(u8) {} u8 register_r() { return 0; } template <typename T> void set_screen(T &&) {} void set_show_border_area(bool) {} void set_char_width(int) {} };
using hd6845s_device = mc6845_device; extern const device_creator<mc6845_device> MC6845, HD6845S, HD6845;
class msm5232_device : public snd_device
{ public: msm5232_device(const machine_config &mc, const char *tag, device_t *o, u32 clk); void set_capacitors(double, double, double, double, double, double, double, double) {} void write(offs_t o, u8 d) { if (o < 14) put(o, d); } devcb &gate() { return m_g; } devcb m_g{*this}; void set_output_gain(int o, float g) override { if (o == 0 || o == 4) put(0x20 + (o >> 2), u8(g * 255)); } };
extern const device_creator<msm5232_device> MSM5232;
/* a volume control of sixteen steps */
class ta7630_device : public device_t
{ public: ta7630_device(const machine_config &mc, const char *tag, device_t *o, u32 clk = 0); void set_device_volume(snd_device *d, u8 v) { d->set_output_gain(ALL_OUTPUTS, m_v[v & 15]); } void set_channel_volume(snd_device *d, u8 ch, u8 v) { d->set_output_gain(ch, m_v[v & 15]); }
	template <typename F> void set_device_volume(F &f, u8 v) { set_device_volume(static_cast<snd_device *>(f.target()), v); } template <typename F> void set_channel_volume(F &f, u8 ch, u8 v) { set_channel_volume(static_cast<snd_device *>(f.target()), ch, v); } float m_v[16]; };
extern const device_creator<ta7630_device> TA7630;
