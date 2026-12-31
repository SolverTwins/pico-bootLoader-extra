// license:BSD-3-Clause
// copyright-holders:Derrick Renaud,Couriersud
/*************************************************************************

    audio/qix.cpp

*************************************************************************/

#include "emu.h"
#include "qix.h"

#include "cpu/m6800/m6800.h"
#include "machine/input_merger.h"
#include "sound/discrete.h"
#include "speaker.h"



/***************************************************************************
Audio handlers: a DAC, and for each side a volume of four resistors. All the
games here give the two of them once and for all, so one gain is enough.
***************************************************************************/

void qix_state::qix_dac_w(uint8_t data)
{
	m_discrete->data_w(128 + int((int(data) - 128) * m_volume));
}

void qix_state::qix_vol_w(uint8_t data)
{
	static const float ohm[4] = { 22250, 10250, 5850, 3550 }; float sum = 0;
	for (int side = 0; side < 2; side++)
	{
		float g = 0; for (int i = 0; i < 4; i++) if (BIT(data, side * 4 + i)) g += 1 / ohm[i];
		sum += g > 0 ? (1 / g) / (1 / g + 10000) : 1;
	}
	m_volume = sum / 2;
}


/*************************************
 *
 *  PIA handlers
 *
 *************************************/

void qix_state::sndpia_2_warning_w(uint8_t data)
{
	// this PIA is supposedly unused
}


TIMER_CALLBACK_MEMBER(qix_state::deferred_sndpia1_porta_w)
{
	m_sndpia1->porta_w(param);
}


void qix_state::sync_sndpia1_porta_w(uint8_t data)
{
	/* we need to synchronize this so the sound CPU doesn't drop anything important */
	machine().scheduler().synchronize(timer_expired_delegate(FUNC(qix_state::deferred_sndpia1_porta_w), this), data);
}



/*************************************
 *
 *  Audio CPU memory handlers
 *
 *************************************/

void qix_state::audio_map(address_map &map)
{
	map(0x2000, 0x2003).mirror(0x5ffc).rw(m_sndpia2, FUNC(pia6821_device::read), FUNC(pia6821_device::write));
	map(0x4000, 0x4003).mirror(0x3ffc).rw(m_sndpia1, FUNC(pia6821_device::read), FUNC(pia6821_device::write));
	map(0xd000, 0xffff).rom();
}




/*************************************
 *
 *  Machine drivers
 *
 *************************************/

void qix_state::qix_audio(machine_config &config)
{
	M6802(config, m_audiocpu, SOUND_CLOCK_OSC/2); /* 0.92 MHz */
	m_audiocpu->set_addrmap(AS_PROGRAM, &qix_state::audio_map);

	// DINT is connected to the data CPU's IRQ line
	INPUT_MERGER_ANY_HIGH(config, "dint").output_handler().set_inputline(m_maincpu, M6809_IRQ_LINE);

	// SINT is connected to the sound CPU's IRQ line
	INPUT_MERGER_ANY_HIGH(config, "sint").output_handler().set_inputline(m_audiocpu, M6802_IRQ_LINE);

	PIA6821(config, m_sndpia0);
	m_sndpia0->writepa_handler().set(FUNC(qix_state::sync_sndpia1_porta_w));
	m_sndpia0->writepb_handler().set(FUNC(qix_state::qix_vol_w));
	m_sndpia0->tspb_handler().set_constant(0xff);
	m_sndpia0->ca2_handler().set("sndpia1", FUNC(pia6821_device::ca1_w));
	m_sndpia0->cb2_handler().set(FUNC(qix_state::qix_flip_screen_w));
	m_sndpia0->irqa_handler().set("dint", FUNC(input_merger_device::in_w<0>));
	m_sndpia0->irqb_handler().set("dint", FUNC(input_merger_device::in_w<1>));

	PIA6821(config, m_sndpia1);
	m_sndpia1->writepa_handler().set("sndpia0", FUNC(pia6821_device::porta_w));
	m_sndpia1->writepb_handler().set(FUNC(qix_state::qix_dac_w));
	m_sndpia1->tspb_handler().set_constant(0);
	m_sndpia1->ca2_handler().set("sndpia0", FUNC(pia6821_device::ca1_w));
	m_sndpia1->irqa_handler().set("sint", FUNC(input_merger_device::in_w<0>));
	m_sndpia1->irqb_handler().set("sint", FUNC(input_merger_device::in_w<1>));

	PIA6821(config, m_sndpia2);
	m_sndpia2->writepa_handler().set(FUNC(qix_state::sndpia_2_warning_w));
	m_sndpia2->writepb_handler().set(FUNC(qix_state::sndpia_2_warning_w));
	m_sndpia2->ca2_handler().set(FUNC(qix_state::sndpia_2_warning_w));
	m_sndpia2->cb2_handler().set(FUNC(qix_state::sndpia_2_warning_w));

	SPEAKER(config, "lspeaker").front_left();
	SPEAKER(config, "rspeaker").front_right();

	DAC_8BIT_R2R(config, m_discrete, 0).add_route(ALL_OUTPUTS, "lspeaker", 0.5).add_route(ALL_OUTPUTS, "rspeaker", 0.5);
}

