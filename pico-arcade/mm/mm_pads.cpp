/* The controllers onto the cabinet; see mm_pads.h. */
#include <string.h>
#include "mm_pads.h"

#include "mm.h"

/* A coin switch is a pulse: held this many frames. */
#define COIN_FRAMES 6

void mm_pads_reset(mm_pads_t *s)
{
    s->prev = s->prev2 = ~0u;
    s->select_used = s->select2_used = 1;
    s->coin = s->coin2 = 0;
    s->wait_release = 1;
}

uint32_t mm_pads_roles(uint32_t pad, int snes_layout)
{
    if (snes_layout)
        return pad;
    uint32_t r = pad & ~(uint32_t)(MM_PAD_A | MM_PAD_B | MM_PAD_Y);
    if (pad & MM_PAD_B)
        r |= MM_PAD_Y;
    if (pad & MM_PAD_A)
        r |= MM_PAD_B;
    if (pad & MM_PAD_Y)
        r |= MM_PAD_A;
    return r;
}

/* One player's buttons by role (mm_pads_roles()) to the cabinet's. */
static uint32_t player(uint32_t pad, int rapid, int rapid_phase)
{
    static const struct { uint32_t p, m; } t[] = {{MM_PAD_UP, MM_UP}, {MM_PAD_DOWN, MM_DOWN}, {MM_PAD_LEFT, MM_LEFT}, {MM_PAD_RIGHT, MM_RIGHT}, {MM_PAD_B, MM_B2}, {MM_PAD_A, MM_B3}, {MM_PAD_X, MM_B4}, {MM_PAD_L, MM_B5}, {MM_PAD_R, MM_B6}};
    uint32_t in = 0;
    for (auto &x : t)
        if (pad & x.p)
            in |= x.m;
    if ((pad & MM_PAD_Y) && (!rapid || rapid_phase))
        in |= MM_B1;
    return in;
}

uint32_t mm_pads_map(mm_pads_t *s, uint32_t p1, uint32_t p2, uint32_t g1, uint32_t g2, int rapid, int *settings,
                      int *fps)
{
    const uint32_t combo = MM_PAD_SELECT | MM_PAD_START;
    const uint32_t pushed = p1 & ~s->prev;
    s->frame++;
    *settings = (p1 & combo) == combo && (s->prev & combo) != combo;
    *fps = (p1 & MM_PAD_START) && (pushed & MM_PAD_A);

    if (p1 & MM_PAD_SELECT)
    {
        if (p1 & ~(uint32_t)MM_PAD_SELECT)
            s->select_used = 1;
    }
    else if (s->prev & MM_PAD_SELECT)
    {
        if (!s->select_used)
            s->coin = COIN_FRAMES;
        s->select_used = 0;
    }
    if (pushed & MM_PAD_COIN)
        s->coin = COIN_FRAMES;
    /* the second controller's SELECT: a coin in the second slot */
    if (p2 & MM_PAD_SELECT)
    {
        if (p2 & ~(uint32_t)MM_PAD_SELECT)
            s->select2_used = 1;
    }
    else if (s->prev2 & MM_PAD_SELECT)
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
        in |= MM_COIN;
    }
    if (s->coin2 > 0)
    {
        s->coin2--;
        in |= (uint32_t)MM_COIN << 16;
    }
    if (p1 & MM_PAD_SELECT)
        return in; /* a modifier combination, not game input */
    if (p2 & MM_PAD_SELECT)
        p2 = g2 = 0; /* the same on the second controller */

    const int rapid_phase = (s->frame & 4) != 0;
    if ((p1 & MM_PAD_START) && !(p1 & MM_PAD_A))
        in |= MM_START;
    if ((p2 & MM_PAD_START) || (p1 & MM_PAD_START2))
        in |= (uint32_t)MM_START << 16;
    /* while START is held, A toggles the frame rate: the face buttons, which
     * may play A on another role, do not play */
    if (p1 & MM_PAD_START)
        g1 &= ~(uint32_t)(MM_PAD_A | MM_PAD_B | MM_PAD_X | MM_PAD_Y);
    in |= player(g1, rapid, rapid_phase);
    in |= player(g2, rapid, rapid_phase) << 16;
    return in;
}
