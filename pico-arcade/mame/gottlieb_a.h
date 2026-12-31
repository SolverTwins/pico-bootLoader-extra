// license:BSD-3-Clause
// copyright-holders:Aaron Giles
/* Gottlieb's sound board, revision 1: a 6502 at 895 kHz, a RIOT, a DAC and, on
 * the machines that talk, a Votrax SC-01. From MAME 0.264's
 * src/mame/shared/gottlieb_a.cpp and src/devices/machine/mos6530.cpp (by Curt
 * Coder), with the board in one piece. The board of revision 2 is not here. */
#ifndef MAME_SHARED_GOTTLIEB_A_H
#define MAME_SHARED_GOTTLIEB_A_H
#pragma once
#include "cpu/m6502/m6502.h"
#include "sound/dac.h"

class votrax_part_device : public snd_device
{
public:
	votrax_part_device(const machine_config &mconfig, const char *tag, device_t *owner, u32 clock);
	void device_start() override; void device_reset() override;
	void write(u8 phone); void inflection_w(u8 d) { put(1, d & 3); } void speed_w(u8 d) { put(2, d); } int request() const { return m_ar; }
	void tick(s32 param);
	const u8 *m_table = nullptr; emu_timer *m_timer = nullptr; u8 m_phone = 0x3f; bool m_ar = true, m_commit = false; class gottlieb_sound_r1_device *m_board = nullptr;
};
DECLARE_DEVICE_TYPE(VOTRAX_PART, votrax_part_device)

class gottlieb_sound_r1_device : public device_t, public device_mixer_interface
{
public:
	gottlieb_sound_r1_device(const machine_config &mconfig, const char *tag, device_t *owner, u32 clock = 0);
	void write(u8 data);
	void nmi_update();
	u32 speech_clock() const { return m_speech; }
protected:
	gottlieb_sound_r1_device(const machine_config &mconfig, device_type type, const char *tag, device_t *owner, u32 clock);
	virtual void device_add_mconfig(machine_config &config) override;
	virtual void device_start() override;
	virtual void device_reset() override;
	void write_sync(s32 param);
	void timer_end(s32 param);
	u8 ram_r(offs_t offset); void ram_w(offs_t offset, u8 data);
	u8 riot_r(offs_t offset); void riot_w(offs_t offset, u8 data);
	void votrax_data_w(u8 data); void speech_clock_w(u8 data);
	void r1_map(address_map &map);
	void timer_go(u8 data); u8 timer_r(); void irq_update(); void edge();
	required_device<m6502_device> m_cpu; required_device<dac_8bit_r2r_device> m_dac; optional_device<votrax_part_device> m_votrax;
	bool m_talks = false; u32 m_speech = 422000;
	u8 m_ram[128], m_pa_in = 0xff, m_pa_out = 0, m_pa_ddr = 0, m_pb_out = 0, m_pb_ddr = 0, m_pa7 = 0, m_pa7_dir = 0, m_shift = 10; bool m_ie_timer = false, m_irq_timer = false, m_ie_edge = false, m_irq_edge = false, m_counting = true;
	emu_timer *m_timer = nullptr; s64 m_timeout = 0;
};
class gottlieb_sound_speech_r1_device : public gottlieb_sound_r1_device { public: gottlieb_sound_speech_r1_device(const machine_config &mconfig, const char *tag, device_t *owner, u32 clock = 0); };
class gottlieb_sound_speech_r1a_device : public gottlieb_sound_r1_device { public: gottlieb_sound_speech_r1a_device(const machine_config &mconfig, const char *tag, device_t *owner, u32 clock = 0); };
DECLARE_DEVICE_TYPE(GOTTLIEB_SOUND_REV1, gottlieb_sound_r1_device)
DECLARE_DEVICE_TYPE(GOTTLIEB_SOUND_SPEECH_REV1, gottlieb_sound_speech_r1_device)
DECLARE_DEVICE_TYPE(GOTTLIEB_SOUND_SPEECH_REV1A, gottlieb_sound_speech_r1a_device)
#endif
