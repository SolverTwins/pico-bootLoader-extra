// license:BSD-3-Clause
// copyright-holders:Aaron Giles
/* Sega System 16A and 16B after MAME's segas16a, segas16b, segaic16, sega16sp and 315_5195.
 * What is drawn is worked out line by line, straight from the tile RAM and the sprite list,
 * instead of through tilemaps and a bitmap of sprites. The protected CPUs (FD1089, FD1094)
 * are not here: the sets are those that need none. */
#pragma once
#include "emu.h"

class s16_mapper_device;
class s16_upd_device;
class segas16_state : public driver_device
{
public:
	segas16_state(const machine_config &mconfig, device_type type, const char *tag) : driver_device(mconfig, type, tag)
		, m_maincpu(*this, "maincpu"), m_soundcpu(*this, "soundcpu"), m_mcu(*this, "mcu"), m_n7751(*this, "n7751"), m_screen(*this, "screen"), m_palette(*this, "palette"), m_gfxdecode(*this, "gfxdecode")
		, m_ym(*this, "ymsnd"), m_ym2413(*this, "ym2413"), m_upd(*this, "upd"), m_mapper(*this, "mapper"), m_soundlatch(*this, "soundlatch"), m_ppi(*this, "i8255"), m_dac(*this, "dac"), m_nvram(*this, "nvram")
		, m_paletteram(*this, "paletteram"), m_tileram(*this, "tileram"), m_textram(*this, "textram"), m_spriteram(*this, "sprites"), m_workram(*this, "workram"), m_soundbank(*this, "soundbank") {}

	void system16a(machine_config &config); void system16a_no7751(machine_config &config); void system16a_i8751(machine_config &config);
	void system16b(machine_config &config); void system16b_i8751(machine_config &config); void system16b_5797(machine_config &config); void tturf(machine_config &config); void system16c(machine_config &config); void atomicp(machine_config &config);
	void init_16a(); void init_generic_5521(); void init_generic_5358(); void init_generic_5358_small(); void init_generic_5704(); void init_generic_5797(); void init_timescan_5358_small(); void init_passshtj_5358(); void init_generic_korean(); void init_snapper(); void init_tturf_5704();
	void memory_mapper(s16_mapper_device &m, int index);
	void upd_nmi(int state); void set_enable(int v); void set_bank(int n, int v);

protected:
	virtual void machine_start() override; virtual void machine_reset() override; virtual void video_start() override;

private:
	enum board { B_NONE, B_5358_SMALL, B_5358, B_5521, B_5704, B_5797, B_KOREAN };
	void base(machine_config &config, bool a);
	void init_generic(board b);
	void paletteram_w(offs_t offset, u16 data, u16 mem_mask);
	/* 16A */
	void misc_control_w(u8 data); void tilemap_sound_w(u8 data); u16 io_a_r(offs_t offset); void io_a_w(offs_t offset, u16 data, u16 mem_mask); u8 sound_data_r();
	void n7751_command_w(u8 data); void n7751_control_w(u8 data); u8 n7751_rom_r(); u8 n7751_p2_r(); void n7751_p2_w(u8 data); void n7751_prog_w(int state);
	void mcu_control_w(u8 data); void mcu_io_w(offs_t offset, u8 data); u8 mcu_io_r(offs_t offset); void mcu_vblank_w(int state); void ppi_sync(s32 param);
	/* 16B */
	u16 io_b_r(offs_t offset); void io_b_w(offs_t offset, u16 data, u16 mem_mask); u16 passshtj_io_r(offs_t offset);
	void bank_5704_w(offs_t offset, u16 data, u16 mem_mask); u16 math_5797_r(offs_t offset); void math_5797_w(offs_t offset, u16 data, u16 mem_mask); u16 cmp2_r(offs_t offset); void cmp2_w(offs_t offset, u16 data, u16 mem_mask);
	void upd_control_w(u8 data); u8 upd_status_r(); void atomicp_sound_w(offs_t offset, u16 data, u16 mem_mask); void atomicp_irq(s32); void latch(s32); void spin_68k_w(u8 data); void tturf_vblank(int state); void spin_end(s32) { m_maincpu->resume(0); }

	void map_a(address_map &map); void map_b(address_map &map); void map_c(address_map &map);
	void sound_map_a(address_map &map); void sound_port_a(address_map &map); void sound_port_a_no(address_map &map); void sound_map_b(address_map &map); void sound_port_b(address_map &map);
	void mcu_map_a(address_map &map); void mcu_map_b(address_map &map);

	u32 screen_update(screen_device &screen, bitmap_ind16 &bitmap, const rectangle &cliprect);
	void layer(int which, int y, int x0, int x1, u16 *d, u8 *p); void text(int y, int x0, int x1, u16 *d, u8 *p); void sprites_a(int y0, int y1, int cx, int cw); void sprites_b(int y0, int y1, int cx, int cw);

	required_device<m68000_device> m_maincpu; optional_device<z80_device> m_soundcpu; optional_device<i8751_device> m_mcu; optional_device<mcs48_cpu_device> m_n7751; required_device<screen_device> m_screen; required_device<palette_device> m_palette; required_device<gfxdecode_device> m_gfxdecode;
	optional_device<ym2151_device> m_ym; optional_device<ym2413_device> m_ym2413; optional_device<s16_upd_device> m_upd; optional_device<s16_mapper_device> m_mapper; optional_device<generic_latch_8_device> m_soundlatch; optional_device<i8255_device> m_ppi; optional_device<dac_byte_interface> m_dac; optional_device<nvram_device> m_nvram;
	required_shared_ptr<u16> m_paletteram, m_tileram, m_textram, m_spriteram, m_workram; optional_memory_bank m_soundbank;

	board m_board = B_NONE; bool m_isa = false, m_alt = false, m_noblank = false, m_passj = false;
	struct regs { u16 x[4], y[4], pages[4]; u8 bank[2], enable, colscroll, rowscroll; } m_r = {}; /* what the picture depends on, but for the RAM */
	u8 m_sbank[16] = {}; u8 m_norm[32], m_dark[32], m_light[32]; u16 *m_sline = nullptr; const u16 *m_srom = nullptr; int m_sbanks = 0;
	emu_timer *m_latch = nullptr, *m_snd = nullptr; int m_div = 0, m_cnt = 0;
	u8 m_vctl = 0, m_mctl = 0, m_cmd = 0, m_prog = 1, m_op = 0, m_p2 = 0; u32 m_adr = 0;
	u16 m_mul[2] = {}; struct cmp { u16 r[16]; u8 bit; void exec(bool h); u16 read(offs_t o); void write(offs_t o, u16 d, u16 m); } m_cmp[2] = {};
	const u8 *m_snddata = nullptr, *m_sndrom = nullptr; u32 m_sndlen = 0;
};

/* 315-5195: puts everything in its place */
class s16_mapper_device : public device_t
{
public:
	s16_mapper_device(const machine_config &mc, const char *tag, device_t *o, u32 clk = 0);
	u8 read(offs_t offset); void write(offs_t offset, u8 data); u8 pread(); void pwrite(u8 data);
	devcb &pbf() { return m_pbf; } devcb &mcu_int() { return m_mint; }
	void rom(u32 at, u32 len, u32 mirror, u32 rgn); void ram(u32 at, u32 len, u32 mirror, void *p); address_map_entry &spot(u32 at, u32 len, u32 mirror);
	void device_start() override; void device_reset() override;
private:
	void update(); void to_sound(s32 d); void from_sound(s32 d); u16 open_bus();
	devcb m_pbf{*this}, m_mint{*this}; address_space *m_sp = nullptr; m68000_device *m_cpu = nullptr; memory_region *m_rom = nullptr; address_map_entry *m_all[14] = {}; int m_used = 0, m_idx = 0;
	u8 m_regs[0x20] = {}; u8 m_to = 0, m_from = 0; bool m_rec = false;
};
extern const device_creator<s16_mapper_device> S16_MAPPER;

/* uPD7759 fed by the sound CPU, byte by byte: worked out here and played as a DAC */
class s16_upd_device : public dac_8bit_r2r_device
{
public:
	s16_upd_device(const machine_config &mc, const char *tag, device_t *o, u32 clk = 640000);
	devcb &drq() { return m_drqcb; } void port_w(u8 d) { m_fifo = d; } void md_w(int s); void reset_w(int s); int busy_r() { return m_state == 0; }
	void device_start() override; void device_reset() override;
private:
	void step(s32); void nibble(int n); void silence();
	devcb m_drqcb{*this}; emu_timer *m_t = nullptr; u8 m_fifo = 0, m_reset = 1, m_md = 1, m_state = 0, m_drq = 0, m_post = 0, m_last = 0, m_head = 0, m_rate = 0, m_first = 0, m_data = 0; int m_left = 0, m_postclk = 0, m_nib = 0, m_rep = 0, m_ad = 0, m_smp = 0;
};
extern const device_creator<s16_upd_device> S16_UPD;
