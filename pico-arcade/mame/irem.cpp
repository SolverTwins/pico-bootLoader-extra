// license:BSD-3-Clause
// copyright-holders:Couriersud
/***************************************************************************

    Irem M52/M62 sound hardware

***************************************************************************/

#include "emu.h"
#include "irem.h"
#include "synth.h"

#include "cpu/m6800/m6801.h"
#include "sound/discrete.h"
#include "speaker.h"


DEFINE_DEVICE_TYPE(IREM_M62_AUDIO,        m62_audio_device,        "m62_audio",        "Irem M62 Audio")

irem_audio_device::irem_audio_device(const machine_config &mconfig, device_type type, const char *tag, device_t *owner, uint32_t clock)
	: device_t(mconfig, type, tag, owner, clock)
	, m_cpu(*this, "iremsound")
	, m_adpcm1(*this, "msm1")
	, m_adpcm2(*this, "msm2")
	, m_ay_45L(*this, "ay_45l")
	, m_ay_45M(*this, "ay_45m")
	, m_drums(*this, "drums")
	, m_port1(0)
	, m_port2(0)
	, m_soundlatch(0)
	
{
}

m62_audio_device::m62_audio_device(const machine_config &mconfig, const char *tag, device_t *owner, uint32_t clock)
	: irem_audio_device(mconfig, IREM_M62_AUDIO, tag, owner, clock)
{
}

void irem_audio_device::device_start()
{
	if (m_drums) syn_lowpass(2600); /* what the mixer's capacitors leave */
	save_item(NAME(m_port1));
	save_item(NAME(m_port2));
	save_item(NAME(m_soundlatch));
}

//-------------------------------------------------
//  device_reset - device-specific reset
//-------------------------------------------------

void irem_audio_device::device_reset()
{
	m_port1 = 0; // ?
	m_port2 = 0; // ?
	m_soundlatch = 0;
	m_cpu->set_input_line(0, ASSERT_LINE);
}

/*************************************
 *
 *  External writes to the sound
 *  command register
 *
 *************************************/

void irem_audio_device::cmd_w(uint8_t data)
{
	m_soundlatch = data;
	if ((data & 0x80) == 0)
		m_cpu->set_input_line(0, ASSERT_LINE);
}


/*************************************
 *
 *  Sound latch read
 *
 *************************************/

uint8_t irem_audio_device::soundlatch_r()
{
	return m_soundlatch;
}

/*************************************
 *
 *  6803 output ports
 *
 *************************************/

void irem_audio_device::m6803_port1_w(uint8_t data)
{
	m_port1 = data;
}


void irem_audio_device::m6803_port2_w(uint8_t data)
{
	/* write latch */
	if ((m_port2 & 0x01) && !(data & 0x01))
	{
		/* control or data port? */
		if (m_port2 & 0x04)
		{
			/* PSG 0 or 1? */
			if (m_port2 & 0x08)
				m_ay_45M->address_w(m_port1);
			if (m_port2 & 0x10)
				m_ay_45L->address_w(m_port1);
		}
		else
		{
			/* PSG 0 or 1? */
			if (m_port2 & 0x08)
				m_ay_45M->data_w(m_port1);
			if (m_port2 & 0x10)
				m_ay_45L->data_w(m_port1);
		}
	}
	m_port2 = data;
}



/*************************************
 *
 *  6803 input ports
 *
 *************************************/

uint8_t irem_audio_device::m6803_port1_r()
{
	/* PSG 0 or 1? */
	if (m_port2 & 0x08)
		return m_ay_45M->data_r();
	if (m_port2 & 0x10)
		return m_ay_45L->data_r();
	return 0xff;
}


uint8_t irem_audio_device::m6803_port2_r()
{
	/*
	 * Pin21, 6803 (Port 21) tied with 4.7k to +5V
	 *
	 */
	//printf("port2 read\n"); // used by 10yard
	return 0x0;
}



/*************************************
 *
 *  AY-8910 output ports
 *
 *************************************/

void irem_audio_device::ay8910_45M_portb_w(uint8_t data)
{
	/* bits 2-4 select MSM5205 clock & 3b/4b playback mode */
	m_adpcm1->playmode_w((data >> 2) & 7);
	if (m_adpcm2 != nullptr)
		m_adpcm2->playmode_w(((data >> 2) & 4) | 3); /* always in slave mode */

	/* bits 0 and 1 reset the two chips */
	m_adpcm1->reset_w(data & 1);
	if (m_adpcm2 != nullptr)
		m_adpcm2->reset_w(data & 2);
}


void irem_audio_device::ay8910_45L_porta_w(uint8_t data)
{
	/*
	 *  45L 21 IOA0  ==> BD
	 *  45L 20 IOA1  ==> SD
	 *  45L 19 IOA2  ==> OH
	 *  45L 18 IOA3  ==> CH
	 *
	 */
	if (m_drums) m_drums->write(data & 0x0f);
#ifdef MAME_DEBUG
	if (data & 0x0f) popmessage("analog sound %x",data&0x0f);
#endif
}



/*************************************
 *
 *  Memory-mapped accesses
 *
 *************************************/

void irem_audio_device::sound_irq_ack_w(uint8_t data)
{
	if ((m_soundlatch & 0x80) != 0)
		m_cpu->set_input_line(0, CLEAR_LINE);
}


void irem_audio_device::m52_adpcm_w(offs_t offset, uint8_t data)
{
	if (offset & 1)
	{
		m_adpcm1->data_w(data);
	}
	if (offset & 2)
	{
		if (m_adpcm2 != nullptr)
			m_adpcm2->data_w(data);
	}
}


void irem_audio_device::m62_adpcm_w(offs_t offset, uint8_t data)
{
	msm5205_device *adpcm = (offset & 1) ? m_adpcm2.target() : m_adpcm1.target();
	if (adpcm != nullptr)
		adpcm->data_w(data);
}



/*************************************
 *
 *  Sound interfaces
 *
 *************************************/

/* complete address map verified from Moon Patrol/10 Yard Fight schematics */
/* large map uses 8k ROMs, small map uses 4k ROMs; this is selected via a jumper */
void irem_audio_device::m52_small_sound_map(address_map &map)
{
	map.global_mask(0x7fff);
	map(0x0000, 0x0fff).w(FUNC(irem_audio_device::m52_adpcm_w));
	map(0x1000, 0x1fff).w(FUNC(irem_audio_device::sound_irq_ack_w));
	map(0x2000, 0x7fff).rom();
}

void irem_audio_device::m52_large_sound_map(address_map &map)
{
	map(0x0000, 0x1fff).w(FUNC(irem_audio_device::m52_adpcm_w));
	map(0x2000, 0x3fff).w(FUNC(irem_audio_device::sound_irq_ack_w));
	map(0x4000, 0xffff).rom();
}


/* complete address map verified from Kid Niki schematics */
void irem_audio_device::m62_sound_map(address_map &map)
{
	map(0x0800, 0x0800).mirror(0xf7fc).w(FUNC(irem_audio_device::sound_irq_ack_w));
	map(0x0801, 0x0802).mirror(0xf7fc).w(FUNC(irem_audio_device::m62_adpcm_w));
	map(0x4000, 0xffff).rom();
}


/*
 * Original recordings:
 *
 * https://www.youtube.com/watch?v=Hr1wZpwP7R4
 *
 * This is not an original recording ("drums added")
 *
 * https://www.youtube.com/watch?v=aarl0xfBQf0
 *
 */

//-------------------------------------------------
// device_add_mconfig - add device configuration
//-------------------------------------------------

void m62_audio_device::device_add_mconfig(machine_config &config)
{
	/* basic machine hardware */
	m6803_cpu_device &cpu(M6803(config, m_cpu, XTAL(3'579'545))); /* verified on pcb */
	cpu.set_addrmap(AS_PROGRAM, &m62_audio_device::m62_sound_map);
	cpu.in_p1_cb().set(FUNC(m62_audio_device::m6803_port1_r));
	cpu.out_p1_cb().set(FUNC(m62_audio_device::m6803_port1_w));
	cpu.in_p2_cb().set(FUNC(m62_audio_device::m6803_port2_r));
	cpu.out_p2_cb().set(FUNC(m62_audio_device::m6803_port2_w));

	/* sound hardware */
	SPEAKER(config, "mono").front_center();

	AY8910(config, m_ay_45M, XTAL(3'579'545)/4); /* verified on pcb */
	m_ay_45M->set_flags(AY8910_RESISTOR_OUTPUT);
	m_ay_45M->set_resistors_load(2000.0, 2000.0, 2000.0);
	m_ay_45M->port_a_read_callback().set(FUNC(irem_audio_device::soundlatch_r));
	m_ay_45M->port_b_write_callback().set(FUNC(irem_audio_device::ay8910_45M_portb_w));
	m_ay_45M->add_route(0, "snd_nl", 1.0, 0);
	m_ay_45M->add_route(1, "snd_nl", 1.0, 1);
	m_ay_45M->add_route(2, "snd_nl", 1.0, 2);

	AY8910(config, m_ay_45L, XTAL(3'579'545)/4); /* verified on pcb */
	m_ay_45L->set_flags(AY8910_RESISTOR_OUTPUT);
	m_ay_45L->set_resistors_load(2000.0, 2000.0, 2000.0);
	m_ay_45L->port_a_write_callback().set(FUNC(irem_audio_device::ay8910_45L_porta_w));
	m_ay_45L->add_route(0, "snd_nl", 1.0, 3);
	m_ay_45L->add_route(1, "snd_nl", 1.0, 4);
	m_ay_45L->add_route(2, "snd_nl", 1.0, 5);

	MSM5205(config, m_adpcm1, 384_kHz_XTAL); // verified on PCB
	m_adpcm1->vck_callback().set_inputline(m_cpu, INPUT_LINE_NMI); // driven through NPN inverter
	m_adpcm1->vck_callback().append(m_adpcm2, FUNC(msm5205_device::vclk_w)); // the first MSM5205 clocks the second
	m_adpcm1->set_prescaler_selector(msm5205_device::S96_4B); // default to 4KHz, but can be changed at run time
	m_adpcm1->add_route(0, "snd_nl", 1.0, 6);

	MSM5205(config, m_adpcm2, 384_kHz_XTAL); // verified on PCB
	m_adpcm2->set_prescaler_selector(msm5205_device::SEX_4B); // default to 4KHz, but can be changed at run time, slave
	m_adpcm2->add_route(0, "snd_nl", 1.0, 7);

	/* the mixer: a plain one, its levels after the netlist's */
	FILTER_VOLUME(config, "snd_nl").add_route(ALL_OUTPUTS, "mono", 0.46);
	ANALOG_DRUMS(config, m_drums, 0).add_route(ALL_OUTPUTS, "mono", 0.5);
}

/* the older boards: Moon Patrol, Traverse USA and 10-Yard Fight */
DEFINE_DEVICE_TYPE(IREM_M52_SOUNDC_AUDIO, m52_soundc_audio_device, "m52_soundc_audio", "")
DEFINE_DEVICE_TYPE(IREM_M52_LARGE_AUDIO, m52_large_audio_device, "m52_large_audio", "")
m52_soundc_audio_device::m52_soundc_audio_device(const machine_config &mconfig, const char *tag, device_t *owner, uint32_t clock)
	: irem_audio_device(mconfig, IREM_M52_SOUNDC_AUDIO, tag, owner, clock)
{
}
m52_large_audio_device::m52_large_audio_device(const machine_config &mconfig, const char *tag, device_t *owner, uint32_t clock)
	: irem_audio_device(mconfig, IREM_M52_LARGE_AUDIO, tag, owner, clock)
{
}
void m52_soundc_audio_device::device_add_mconfig(machine_config &config)
{
	/* basic machine hardware */
	m6803_cpu_device &cpu(M6803(config, m_cpu, XTAL(3'579'545))); /* verified on pcb */
	cpu.set_addrmap(AS_PROGRAM, &m52_soundc_audio_device::m52_small_sound_map);
	cpu.in_p1_cb().set(FUNC(m52_soundc_audio_device::m6803_port1_r));
	cpu.out_p1_cb().set(FUNC(m52_soundc_audio_device::m6803_port1_w));
	cpu.in_p2_cb().set(FUNC(m52_soundc_audio_device::m6803_port2_r));
	cpu.out_p2_cb().set(FUNC(m52_soundc_audio_device::m6803_port2_w));

	/* sound hardware */
	SPEAKER(config, "mono").front_center();

	AY8910(config, m_ay_45M, XTAL(3'579'545)/4); /* verified on pcb */
	m_ay_45M->set_flags(AY8910_SINGLE_OUTPUT | AY8910_DISCRETE_OUTPUT);
	m_ay_45M->set_resistors_load(470, 0, 0);
	m_ay_45M->port_a_read_callback().set(FUNC(irem_audio_device::soundlatch_r));
	m_ay_45M->port_b_write_callback().set(FUNC(irem_audio_device::ay8910_45M_portb_w));
	m_ay_45M->add_route(ALL_OUTPUTS, "mono", 0.5);

	AY8910(config, m_ay_45L, XTAL(3'579'545)/4); /* verified on pcb */
	m_ay_45L->set_flags(AY8910_SINGLE_OUTPUT | AY8910_DISCRETE_OUTPUT);
	m_ay_45L->set_resistors_load(470, 0, 0);
	m_ay_45L->port_a_write_callback().set(FUNC(irem_audio_device::ay8910_45L_porta_w));
	m_ay_45L->add_route(ALL_OUTPUTS, "mono", 0.5);

	MSM5205(config, m_adpcm1, XTAL(384'000)); /* verified on pcb */
	m_adpcm1->vck_callback().set_inputline(m_cpu, INPUT_LINE_NMI); // driven through NPN inverter
	m_adpcm1->set_prescaler_selector(msm5205_device::S96_4B);      /* default to 4KHz, but can be changed at run time */
	m_adpcm1->add_route(ALL_OUTPUTS, "mono", 0.6);

}
void m52_large_audio_device::device_add_mconfig(machine_config &config)  /* 10 yard fight */
{
	/* basic machine hardware */
	m6803_cpu_device &cpu(M6803(config, m_cpu, XTAL(3'579'545))); /* verified on pcb */
	cpu.set_addrmap(AS_PROGRAM, &m52_large_audio_device::m52_large_sound_map);
	cpu.in_p1_cb().set(FUNC(m52_large_audio_device::m6803_port1_r));
	cpu.out_p1_cb().set(FUNC(m52_large_audio_device::m6803_port1_w));
	cpu.in_p2_cb().set(FUNC(m52_large_audio_device::m6803_port2_r));
	cpu.out_p2_cb().set(FUNC(m52_large_audio_device::m6803_port2_w));

	/* sound hardware */
	SPEAKER(config, "mono").front_center();

	AY8910(config, m_ay_45M, XTAL(3'579'545)/4); /* verified on pcb */
	m_ay_45M->set_flags(AY8910_SINGLE_OUTPUT | AY8910_DISCRETE_OUTPUT);
	m_ay_45M->set_resistors_load(470, 0, 0);
	m_ay_45M->port_a_read_callback().set(FUNC(irem_audio_device::soundlatch_r));
	m_ay_45M->port_b_write_callback().set(FUNC(irem_audio_device::ay8910_45M_portb_w));
	m_ay_45M->add_route(ALL_OUTPUTS, "mono", 0.80);

	AY8910(config, m_ay_45L, XTAL(3'579'545)/4); /* verified on pcb */
	m_ay_45L->set_flags(AY8910_SINGLE_OUTPUT | AY8910_DISCRETE_OUTPUT);
	m_ay_45L->set_resistors_load(470, 0, 0);
	m_ay_45L->port_a_write_callback().set(FUNC(irem_audio_device::ay8910_45L_porta_w));
	m_ay_45L->add_route(ALL_OUTPUTS, "mono", 0.80);

	MSM5205(config, m_adpcm1, 384_kHz_XTAL); // verified on PCB
	m_adpcm1->vck_callback().set_inputline(m_cpu, INPUT_LINE_NMI); // driven through NPN inverter
	m_adpcm1->vck_callback().append(m_adpcm2, FUNC(msm5205_device::vclk_w)); // the first MSM5205 clocks the second
	m_adpcm1->set_prescaler_selector(msm5205_device::S96_4B); // default to 4KHz, but can be changed at run time
	m_adpcm1->add_route(ALL_OUTPUTS, "mono", 0.80);

	MSM5205(config, m_adpcm2, 384_kHz_XTAL); // verified on PCB
	m_adpcm2->set_prescaler_selector(msm5205_device::SEX_4B); // default to 4KHz, but can be changed at run time, slave
	m_adpcm2->add_route(ALL_OUTPUTS, "mono", 0.80);
}
