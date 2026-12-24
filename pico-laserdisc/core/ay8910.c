/*
 * AY-3-8910 sound generator. See ay8910.h.
 *
 * The generators run in ticks of clock / 8: a tone output toggles every
 * `period` ticks (clock / (16 * period) Hz), the noise shift register and the
 * envelope step every 2 * `period` ticks. Each output sample is the average of
 * what it covers, then a DC blocker removes the offset of the chip's
 * unipolar output. The envelope follows MAME's ay8910.cpp (16-step chips).
 */
#include "ay8910.h"

#include <string.h>

#include "dl_port.h"

/* 3 dB per step, in Q15; level 0 is silent */
static const uint16_t vol_table[16] = {
    0, 182, 257, 364, 515, 728, 1029, 1456, 2059, 2912, 4118, 5793, 8192, 11585, 16384, 23170,
};

void ay_init(ay8910_t *ay, uint32_t clock, uint32_t samplerate)
{
    memset(ay, 0, sizeof(*ay));
    ay->tick_step = (uint32_t)((((uint64_t)clock / 8) << 16) / samplerate);
    ay->port_in[0] = ay->port_in[1] = 0xff;
    ay_reset(ay);
}

void ay_reset(ay8910_t *ay)
{
    uint8_t a = ay->port_in[0], b = ay->port_in[1];
    uint32_t step = ay->tick_step;
    memset(ay, 0, sizeof(*ay));
    ay->port_in[0] = a;
    ay->port_in[1] = b;
    ay->tick_step = step;
    ay->noise_lfsr = 1;
    ay->regs[7] = 0xff; /* everything off */
}

static const uint8_t reg_mask[16] = {
    0xff, 0x0f, 0xff, 0x0f, 0xff, 0x0f, 0x1f, 0xff, 0x1f, 0x1f, 0x1f, 0xff, 0xff, 0x0f, 0xff, 0xff,
};

static inline uint8_t env_shape_hold(const ay8910_t *ay)
{
    return (ay->regs[13] & 0x08) ? (ay->regs[13] & 0x01) : 1;
}
static inline uint8_t env_shape_alt(const ay8910_t *ay)
{
    return (ay->regs[13] & 0x08) ? (ay->regs[13] & 0x02) : ((ay->regs[13] & 0x04) != 0);
}

void ay_write(ay8910_t *ay, uint8_t reg, uint8_t value)
{
    reg &= 0x0f;
    ay->regs[reg] = value & reg_mask[reg];
    if (reg == 13)
    {
        ay->env_attack = (value & 0x04) ? 0x0f : 0x00;
        ay->env_holding = 0;
        ay->env_step = 0x0f;
        ay->env_count = 0;
        ay->env_level = (uint8_t)(ay->env_step ^ ay->env_attack);
    }
}

uint8_t ay_read(const ay8910_t *ay, uint8_t reg)
{
    reg &= 0x0f;
    if (reg == 14)
        return ay->port_in[0];
    if (reg == 15)
        return ay->port_in[1];
    return ay->regs[reg];
}

static inline uint16_t period(const ay8910_t *ay, int lo)
{
    uint16_t p = (uint16_t)(ay->regs[lo] | ((ay->regs[lo + 1] & 0x0f) << 8));
    return p ? p : 1;
}

static void DL_HOT(env_tick)(ay8910_t *ay)
{
    if (ay->env_holding)
        return;
    int8_t step = (int8_t)(ay->env_step - 1);
    if (step < 0)
    {
        if (env_shape_alt(ay))
            ay->env_attack ^= 0x0f;
        if (env_shape_hold(ay))
        {
            ay->env_holding = 1;
            step = 0;
        }
        else
        {
            step = 0x0f;
        }
    }
    ay->env_step = step;
    ay->env_level = (uint8_t)(step ^ ay->env_attack);
}

/* Channel by channel, the part of each sample a tone is high from the place of
 * its edges. Noise and envelope are looked at once a sample. */
void DL_HOT(ay_render)(ay8910_t *ay, int16_t *out, int n, int level)
{
    const uint8_t mix = ay->regs[7];
    const bool sounds = (ay->regs[8] | ay->regs[9] | ay->regs[10]) & 0x1f;
    const uint32_t step = ay->tick_step, full = step >> 8;
    const uint32_t np = (ay->regs[6] & 0x1f) ? (ay->regs[6] & 0x1f) * 2u : 2u;
    uint32_t ep = (uint32_t)(ay->regs[11] | (ay->regs[12] << 8));
    ep = ep ? ep * 2 : 2;
    while (n > 0)
    {
        const int m = n < 64 ? n : 64;
        uint32_t acc[64];
        uint8_t env[64], noise[64];
        if (sounds)
        {
            for (int i = 0; i < m; i++)
            {
                acc[i] = 0;
                ay->tick_frac += step;
                const uint32_t ticks = ay->tick_frac >> 16;
                ay->tick_frac &= 0xffff;
                ay->noise_count = (uint16_t)(ay->noise_count + ticks);
                while (ay->noise_count >= np)
                {
                    ay->noise_count = (uint16_t)(ay->noise_count - np);
                    const uint32_t bit = (ay->noise_lfsr ^ (ay->noise_lfsr >> 3)) & 1;
                    ay->noise_lfsr = (ay->noise_lfsr >> 1) | (bit << 16);
                }
                noise[i] = ay->noise_lfsr & 1;
                ay->env_count += ticks;
                while (ay->env_count >= ep)
                {
                    ay->env_count -= ep;
                    env_tick(ay);
                }
                env[i] = ay->env_level;
            }
            for (int c = 0; c < 3; c++)
            {
                const uint8_t v = ay->regs[8 + c] & 0x1f;
                if (!v)
                    continue;
                const uint32_t per = (uint32_t)period(ay, 2 * c) << 16;
                const bool always = (mix >> c) & 1, noisy = !((mix >> (c + 3)) & 1);
                uint32_t at = ay->tone_at[c];
                uint8_t high = ay->tone_out[c];
                const uint32_t vol = vol_table[v & 15];
                for (int i = 0; i < m; i++)
                {
                    uint32_t h = high ? step : 0;
                    at += step;
                    if (at >= per)
                    {
                        const uint32_t over = at - per;
                        h = high && over < step ? step - over : 0;
                        at = over;
                        high ^= 1;
                        while (at >= per)
                        {
                            h += high ? per : 0;
                            at -= per;
                            high ^= 1;
                        }
                        h += high ? at : 0;
                    }
                    if (noisy && !noise[i])
                        continue;
                    acc[i] += (always ? full : h >> 8) * (v & 0x10 ? vol_table[env[i]] : vol);
                }
                ay->tone_at[c] = at;
                ay->tone_out[c] = high;
            }
        }
        else if (!(ay->dc_x | (ay->dc_y >> 8)))
            return;
        for (int i = 0; i < m; i++)
        {
            const int32_t x = sounds ? (int32_t)((acc[i] / full) * (uint32_t)level >> 15) : 0;
            /* DC blocker, y = x - x1 + (1 - 1/256) * y1, y in Q8 */
            ay->dc_y += (x - ay->dc_x) * 256 - (ay->dc_y >> 8);
            ay->dc_x = x;
            const int32_t s = out[i] + (ay->dc_y >> 8);
            out[i] = (int16_t)(s > 32767 ? 32767 : s < -32768 ? -32768 : s);
        }
        out += m;
        n -= m;
    }
}
