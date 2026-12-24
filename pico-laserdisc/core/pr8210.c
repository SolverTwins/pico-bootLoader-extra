/* Pioneer PR-8210. The pulse timing follows MAME's ldpr8210.cpp (BSD-3-Clause,
 * Aaron Giles), what the commands do Hypseus' pr8210.cpp (GPL-2.0-or-later,
 * Matt Ownby). */
#include "pr8210.h"

#include <string.h>

void pr_reset(pr8210_t *p, ldplayer_t *ldp)
{
    memset(p, 0, sizeof(*p));
    p->ldp = ldp;
    p->accumulator = 0x5555;
    p->last = 0xffff;
}

static void command(pr8210_t *p, unsigned c)
{
    static const int8_t digit[32] = {[1] = 1, [0x11] = 2, [9] = 3, [0x19] = 4, [5] = 5,
                                     [0x15] = 6, [0x0d] = 7, [0x1d] = 8, [3] = 9, [0x13] = 10};
    ldplayer_t *l = p->ldp;
    if (digit[c])
    {
        if (p->seeking && p->digits < 5)
        {
            p->number = p->number * 10 + (uint32_t)digit[c] - 1;
            p->digits++;
        }
        return;
    }
    switch (c)
    {
    case 0x14: ldp_play(l); break;
    case 0x04: ldp_step(l, 1); break;
    case 0x12: ldp_step(l, -1); break;
    case 0x0a: ldp_pause(l); break;
    case 0x0e: l->audio1 = !l->audio1; break;
    case 0x16: l->audio2 = !l->audio2; break;
    case 0x1a: /* seek, the number, seek */
        if (!p->seeking || !p->digits)
        {
            p->seeking = 1;
            p->number = 0;
            break;
        }
        ldp_search(l, p->number);
        p->number = 0;
        p->digits = 0;
        break;
    default:
        break;
    }
}

void pr_wire(pr8210_t *p, int level, uint64_t us)
{
    const int was = p->wire;
    p->wire = (uint8_t)level;
    if (!level || was)
        return;
    const uint64_t delta = us - p->last_edge;
    p->last_edge = us;
    if (us - p->first_edge > 25319 || delta > 9002)
    {
        p->first_edge = us;
        p->accumulator = 0x5555;
    }
    p->accumulator = (p->accumulator << 1) | (delta >= 1319);
    if ((p->accumulator & 0x383) != 0x80)
        return;
    unsigned c = (p->accumulator >> 2) & 0x1f;
    /* games send every command twice, to be sure */
    const bool again = c == p->last && us - p->last_command < 101275;
    p->last_command = us;
    p->first_edge = us - 25320;
    if (again)
        return;
    p->last = c;
    command(p, c);
}

uint32_t pr_code(const pr8210_t *p)
{
    const ldplayer_t *l = p->ldp;
    if (l->state != LDP_PLAYING && l->state != LDP_PAUSED)
        return 0;
    uint32_t f = l->frame, v = 0;
    for (int i = 0; i < 5; i++, f /= 10)
        v |= (f % 10) << (4 * i);
    return 0xf80000 | v;
}
