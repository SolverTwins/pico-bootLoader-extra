// license:BSD-3-Clause
// copyright-holders:Aaron Giles
/***************************************************************************

    Midway MCR system

***************************************************************************/

#include "emu.h"
#include "mcr.h"

#define VERBOSE 0
#define LOG(x) do { if (VERBOSE) logerror x; } while (0)


/*************************************
 *
 *  Graphics declarations
 *
 *************************************/

const gfx_layout mcr_bg_layout =
{
	8,8,
	RGN_FRAC(1,2),
	4,
	{ STEP2(RGN_FRAC(1,2),1), STEP2(RGN_FRAC(0,2),1) },
	{ STEP8(0,2) },
	{ STEP8(0,16) },
	16*8
};


const gfx_layout mcr_sprite_layout =
{
	16,16, // mini-MAME: every other pixel of every other line, as the picture is shown at half its size
	RGN_FRAC(1,4),
	4,
	{ STEP4(0,1) },
	{ RGN_FRAC(0,4)+0, RGN_FRAC(1,4)+0, RGN_FRAC(2,4)+0, RGN_FRAC(3,4)+0, RGN_FRAC(0,4)+8, RGN_FRAC(1,4)+8, RGN_FRAC(2,4)+8, RGN_FRAC(3,4)+8,
		RGN_FRAC(0,4)+16, RGN_FRAC(1,4)+16, RGN_FRAC(2,4)+16, RGN_FRAC(3,4)+16, RGN_FRAC(0,4)+24, RGN_FRAC(1,4)+24, RGN_FRAC(2,4)+24, RGN_FRAC(3,4)+24 },
	{ STEP16(0,64) },
	32*32
};


/*************************************
 *
 *  Generic MCR CTC interface
 *
 *************************************/

const z80_daisy_config mcr_daisy_chain[] =
{
	{ "ctc" },
	{ nullptr }
};


/*************************************
 *
 *  Generic MCR machine initialization
 *
 *************************************/

void mcr_state::machine_start()
{

	save_item(NAME(m_mcr_cocktail_flip));
}


void mcr_state::machine_reset()
{
	/* reset cocktail flip */
	m_mcr_cocktail_flip = 0;
}


/*************************************
 *
 *  Generic MCR interrupt handler
 *
 *************************************/

TIMER_DEVICE_CALLBACK_MEMBER(mcr_state::mcr_interrupt)
{
	/* CTC line 2 is connected to VBLANK, which is once every 1/2 frame */
	/* for the 30Hz interlaced display (mini-MAME: here a frame is a field) */
	m_ctc->trg2(1);
	m_ctc->trg2(0);

	/* CTC line 3 is connected to 493, which is signalled once every */
	/* frame at 30Hz */
	m_field ^= 1;
	if (m_field)
	{
		m_ctc->trg3(1);
		m_ctc->trg3(0);
	}
}


/*************************************
 *
 *  NFL Football IPU board
 *
 *************************************/


