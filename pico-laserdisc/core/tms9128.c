#include "tms9128.h"

#include <string.h>

#include "dl_port.h"

/* the usual RGB values of the family's colours */
const uint8_t tms_rgb[16][3] = {
    {0, 0, 0}, {0, 0, 0}, {33, 200, 66}, {94, 220, 120}, {84, 85, 237}, {125, 118, 252}, {212, 82, 77}, {66, 235, 245},
    {252, 85, 84}, {255, 121, 120}, {212, 193, 84}, {230, 206, 128}, {33, 176, 59}, {201, 91, 186}, {204, 204, 204}, {255, 255, 255},
};

void tms_reset(tms9128_t *t, uint8_t *vram)
{
    const uint32_t serial = t->serial;
    memset(t, 0, sizeof(*t));
    t->vram = vram;
    t->serial = serial + 1;
}

void tms_data_w(tms9128_t *t, uint8_t v)
{
    if (t->vram[t->addr] != v)
    {
        t->vram[t->addr] = v;
        t->serial++;
    }
    t->ahead = v;
    t->addr = (t->addr + 1) & 0x3fff;
    t->second = 0;
}

uint8_t tms_data_r(tms9128_t *t)
{
    const uint8_t v = t->ahead;
    t->ahead = t->vram[t->addr];
    t->addr = (t->addr + 1) & 0x3fff;
    t->second = 0;
    return v;
}

void tms_ctrl_w(tms9128_t *t, uint8_t v)
{
    if (!t->second)
    {
        t->latch = v;
        t->addr = (uint16_t)((t->addr & 0x3f00) | v);
        t->second = 1;
        return;
    }
    t->second = 0;
    if (v & 0x80)
    {
        if (t->reg[v & 7] != t->latch)
        {
            t->reg[v & 7] = t->latch;
            t->serial++;
        }
        return;
    }
    t->addr = (uint16_t)(((v & 0x3f) << 8) | t->latch);
    if (!(v & 0x40))
    {
        t->ahead = t->vram[t->addr];
        t->addr = (t->addr + 1) & 0x3fff;
    }
}

uint8_t tms_status_r(tms9128_t *t)
{
    const uint8_t v = t->status;
    t->status &= 0x5f;
    t->second = 0;
    return v;
}

void tms_vblank(tms9128_t *t) { t->status |= 0x80; }

bool DL_HOT(tms_line)(const tms9128_t *t, int y, uint8_t *out)
{
    const uint8_t *v = t->vram, *r = t->reg;
    /* colour 0 is the backdrop's, which is also around the picture */
    const uint8_t back = r[7] & 15;
    uint8_t any = back;
    memset(out, back, 320);
    if (!(r[1] & 0x40) || y < 0 || y > 191)
        return any;
    out += 32;
    const uint8_t *nt = v + ((r[2] & 15) << 10);
    if (r[1] & 0x10)
    {
        /* text: 40 columns of 6 pixels */
        const uint8_t *pg = v + ((r[4] & 7) << 11) + (y & 7);
        const uint8_t fg = r[7] >> 4 ? r[7] >> 4 : back, bg = back;
        nt += (y >> 3) * 40;
        out += 8;
        for (int c = 0; c < 40; c++, out += 6)
        {
            const uint8_t p = pg[nt[c] << 3];
            for (int i = 0; i < 6; i++)
                any |= out[i] = p & (0x80 >> i) ? fg : bg;
        }
        return any;
    }
    nt += (y >> 3) << 5;
    for (int c = 0; c < 32; c++)
    {
        uint8_t p, k;
        const int n = nt[c];
        if (r[0] & 2)
        {
            const int a = (((y >> 6) << 8 | n) << 3) | (y & 7);
            p = v[((r[4] & 4) << 11) + (a & (((r[4] & 3) << 11) | 0x7ff))];
            k = v[((r[3] & 0x80) << 6) + (a & (((r[3] & 0x7f) << 6) | 0x3f))];
        }
        else if (r[1] & 8)
        {
            k = v[((r[4] & 7) << 11) + (n << 3) + ((y >> 2) & 7)];
            p = 0xf0;
        }
        else
        {
            p = v[((r[4] & 7) << 11) + (n << 3) + (y & 7)];
            k = v[(r[3] << 6) + (n >> 3)];
        }
        if (!k)
            continue;
        uint8_t *o = out + 8 * c;
        const uint8_t fg = k >> 4 ? k >> 4 : back, bg = k & 15 ? k & 15 : back;
        for (int i = 0; i < 8; i++)
            any |= o[i] = p & (0x80 >> i) ? fg : bg;
    }
    /* sprites, four on a line, the first in front */
    const uint8_t *sa = v + ((r[5] & 0x7f) << 7), *sg = v + ((r[6] & 7) << 11);
    const int size = r[1] & 2 ? 16 : 8, mag = r[1] & 1;
    uint8_t taken[256];
    int n = 0;
    for (int s = 0; s < 32 && sa[4 * s] != 0xd0; s++)
    {
        const uint8_t *e = sa + 4 * s;
        const int sy = e[0] > 0xe0 ? e[0] - 255 : e[0] + 1, dy = (y - sy) >> mag;
        if (y < sy || dy >= size)
            continue;
        if (!n)
            memset(taken, 0, sizeof(taken));
        if (++n > 4)
            break;
        const int x = e[1] - (e[3] & 0x80 ? 32 : 0), pat = size == 16 ? e[2] & 0xfc : e[2];
        const uint32_t bits = (uint32_t)(sg[pat * 8 + dy] << 8) | (size == 16 ? sg[pat * 8 + 16 + dy] : 0);
        for (int i = 0; i < size << mag; i++)
            if (bits & (0x8000u >> (i >> mag)))
            {
                const int px = x + i;
                if (px < 0 || px > 255 || taken[px])
                    continue;
                taken[px] = 1;
                if (e[3] & 15)
                    any |= out[px] = e[3] & 15;
            }
    }
    return any;
}
