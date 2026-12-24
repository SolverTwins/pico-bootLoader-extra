/*
 * The controllers onto the cabinet; see gr_input.h. After pico-1943's
 * c1943_input.c.
 */
#include "gr_input.h"

#include <string.h>

#include "gr.h"

/* A coin switch is a pulse: held this many frames. */
#define COIN_FRAMES 6

void gr_pads_reset(gr_pads_t *s)
{
    s->prev = s->prev2 = ~0u;
    s->select_used = s->select2_used = 1;
    s->coin = s->coin2 = 0;
    s->wait_release = 1;
}

int gr_pads_layout(int set)
{
    return set == GR_SET_DEVILW;
}

uint32_t gr_pads_roles(uint32_t pad, int snes_layout)
{
    if (snes_layout)
        return pad;
    uint32_t r = pad & ~(uint32_t)(GR_PAD_A | GR_PAD_B | GR_PAD_Y);
    if (pad & GR_PAD_B)
        r |= GR_PAD_Y;
    if (pad & GR_PAD_A)
        r |= GR_PAD_B;
    if (pad & GR_PAD_Y)
        r |= GR_PAD_A;
    return r;
}

/* One player's buttons by role (gr_pads_roles()) to the cabinet's. */
static uint32_t player(uint32_t pad, int rapid, int rapid_phase, int devilw)
{
    /* The shooters: power-up with button 1, shoot with 2, missile with 3; a
     * pad may have two buttons only, so shoot fires the missile as well.
     * Devil World: attack with 2, jump with 3, and 1 starts and takes the
     * power-up. */
    const uint32_t y = devilw ? GR_IN_B2 : GR_IN_B2 | GR_IN_B3;
    const uint32_t b = devilw ? GR_IN_B3 : GR_IN_B1;
    const uint32_t a = devilw ? GR_IN_B1 : GR_IN_B3;
    uint32_t in = 0;
    if (pad & GR_PAD_RIGHT)
        in |= GR_IN_RIGHT;
    if (pad & GR_PAD_LEFT)
        in |= GR_IN_LEFT;
    if (pad & GR_PAD_DOWN)
        in |= GR_IN_DOWN;
    if (pad & GR_PAD_UP)
        in |= GR_IN_UP;
    if ((pad & GR_PAD_Y) && (!rapid || rapid_phase))
        in |= y;
    if (pad & GR_PAD_B)
        in |= b;
    if (pad & (GR_PAD_A | GR_PAD_X))
        in |= a;
    return in;
}

uint32_t gr_pads_map(gr_pads_t *s, uint32_t p1, uint32_t p2, uint32_t g1, uint32_t g2, int rapid, int *settings,
                      int *fps)
{
    const uint32_t combo = GR_PAD_SELECT | GR_PAD_START;
    const uint32_t pushed = p1 & ~s->prev;
    s->frame++;
    *settings = (p1 & combo) == combo && (s->prev & combo) != combo;
    *fps = (p1 & GR_PAD_START) && (pushed & GR_PAD_A);

    if (p1 & GR_PAD_SELECT)
    {
        if (p1 & ~(uint32_t)GR_PAD_SELECT)
            s->select_used = 1;
    }
    else if (s->prev & GR_PAD_SELECT)
    {
        if (!s->select_used)
            s->coin = COIN_FRAMES;
        s->select_used = 0;
    }
    if (pushed & GR_PAD_COIN)
        s->coin = COIN_FRAMES;
    /* the second controller's SELECT: a coin in the second slot */
    if (p2 & GR_PAD_SELECT)
    {
        if (p2 & ~(uint32_t)GR_PAD_SELECT)
            s->select2_used = 1;
    }
    else if (s->prev2 & GR_PAD_SELECT)
    {
        if (!s->select2_used)
            s->coin2 = COIN_FRAMES;
        s->select2_used = 0;
    }
    s->prev = p1;
    s->prev2 = p2;

    if (s->wait_release)
    {
        s->wait_release = (p1 | p2) != 0;
        s->coin = s->coin2 = 0;
        return 0;
    }

    uint32_t in = 0;
    if (s->coin > 0)
    {
        s->coin--;
        in |= GR_IN_COIN1;
    }
    if (s->coin2 > 0)
    {
        s->coin2--;
        in |= GR_IN_COIN2;
    }
    if (p1 & GR_PAD_SELECT)
        return in; /* a modifier combination, not game input */
    if (p2 & GR_PAD_SELECT)
        p2 = g2 = 0; /* the same on the second controller */

    const int rapid_phase = (s->frame & 4) != 0;
    if ((p1 & GR_PAD_START) && !(p1 & GR_PAD_A))
        in |= GR_IN_START1;
    if ((p2 & GR_PAD_START) || (p1 & GR_PAD_START2))
        in |= GR_IN_START2;
    /* while START is held, A toggles the frame rate: the face buttons, which
     * may play A on another role, do not play */
    if (p1 & GR_PAD_START)
        g1 &= ~(uint32_t)(GR_PAD_A | GR_PAD_B | GR_PAD_X | GR_PAD_Y);
    in |= player(g1, rapid, rapid_phase, s->layout);
    in |= GR_IN_P2(player(g2, rapid, rapid_phase, s->layout));
    /* Devil World has no start buttons: button 1 starts */
    if (s->layout && (in & GR_IN_START1))
        in |= GR_IN_B1;
    if (s->layout && (in & GR_IN_START2))
        in |= GR_IN_P2(GR_IN_B1);
    return in;
}
