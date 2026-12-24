#include "sp0250.h"

#include <string.h>

#include "dl_port.h"

static int16_t gc(uint8_t v)
{
    /* the ROM inside the chip */
    static const uint16_t coefs[128] = {
        0,   9,   17,  25,  33,  41,  49,  57,  65,  73,  81,  89,  97,  105, 113, 121, 129, 137, 145, 153, 161, 169,
        177, 185, 193, 201, 209, 217, 225, 233, 241, 249, 257, 265, 273, 281, 289, 297, 301, 305, 309, 313, 317, 321,
        325, 329, 333, 337, 341, 345, 349, 353, 357, 361, 365, 369, 373, 377, 381, 385, 389, 393, 397, 401, 405, 409,
        413, 417, 421, 425, 427, 429, 431, 433, 435, 437, 439, 441, 443, 445, 447, 449, 451, 453, 455, 457, 459, 461,
        463, 465, 467, 469, 471, 473, 475, 477, 479, 481, 482, 483, 484, 485, 486, 487, 488, 489, 490, 491, 492, 493,
        494, 495, 496, 497, 498, 499, 500, 501, 502, 503, 504, 505, 506, 507, 508, 509, 510, 511,
    };
    const int16_t r = (int16_t)coefs[v & 0x7f];
    return v & 0x80 ? r : (int16_t)-r;
}

static void load(sp0250_t *s)
{
    static const uint8_t at[6] = {0, 3, 6, 9, 11, 13};
    const uint8_t *q = s->fifo;
    for (int i = 0; i < 6; i++)
    {
        s->filter[i].b = gc(q[at[i]]);
        s->filter[i].f = gc(q[at[i] + 1]);
        s->filter[i].z1 = s->filter[i].z2 = 0;
    }
    s->amp = (uint16_t)((q[2] & 0x1f) << (q[2] >> 5));
    s->pitch = q[5];
    s->repeat = q[8] & 0x3f;
    s->voiced = q[8] & 0x40;
    s->pos = s->pcount = s->rcount = 0;
}

void sp0250_init(sp0250_t *s)
{
    memset(s, 0, sizeof(*s));
    s->lfsr = 0x7fff;
    load(s);
}

void sp0250_reset(sp0250_t *s) { load(s); }

void sp0250_write(sp0250_t *s, uint8_t v)
{
    if (s->pos < 15)
        s->fifo[s->pos++] = v;
}

int DL_HOT(sp0250_next)(sp0250_t *s)
{
    if (s->rcount >= s->repeat)
    {
        if (s->pos == 15)
            load(s);
        else
        {
            s->repeat = 1;
            s->pcount = s->rcount = 0;
        }
    }
    const uint32_t l = s->lfsr ^ (((s->lfsr ^ (s->lfsr >> 1)) & 1u) << 15);
    s->lfsr = (uint16_t)(l >> 1);
    int16_t z = s->voiced ? (s->pcount ? 0 : (int16_t)s->amp) : s->lfsr & 1 ? (int16_t)s->amp : (int16_t)-s->amp;
    for (int i = 0; i < 6; i++)
    {
        const int32_t o = z + ((s->filter[i].z1 * s->filter[i].f) >> 8) + ((s->filter[i].z2 * s->filter[i].b) >> 9);
        s->filter[i].z2 = s->filter[i].z1;
        s->filter[i].z1 = z = (int16_t)o;
    }
    if (s->pcount++ == s->pitch)
    {
        s->pcount = 0;
        s->rcount++;
    }
    const int d = z >> 6;
    return d < -64 ? -64 : d > 63 ? 63 : d;
}
