// license:BSD-3-Clause
// copyright-holders:Aaron Giles, Curt Coder, Olivier Galibert
#include "emu.h"
#include "gottlieb_a.h"
#include "../mm/synth.h"
#include "../core/votrax.h"

#define SOUND1_CLOCK XTAL(3'579'545)

DEFINE_DEVICE_TYPE(VOTRAX_PART, votrax_part_device, "votrax", "Votrax SC-01-A")
DEFINE_DEVICE_TYPE(GOTTLIEB_SOUND_REV1, gottlieb_sound_r1_device, "gotsndr1", "Gottlieb Sound rev. 1")
DEFINE_DEVICE_TYPE(GOTTLIEB_SOUND_SPEECH_REV1, gottlieb_sound_speech_r1_device, "gotsndspr1", "Gottlieb Sound/Speech rev. 1")
DEFINE_DEVICE_TYPE(GOTTLIEB_SOUND_SPEECH_REV1A, gottlieb_sound_speech_r1a_device, "gotsndspr1a", "Gottlieb Sound/Speech rev. 1A")

/* --- the speech chip: here only its handshake; its voice is in core/votrax.h --- */
votrax_part_device::votrax_part_device(const machine_config &mconfig, const char *tag, device_t *owner, u32 clock) : snd_device(mconfig, VOTRAX_PART, tag, owner, clock, SYN_VOTRAX, 1) {}
void votrax_part_device::device_start()
{
	m_board = static_cast<gottlieb_sound_r1_device *>(m_owner);
	/* without its ROM (votrsc01a.zip) the game plays the same, and says nothing */
	if (memory_region *r = machine().root_device().memregion("sc01a")) { const u8 *b = r->base(); for (u32 i = 0; i < r->bytes(); i++) if (b[i]) { m_table = b; break; } }
	if (m_table) add_chip(m_table, 0x200, 0);
	m_timer = timer_alloc(FUNC(votrax_part_device::tick), this);
}
void votrax_part_device::device_reset() { if (m_id >= 0) snd_device::device_reset(); m_phone = 0x3f; m_ar = true; m_commit = false; m_timer->adjust(attotime::never); }
void votrax_part_device::write(u8 phone)
{
	m_phone = phone & 0x3f; m_ar = false; m_board->nmi_update();
	if (!m_commit) { m_commit = true; m_timer->adjust(attotime::from_ticks(72, m_board->speech_clock())); }
}
void votrax_part_device::tick(s32 param)
{
	if (m_commit)
	{
		m_commit = false; put(0, m_phone); const int d = m_table ? votrax_duration(votrax_row(m_table, m_phone)) : 24;
		m_timer->adjust(attotime::from_ticks(16 * (d * 4 + 1) * 4 * 9 + 2, m_board->speech_clock()));
	}
	else m_ar = true;
	m_board->nmi_update();
}

/* --- the board --- */
gottlieb_sound_r1_device::gottlieb_sound_r1_device(const machine_config &mconfig, const char *tag, device_t *owner, u32 clock) : gottlieb_sound_r1_device(mconfig, GOTTLIEB_SOUND_REV1, tag, owner, clock) {}
gottlieb_sound_r1_device::gottlieb_sound_r1_device(const machine_config &mconfig, device_type type, const char *tag, device_t *owner, u32 clock)
	: device_t(mconfig, type, tag, owner, clock), device_mixer_interface(mconfig, *this), m_cpu(*this, "audiocpu"), m_dac(*this, "dac"), m_votrax(*this, "votrax") {}
gottlieb_sound_speech_r1_device::gottlieb_sound_speech_r1_device(const machine_config &mconfig, const char *tag, device_t *owner, u32 clock) : gottlieb_sound_r1_device(mconfig, GOTTLIEB_SOUND_SPEECH_REV1, tag, owner, clock) { m_talks = true; }
gottlieb_sound_speech_r1a_device::gottlieb_sound_speech_r1a_device(const machine_config &mconfig, const char *tag, device_t *owner, u32 clock) : gottlieb_sound_r1_device(mconfig, GOTTLIEB_SOUND_SPEECH_REV1A, tag, owner, clock) { m_talks = true; }

void gottlieb_sound_r1_device::device_add_mconfig(machine_config &config)
{
	M6502(config, m_cpu, SOUND1_CLOCK/4); // the board can be set to /2 as well
	m_cpu->set_addrmap(AS_PROGRAM, &gottlieb_sound_r1_device::r1_map);
	MC1408(config, m_dac, 0).add_route(ALL_OUTPUTS, *this, m_talks ? 0.20 : 0.25);
	if (m_talks) VOTRAX_PART(config, m_votrax, 422000).add_route(ALL_OUTPUTS, *this, 0.80);
}
void gottlieb_sound_r1_device::r1_map(address_map &map)
{
	// A15 not decoded except in expansion socket
	map.global_mask(0x7fff);
	map.unmap_value_high();
	map(0x0000, 0x007f).mirror(0x0d80).rw(FUNC(gottlieb_sound_r1_device::ram_r), FUNC(gottlieb_sound_r1_device::ram_w));
	map(0x0200, 0x021f).mirror(0x0de0).rw(FUNC(gottlieb_sound_r1_device::riot_r), FUNC(gottlieb_sound_r1_device::riot_w));
	map(0x1000, 0x1000).mirror(0x0fff).w("dac", FUNC(dac_byte_interface::data_w));
	map(0x2000, 0x2000).mirror(0x0fff).w(FUNC(gottlieb_sound_r1_device::votrax_data_w));
	map(0x3000, 0x3000).mirror(0x0fff).w(FUNC(gottlieb_sound_r1_device::speech_clock_w));
	map(0x6000, 0x7fff).rom();
}
void gottlieb_sound_r1_device::device_start()
{
	memset(m_ram, 0, sizeof m_ram);
	m_timer = timer_alloc(FUNC(gottlieb_sound_r1_device::timer_end), this);
	m_shift = 10; m_counting = true; m_timer->adjust(attotime::from_ticks(256 << m_shift, SOUND1_CLOCK/4));
}
void gottlieb_sound_r1_device::device_reset() { m_pa_out = m_pa_ddr = m_pb_out = m_pb_ddr = 0; m_ie_timer = m_ie_edge = m_irq_edge = false; m_pa7_dir = 0; irq_update(); edge(); nmi_update(); }

void gottlieb_sound_r1_device::write(u8 data) { write_sync(data); } /* the board latches the edge, so nothing is lost between two of them */
void gottlieb_sound_r1_device::write_sync(s32 param)
{
	// write the command data to the low 6 bits, the low 4 bits are also NANDed together and go to PA7
	const u8 pa0_5 = ~param & 0x3f, pa7 = (param & 0x0f) != 0xf;
	m_pa_in = (m_pa_in & 0x40) | pa0_5 | (pa7 << 7); edge();
}
void gottlieb_sound_r1_device::votrax_data_w(u8 data) { if (m_talks) { m_votrax->inflection_w(data >> 6); m_votrax->write(~data & 0x3f); } }
void gottlieb_sound_r1_device::speech_clock_w(u8 data)
{
	if (!m_talks) return;
	if (data < 0x40) data = 0x40; // prevent negative clock values
	m_speech = 950000 + (data - 0xa0) * 5500; m_votrax->speed_w(data);
}
/* two things go to the NMI: the RIOT's PB7, upside down, and the speech chip's request */
void gottlieb_sound_r1_device::nmi_update()
{
	const u8 pb = (m_pb_out & m_pb_ddr) | (m_pb_ddr ^ 0xff);
	m_cpu->set_input_line(INPUT_LINE_NMI, (!BIT(pb, 7) || (m_talks && m_votrax->request())) ? ASSERT_LINE : CLEAR_LINE);
}

/* the RIOT */
u8 gottlieb_sound_r1_device::ram_r(offs_t offset) { return m_ram[offset & 0x7f]; }
void gottlieb_sound_r1_device::ram_w(offs_t offset, u8 data) { m_ram[offset & 0x7f] = data; }
void gottlieb_sound_r1_device::irq_update() { m_cpu->set_input_line(M6502_IRQ_LINE, ((m_ie_timer && m_irq_timer) || (m_ie_edge && m_irq_edge)) ? ASSERT_LINE : CLEAR_LINE); }
void gottlieb_sound_r1_device::edge()
{
	const u8 data = (m_pa_out & m_pa_ddr) | (m_pa_in & ~m_pa_ddr), state = BIT(data, 7);
	if ((m_pa7 ^ state) && !(m_pa7_dir ^ state) && !m_irq_edge) { m_irq_edge = true; irq_update(); }
	m_pa7 = state;
}
void gottlieb_sound_r1_device::timer_end(s32 param)
{
	if (m_counting) { m_timeout = machine().time().ps; m_irq_timer = true; irq_update(); }
	m_counting = false; m_timer->adjust(attotime::from_ticks(256, SOUND1_CLOCK/4));
}
void gottlieb_sound_r1_device::timer_go(u8 data) { m_counting = true; m_timer->adjust(attotime::from_ticks(1 + (u32(data) << m_shift), SOUND1_CLOCK/4)); }
u8 gottlieb_sound_r1_device::timer_r()
{
	const int shift = m_counting ? m_shift : 0; const s64 remain = s64(m_timer->remaining().as_ticks(u32(3579545 / 4))); const u8 val = u8(remain >> shift);
	return (remain & ((1 << shift) - 1)) ? val : u8(val - 1);
}
u8 gottlieb_sound_r1_device::riot_r(offs_t offset)
{
	offset &= 0x1f;
	if (offset & 4)
	{
		if (offset & 1) { const u8 d = (m_irq_timer ? 0x80 : 0) | (m_irq_edge ? 0x40 : 0); m_irq_edge = false; irq_update(); return d; }
		const u8 d = timer_r();
		if (m_timeout < machine().time().ps - 560000) { m_irq_timer = false; if (!m_counting) timer_go(d); } // it is not cleared when it is read as it is raised
		m_ie_timer = BIT(offset, 3); irq_update(); return d;
	}
	switch (offset & 3)
	{
	case 0: return (m_pa_out & m_pa_ddr) | (m_pa_in & ~m_pa_ddr);
	case 1: return m_pa_ddr;
	case 2: return (m_pb_out & m_pb_ddr) | ((0x7f | (m_talks && !m_votrax->request() ? 0 : 0x80)) & ~m_pb_ddr);
	default: return m_pb_ddr;
	}
}
void gottlieb_sound_r1_device::riot_w(offs_t offset, u8 data)
{
	offset &= 0x1f;
	if (offset & 4)
	{
		if (offset & 0x10) { static const u8 shifts[4] = {0, 3, 6, 10}; m_shift = shifts[offset & 3]; m_ie_timer = BIT(offset, 3); m_irq_timer = false; irq_update(); timer_go(data); }
		else { m_pa7_dir = BIT(offset, 0); m_ie_edge = BIT(offset, 1); irq_update(); edge(); }
		return;
	}
	switch (offset & 3)
	{
	case 0: m_pa_out = data; edge(); break;
	case 1: m_pa_ddr = data; edge(); break;
	case 2: m_pb_out = data; nmi_update(); break;
	default: m_pb_ddr = data; nmi_update(); break;
	}
}
