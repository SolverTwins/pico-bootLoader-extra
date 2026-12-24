#include "psg.h"

#include <string.h>

#include "dl_port.h"

void psg_reset(psg_t *p, uint32_t clock, uint32_t rate)
{
    memset(p, 0, sizeof(*p));
    memset(p->vol, 15, 4);
    p->lfsr = 0x4000;
    p->step = (uint32_t)(((uint64_t)clock << 16) / 16 / rate);
}

void psg_write(psg_t *p, uint8_t v)
{
    if (v & 0x80)
        p->latch = (v >> 4) & 7;
    const int c = p->latch >> 1;
    if (p->latch & 1)
        p->vol[c] = v & 15;
    else if (c == 3)
    {
        p->noise = v & 7;
        p->lfsr = 0x4000;
    }
    else if (v & 0x80)
        p->period[c] = (uint16_t)((p->period[c] & 0x3f0) | (v & 15));
    else
        p->period[c] = (uint16_t)((p->period[c] & 15) | ((v & 0x3f) << 4));
}

void DL_HOT(psg_render)(psg_t *p, int16_t *out, int n, int level)
{
    static const uint16_t db[16] = {256, 203, 161, 128, 102, 81, 64, 51, 41, 32, 26, 20, 16, 13, 10, 0};
    if (p->vol[0] == 15 && p->vol[1] == 15 && p->vol[2] == 15 && p->vol[3] == 15)
        return;
    for (int i = 0; i < n; i++)
    {
        p->frac += p->step;
        const uint32_t ticks = p->frac >> 16;
        p->frac &= 0xffff;
        int32_t sum = 0;
        for (uint32_t t = 0; t < ticks; t++)
        {
            for (int c = 0; c < 3; c++)
                if (!p->count[c]--)
                {
                    p->count[c] = (uint16_t)((p->period[c] ? p->period[c] : 0x400) - 1);
                    p->out[c] ^= 1;
                }
            if (!p->ncount--)
            {
                p->ncount = (uint16_t)(((p->noise & 3) == 3 ? 2 * (p->period[2] ? p->period[2] : 0x400) : 32 << (p->noise & 3)) - 1);
                const uint32_t fb = p->noise & 4 ? (p->lfsr ^ (p->lfsr >> 1)) & 1 : p->lfsr & 1;
                p->lfsr = (p->lfsr >> 1) | (fb << 14);
                p->out[3] = p->lfsr & 1;
            }
            for (int c = 0; c < 4; c++)
                sum += p->out[c] ? db[p->vol[c]] : -(int)db[p->vol[c]];
        }
        int32_t s = out[i] + (ticks ? sum * (level >> 8) / (int32_t)ticks : 0);
        out[i] = (int16_t)(s > 32767 ? 32767 : s < -32768 ? -32768 : s);
    }
}
