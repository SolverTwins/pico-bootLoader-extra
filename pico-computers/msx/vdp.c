/*
 * V9938 / V9958. The picture is made a line at a time from the registers and
 * the video RAM as they are when the beam reaches it; commands are carried out
 * at once, and CE stays on for as long as the chip would have taken.
 */
#include "vdp.h"
#include <string.h>
#include "../core/gr_port.h"

vdp_t vdp;
uint8_t vram[0x20000] __attribute__((aligned(4)));
uint16_t vdp_pal16[16], vdp_avgmask, vdp_rgb332[256];
uint16_t (*vdp_rgb)(uint8_t, uint8_t, uint8_t);
#define R vdp.reg
#define VR(a) vram[(a) & 0x1ffff]

enum { T1 = 1, T2 = 9, MC = 2, G1 = 0, G2 = 4, G3 = 8, G4 = 12, G5 = 16, G6 = 20, G7 = 28 };
static inline __attribute__((always_inline)) int mode(void)
{
    return (R[1] >> 4 & 1) | (R[1] >> 2 & 2) | (R[0] & 0x0e) << 1;
}

static void GR_HOT(palette1)(int i)
{
    const int g = vdp.pal[i] >> 8 & 7, r = vdp.pal[i] >> 4 & 7, b = vdp.pal[i] & 7;
    vdp_pal16[i] = vdp_rgb(r * 255 / 7, g * 255 / 7, b * 255 / 7);
}

void vdp_colours(void)
{
    static const uint8_t tms[16][3] = {{0, 0, 0}, {0, 0, 0}, {33, 200, 66}, {94, 220, 120}, {84, 85, 237}, {125, 118, 252},
                                       {212, 82, 77}, {66, 235, 245}, {252, 85, 84}, {255, 121, 120}, {212, 193, 84},
                                       {230, 206, 128}, {33, 176, 59}, {201, 91, 186}, {204, 204, 204}, {255, 255, 255}};
    vdp_avgmask = vdp_rgb(255, 255, 255) == 0x0fff ? 0x0eee : 0x7bde;
    for (int i = 0; i < 16; i++)
        if (vdp.type)
            palette1(i);
        else
            vdp_pal16[i] = vdp_rgb(tms[i][0], tms[i][1], tms[i][2]);
    for (int i = 0; i < 256; i++)
    {
        const int b = i & 3;
        vdp_rgb332[i] = vdp_rgb((i >> 2 & 7) * 255 / 7, (i >> 5) * 255 / 7, (b == 0 ? 0 : b == 1 ? 2 : b == 2 ? 4 : 7) * 255 / 7);
    }
}

void vdp_reset(int type)
{
    static const uint16_t first[16] = {0x000, 0x000, 0x611, 0x733, 0x117, 0x327, 0x151, 0x627,
                                       0x171, 0x373, 0x661, 0x664, 0x411, 0x265, 0x555, 0x777};
    memset(&vdp, 0, sizeof(vdp));
    memset(vram, 0, sizeof(vram));
    vdp.type = type;
    for (int i = 0; i < 16; i++)
        vdp.pal[i] = (first[i] & 0x700) | (first[i] & 0x070) | (first[i] & 7);
    vdp.stat[2] = 0x0c;
    vdp.stat[1] = type == 2 ? 4 : 0;
    vdp.stat[4] = 0xfe;
    vdp.stat[6] = 0xfc;
    vdp_colours();
}

int GR_HOT(vdp_irq)(void)
{
    return (vdp.stat[0] & 0x80 && R[1] & 0x20) || (vdp.stat[1] & 1 && R[0] & 0x10);
}

int GR_HOT(vdp_lines)(void) { return R[9] & 0x80 && vdp.type ? 212 : 192; }

/* ---------------------------------------------------------------- commands */
static inline __attribute__((always_inline)) int bpl(void)
{ /* the layout of the bitmap: 0 G4, 1 G5, 2 G6, 3 G7, -1 none */
    switch (mode())
    {
    case G4: return 0;
    case G5: return 1;
    case G6: return 2;
    case G7: return 3;
    }
    return vdp.type == 2 && R[25] & 0x40 ? 3 : -1;
}
static const uint8_t GR_RAM_CONST ppb[4] = {1, 2, 1, 0}; /* log2 of the dots to a byte */
static const uint16_t GR_RAM_CONST wide[4] = {256, 512, 512, 256};

static inline __attribute__((always_inline)) uint32_t dotaddr(int m, int x, int y)
{
    return m < 2 ? (y & 1023) << 7 | x >> ppb[m] : ((y & 511) << 8 | x >> ppb[m]);
}
static inline __attribute__((always_inline)) int getdot(int m, int x, int y)
{
    const uint8_t v = VR(dotaddr(m, x, y));
    switch (m)
    {
    case 1: return v >> (6 - (x & 3) * 2) & 3;
    case 3: return v;
    default: return x & 1 ? v & 15 : v >> 4;
    }
}
static inline __attribute__((always_inline)) int logop(int op, int d, int s)
{
    if (op & 8 && !s)
        return d;
    switch (op & 7)
    {
    case 0: return s;
    case 1: return s & d;
    case 2: return s | d;
    case 3: return s ^ d;
    case 4: return ~s;
    }
    return d;
}
static inline __attribute__((always_inline)) void putdot(int m, int x, int y, int c, int op)
{
    uint8_t *p = &VR(dotaddr(m, x, y));
    int sh, mask;
    switch (m)
    {
    case 1: sh = 6 - (x & 3) * 2, mask = 3; break;
    case 3: sh = 0, mask = 255; break;
    default: sh = x & 1 ? 0 : 4, mask = 15;
    }
    const int d = *p >> sh & mask;
    *p = (*p & ~(mask << sh)) | (logop(op, d, c & mask) & mask) << sh;
}

static void cmdend(void)
{
    vdp.ce = 0; /* TR stays on, as in the chip: Mr. Ghost waits for it */
    R[46] = 0;
}

/* the registers a finished command leaves */
static void leave(int sy, int dy, int ny)
{
    if (sy >= 0)
        R[34] = sy, R[35] = sy >> 8 & 3;
    R[38] = dy, R[39] = dy >> 8 & 3;
    R[42] = ny, R[43] = ny >> 8 & 3;
}

/* a byte (HMMC) or dot (LMMC) from the CPU */
static void GR_HOT(cpudot)(int m, uint8_t v)
{
    const int tx = R[45] & 4 ? -1 : 1, ty = R[45] & 8 ? -1 : 1;
    const int byte = vdp.cmd == 0xf0, step = byte ? 1 << ppb[m] : 1;
    if (byte)
        VR(dotaddr(m, vdp.ax, vdp.dy)) = v;
    else
        putdot(m, vdp.ax, vdp.dy, v, R[46] & 15);
    vdp.ax += tx * step;
    if (--vdp.nx <= 0 || vdp.ax < 0 || vdp.ax >= wide[m])
    {
        vdp.nx = vdp.ay; /* the width again */
        vdp.ax = vdp.dx;
        vdp.dy += ty;
        if (--vdp.ny <= 0 || vdp.dy < 0)
        {
            leave(-1, vdp.dy, vdp.ny);
            cmdend();
        }
    }
}

/* LMCM: the next dot for the CPU, in S7 */
static void lmcm(int m)
{
    const int tx = R[45] & 4 ? -1 : 1, ty = R[45] & 8 ? -1 : 1;
    vdp.stat[7] = getdot(m, vdp.ax, vdp.sy);
    vdp.tr = 1;
    vdp.ax += tx;
    if (--vdp.nx <= 0 || vdp.ax < 0 || vdp.ax >= wide[m])
    {
        vdp.nx = vdp.ay;
        vdp.ax = vdp.sx;
        vdp.sy += ty;
        if (--vdp.ny <= 0 || vdp.sy < 0)
        {
            vdp.ce = 0;
            R[46] = 0;
        }
    }
}

static void GR_HOT(command)(uint8_t v, uint32_t now)
{
    const int m = bpl();
    const int op = v & 15;
    int sx = (R[32] | R[33] << 8) & 511, sy = (R[34] | R[35] << 8) & 1023;
    int dx = (R[36] | R[37] << 8) & 511, dy = (R[38] | R[39] << 8) & 1023;
    int nx = (R[40] | R[41] << 8) & 1023, ny = (R[42] | R[43] << 8) & 1023;
    const int tx = R[45] & 4 ? -1 : 1, ty = R[45] & 8 ? -1 : 1;
    uint32_t t = 0; /* sixths of a T state times 64ths... in VDP clocks */
    vdp.cmd = v & 0xf0;
    vdp.ce = 0;
    if (m < 0 || vdp.cmd < 0x40)
    {
        vdp.busy = now;
        return;
    }
    const int w = wide[m], pp = ppb[m], hi = vdp.cmd >= 0xc0;
    if (hi)
    { /* bytes */
        sx &= ~((1 << pp) - 1) & (w - 1);
        dx &= ~((1 << pp) - 1) & (w - 1);
        nx >>= pp;
        if (!nx)
            nx = w >> pp;
    }
    else
    {
        sx &= w - 1;
        dx &= w - 1;
        if (!nx && vdp.cmd != 0x70)
            nx = w;
    }
    if (!ny)
        ny = 1024;
    const int step = hi ? 1 << pp : 1;
    /* what fits in the line */
    const int room = tx > 0 ? (w - dx + step - 1) / step : dx / step + 1;
    const int sroom = tx > 0 ? (w - sx + step - 1) / step : sx / step + 1;
    int n = nx;
    switch (vdp.cmd)
    {
    case 0xf0: /* HMMC */
    case 0xb0: /* LMMC */
        if (n > room)
            n = room;
        vdp.ce = 1;
        vdp.tr = 1;
        vdp.dx = vdp.ax = dx;
        vdp.dy = dy;
        vdp.nx = vdp.ay = n;
        vdp.ny = ny;
        cpudot(m, R[44]);
        vdp.busy = now;
        return;
    case 0xa0: /* LMCM */
        if (n > sroom)
            n = sroom;
        vdp.ce = 1;
        vdp.sx = vdp.ax = sx;
        vdp.sy = sy;
        vdp.nx = vdp.ay = n;
        vdp.ny = ny;
        lmcm(m);
        vdp.busy = now;
        return;
    case 0xe0: /* YMMM: from dx to the edge */
        n = room;
        for (; ny > 0 && dy >= 0 && sy >= 0; ny--, dy += ty, sy += ty)
        {
            for (int i = 0, x = dx; i < n; i++, x += tx * step)
                VR(dotaddr(m, x, dy)) = VR(dotaddr(m, x, sy));
            t += n * 64 + 60;
        }
        leave(sy, dy, ny);
        break;
    case 0xd0: /* HMMM */
        if (n > room)
            n = room;
        if (n > sroom)
            n = sroom;
        for (; ny > 0 && dy >= 0 && sy >= 0; ny--, dy += ty, sy += ty)
        {
            for (int i = 0, x = dx, x2 = sx; i < n; i++, x += tx * step, x2 += tx * step)
                VR(dotaddr(m, x, dy)) = VR(dotaddr(m, x2, sy));
            t += n * 88 + 64;
        }
        leave(sy, dy, ny);
        break;
    case 0xc0: /* HMMV */
        if (n > room)
            n = room;
        for (; ny > 0 && dy >= 0; ny--, dy += ty)
        {
            const uint8_t c = R[44];
            if (tx > 0)
                for (uint32_t a = dotaddr(m, dx, dy), i = 0; i < (uint32_t)n; i++)
                    VR(a + i) = c;
            else
                for (int i = 0, x = dx; i < n; i++, x -= step)
                    VR(dotaddr(m, x, dy)) = c;
            t += n * 48 + 56;
        }
        leave(-1, dy, ny);
        break;
    case 0x90: /* LMMM */
        if (n > room)
            n = room;
        if (n > sroom)
            n = sroom;
        for (; ny > 0 && dy >= 0 && sy >= 0; ny--, dy += ty, sy += ty)
        {
            for (int i = 0, x = dx, x2 = sx; i < n; i++, x += tx, x2 += tx)
                putdot(m, x, dy, getdot(m, x2, sy), op);
            t += n * 120 + 64;
        }
        leave(sy, dy, ny);
        break;
    case 0x80: /* LMMV */
        if (n > room)
            n = room;
        for (; ny > 0 && dy >= 0; ny--, dy += ty)
        {
            for (int i = 0, x = dx; i < n; i++, x += tx)
                putdot(m, x, dy, R[44], op);
            t += n * 96 + 64;
        }
        leave(-1, dy, ny);
        break;
    case 0x70: /* LINE */
    {
        const int maj = nx, min = (R[42] | R[43] << 8) & 1023;
        int e = maj / 2; /* as the chip: starts half way */
        for (int i = 0; i <= maj; i++)
        {
            if (dx < 0 || dx >= w || dy < 0)
                break;
            putdot(m, dx, dy, R[44], op);
            t += 112;
            if (R[45] & 1)
                dy += ty;
            else
                dx += tx;
            e -= min;
            if (e < 0)
            {
                e += maj;
                t += 32;
                if (R[45] & 1)
                    dx += tx;
                else
                    dy += ty;
            }
        }
        R[38] = dy, R[39] = dy >> 8 & 3;
        break;
    }
    case 0x60: /* SRCH */
    {
        const int c = R[44] & (m == 1 ? 3 : m == 3 ? 255 : 15), eq = !(R[45] & 2);
        vdp.stat[2] &= ~0x10;
        for (; sx >= 0 && sx < w; sx += tx)
        {
            t += 88;
            if ((getdot(m, sx, sy) == c) == eq)
            {
                vdp.stat[2] |= 0x10;
                break;
            }
        }
        vdp.stat[8] = sx;
        vdp.stat[9] = 0xfe | (sx >> 8 & 1);
        break;
    }
    case 0x50: /* PSET */
        putdot(m, dx, dy, R[44], op);
        t = 64;
        break;
    case 0x40: /* POINT */
        vdp.stat[7] = getdot(m, sx, sy);
        t = 64;
        break;
    }
    R[46] = 0;
    vdp.busy = now + t / 6;
}

/* ------------------------------------------------------------------- ports */
static void GR_HOT(setreg)(int r, uint8_t v, uint32_t now)
{
    static const uint8_t GR_RAM_CONST mask[48] = {
        0x7e, 0x7f, 0x7f, 0xff, 0x3f, 0xff, 0x3f, 0xff, 0xfb, 0xbf, 7, 3, 0xff, 0xff, 7, 15,
        15, 0xbf, 0xff, 0xff, 0x3f, 0x3f, 0x3f, 0xff, 0, 0x7f, 0x3f, 7, 0, 0, 0, 0,
        0xff, 1, 0xff, 3, 0xff, 1, 0xff, 3, 0xff, 3, 0xff, 3, 0xff, 0x7f, 0xff, 0};
    if (!vdp.type)
    {
        if (r > 7)
            r &= 7;
        R[r] = r == 0 ? v & 3 : v;
        return;
    }
    if (r >= 48 || (r >= 25 && r <= 27 && vdp.type != 2))
        return;
    v &= mask[r];
    R[r] = v;
    switch (r)
    {
    case 13:
        vdp.blink = v >> 4 != 0;
        vdp.blinkcnt = (v >> 4) * 10;
        break;
    case 14:
        break;
    case 16:
        vdp.palsecond = 0;
        break;
    case 19:
        break;
    case 44:
        if (vdp.ce && vdp.tr && (vdp.cmd == 0xf0 || vdp.cmd == 0xb0))
        {
            const int m = bpl();
            if (m >= 0)
                cpudot(m, v);
        }
        break;
    case 46:
        command(v, now);
        break;
    }
}

static inline __attribute__((always_inline)) uint32_t address(void)
{
    return (vdp.ptr & 0x3fff) | (uint32_t)(vdp.type ? R[14] : 0) << 14;
}
static inline __attribute__((always_inline)) void advance(void)
{
    vdp.ptr = (vdp.ptr + 1) & 0x3fff;
    if (!vdp.ptr && R[0] & 0x0c)
        R[14] = (R[14] + 1) & 7;
}

void GR_HOT(vdp_write)(int port, uint8_t v, uint32_t now, int hr)
{
    (void)hr;
    switch (port)
    {
    case 0:
        VR(address()) = v;
        vdp.readahead = v;
        advance();
        vdp.second = 0;
        break;
    case 1:
        if (!vdp.second)
        {
            vdp.latch = v;
            vdp.second = 1;
            if (!vdp.type)
                vdp.ptr = (vdp.ptr & 0x3f00) | v;
            break;
        }
        vdp.second = 0;
        if (v & 0x80)
        {
            setreg(v & 63, vdp.latch, now);
            if (vdp.type)
                break;
        }
        vdp.ptr = vdp.latch | (v & 0x3f) << 8;
        if (!(v & 0xc0))
        {
            vdp.readahead = VR(address());
            advance();
        }
        break;
    case 2:
        if (!vdp.type)
            break;
        if (!vdp.palsecond)
        {
            vdp.pallatch = v;
            vdp.palsecond = 1;
            break;
        }
        vdp.palsecond = 0;
        vdp.pal[R[16]] = (v & 7) << 8 | (vdp.pallatch & 0x77);
        palette1(R[16]);
        R[16] = (R[16] + 1) & 15;
        break;
    case 3:
    {
        if (!vdp.type)
            break;
        const int r = R[17] & 63;
        if (!(R[17] & 0x80))
            R[17] = (R[17] & 0x80) | ((r + 1) & 63);
        if (r != 17)
            setreg(r, v, now);
        break;
    }
    }
}

uint8_t GR_HOT(vdp_read)(int port, uint32_t now, int hr)
{
    if (port == 0)
    {
        const uint8_t v = vdp.readahead;
        vdp.readahead = VR(address());
        advance();
        vdp.second = 0;
        return v;
    }
    if (port != 1)
        return 0xff;
    vdp.second = 0;
    const int s = vdp.type ? R[15] : 0;
    uint8_t v = s < 10 ? vdp.stat[s] : 0xff;
    switch (s)
    {
    case 0:
        vdp.stat[0] &= 0x1f;
        break;
    case 1:
        vdp.stat[1] &= ~1;
        break;
    case 2:
    {
        const int on = vdp.ce || (int32_t)(vdp.busy - now) > 0;
        const int blank = vdp.line < 0 || vdp.line >= vdp_lines();
        v = (v & 0x1c) | (vdp.tr ? 0x80 : 0) | (blank ? 0x40 : 0) | (hr ? 0x20 : 0) | (vdp.field ? 2 : 0) | (on ? 1 : 0);
        break;
    }
    case 5:
        vdp.stat[3] = vdp.stat[5] = 0;
        break;
    case 7:
        if (vdp.cmd == 0xa0)
        {
            vdp.tr = 0;
            const int m = bpl();
            if (vdp.ce && m >= 0)
                lmcm(m);
        }
        break;
    }
    return v;
}

void GR_HOT(vdp_hblank)(void)
{
    if (vdp.line >= 0 && vdp.line < 234 && ((vdp.line + R[23]) & 255) == R[19] && vdp.type)
        vdp.stat[1] |= 1;
    else if (!(R[0] & 0x10))
        vdp.stat[1] &= ~1;
}

void vdp_vblank(void)
{
    vdp.stat[0] |= 0x80;
    vdp.field ^= 1;
    if (R[13])
    {
        if (!(R[13] & 15))
            vdp.blink = 1;
        else if (!(R[13] >> 4))
            vdp.blink = 0;
        else if (!vdp.blinkcnt || !--vdp.blinkcnt)
        {
            vdp.blink ^= 1;
            vdp.blinkcnt = (vdp.blink ? R[13] >> 4 : R[13] & 15) * 10;
        }
    }
    else
        vdp.blink = 0;
}

/* ----------------------------------------------------------------- sprites */
static uint8_t spr[256 + 64]; /* the colour of each dot, bit 7 on: a sprite's */
static int sprites;           /* there is one in this line */

static void GR_HOT(sprites1)(int line)
{
    const uint32_t sat = R[11] << 15 | R[5] << 7, pat = R[6] << 11;
    const int big = R[1] >> 1 & 1, mag = R[1] & 1, h = (big ? 16 : 8) << mag;
    uint8_t list[4];
    int n = 0, i;
    for (i = 0; i < 32; i++)
    {
        const int y = VR(sat + i * 4);
        if (y == 208)
            break;
        const int d = (line - y - 1) & 255;
        if (d >= h)
            continue;
        if (n == 4)
        {
            if (!(vdp.stat[0] & 0xc0))
                vdp.stat[0] = (vdp.stat[0] & 0x20) | 0x40 | i;
            break;
        }
        list[n++] = i;
    }
    if (!(vdp.stat[0] & 0xc0))
        vdp.stat[0] = (vdp.stat[0] & 0xe0) | (i < 32 ? i : 31);
    if (!n)
        return;
    sprites = 1;
    memset(spr, 0, sizeof(spr));
    for (int k = 0; k < n; k++)
    {
        const uint8_t *a = &VR(sat + list[k] * 4);
        const int d = ((line - a[0] - 1) & 255) >> mag;
        const int c = a[3] & 15, p = big ? a[2] & 0xfc : a[2];
        int x = a[1] - (a[3] & 0x80 ? 32 : 0);
        uint32_t bits = VR(pat + p * 8 + d) << 8;
        if (big)
            bits |= VR(pat + p * 8 + d + 16);
        for (; bits & 0xffff; bits <<= 1, x += 1 + mag)
            if (bits & 0x8000)
                for (int q = 0; q <= mag; q++)
                    if ((unsigned)(x + q) < 256)
                    {
                        uint8_t *s = &spr[x + q];
                        if (*s & 0x40)
                            vdp.stat[0] |= 0x20;
                        else if (*s & 0x80 || !c)
                            *s |= 0x40;
                        if (!(*s & 0x80) && c)
                            *s = 0xc0 | c;
                    }
    }
}

static void GR_HOT(sprites2)(int line)
{
    const uint32_t col = (R[11] << 15 | R[5] << 7) & 0x1fc00, sat = col + 512, pat = R[6] << 11;
    const int big = R[1] >> 1 & 1, mag = R[1] & 1, h = (big ? 16 : 8) << mag;
    const int zero = R[8] & 0x20; /* colour 0 is a colour */
    uint8_t list[8];
    int n = 0, i;
    for (i = 0; i < 32; i++)
    {
        const int y = VR(sat + i * 4);
        if (y == 216)
            break;
        const int d = (line - y - 1) & 255;
        if (d >= h)
            continue;
        if (n == 8)
        {
            if (!(vdp.stat[0] & 0xc0))
                vdp.stat[0] = (vdp.stat[0] & 0x20) | 0x40 | i;
            break;
        }
        list[n++] = i;
    }
    if (!(vdp.stat[0] & 0xc0))
        vdp.stat[0] = (vdp.stat[0] & 0xe0) | (i < 32 ? i : 31);
    if (!n)
        return;
    sprites = 1;
    memset(spr, 0, sizeof(spr));
    /* A sprite with CC is ORed onto the one before it without: each such
     * group is a sprite as far as the priority goes. */
    int first = 1;
    for (int k = 0; k < n;)
    {
        int e = k + 1;
        while (e < n)
        {
            const uint8_t *a = &VR(sat + list[e] * 4);
            const int d = ((line - a[0] - 1) & 255) >> mag;
            if (!(VR(col + list[e] * 16 + d) & 0x40))
                break;
            e++;
        }
        for (int g = k; g < e; g++)
        {
            const uint8_t *a = &VR(sat + list[g] * 4);
            const int d = ((line - a[0] - 1) & 255) >> mag;
            const uint8_t cb = VR(col + list[g] * 16 + d);
            const int c = cb & 15, p = big ? a[2] & 0xfc : a[2];
            if (cb & 0x40 && first && g == k)
                continue; /* CC without a sprite before it: not shown */
            int x = a[1] - (cb & 0x80 ? 32 : 0);
            uint32_t bits = VR(pat + p * 8 + d) << 8;
            if (big)
                bits |= VR(pat + p * 8 + d + 16);
            for (; bits & 0xffff; bits <<= 1, x += 1 + mag)
                if (bits & 0x8000)
                    for (int q = 0; q <= mag; q++)
                        if ((unsigned)(x + q) < 256)
                        {
                            uint8_t *s = &spr[x + q];
                            if (!(cb & 0x60))
                            {
                                if (*s & 0x40)
                                {
                                    if (!(vdp.stat[0] & 0x20))
                                    {
                                        vdp.stat[0] |= 0x20;
                                        vdp.stat[3] = x + q + 12;
                                        vdp.stat[5] = line + 8;
                                    }
                                }
                                *s |= 0x40;
                            }
                            if (*s & 0x80 && !(*s & 0x20))
                                continue; /* an earlier group's */
                            if (c || zero || *s & 0x80)
                                *s = (*s & 0x4f) | 0xa0 | c;
                        }
        }
        first = 0;
        k = e;
        if (k < n) /* this group is closed */
            for (uint32_t *w = (uint32_t *)spr, *we = (uint32_t *)(spr + 256); w < we; w++)
                *w &= ~0x20202020u;
    }
}

/* ----------------------------------------------------------------- picture */
static uint16_t rowbuf[256 + 32];

static inline __attribute__((always_inline)) uint16_t avg(uint32_t a, uint32_t b)
{
    return (a & b) + (((a ^ b) & vdp_avgmask) >> 1);
}

static void GR_HOT(text)(uint16_t *d, int y, int m)
{
    const uint16_t *pal = vdp_pal16;
    const uint32_t pat = R[4] << 11;
    const int yy = (y + (vdp.type ? R[23] : 0)) & 255, row = yy >> 3, py = yy & 7;
    const uint16_t fg = pal[R[7] >> 4], bg = pal[R[7] & 15];
    for (int i = 0; i < 8; i++)
        d[i] = d[248 + i] = bg;
    d += 8;
    if (m == T1)
    {
        const uint32_t nam = (R[2] & 0x7f) << 10;
        for (int x = 0; x < 40; x++, d += 6)
        {
            const uint8_t b = VR(pat + VR(nam + row * 40 + x) * 8 + py);
            for (int i = 0; i < 6; i++)
                d[i] = b << i & 0x80 ? fg : bg;
        }
        return;
    }
    const uint32_t nam = (R[2] & 0x7c) << 10, colt = (R[10] << 14 | (R[3] & 0xf8) << 6) & 0x1ffff;
    const uint16_t fg2 = pal[R[12] >> 4], bg2 = pal[R[12] & 15];
    for (int x = 0; x < 80; x++, d += 3)
    {
        const int at = row * 80 + x;
        const uint8_t b = VR(pat + VR(nam + at) * 8 + py);
        const int alt = vdp.blink && VR(colt + (at >> 3)) << (at & 7) & 0x80;
        const uint16_t f = alt ? fg2 : fg, g = alt ? bg2 : bg;
        for (int i = 0; i < 3; i++)
        {
            const int two = b >> (6 - 2 * i) & 3;
            d[i] = two == 3 ? f : two ? avg(f, g) : g;
        }
    }
}

static void GR_HOT(tiles)(uint16_t *d, int y, int m)
{
    const uint16_t *pal = vdp_pal16;
    const uint32_t nam = (R[2] & 0x7f) << 10;
    const int yy = (y + (vdp.type ? R[23] : 0)) & 255, row = yy >> 3, py = yy & 7;
    const uint8_t *n = &VR(nam + row * 32);
    if (m == G1)
    {
        const uint32_t pat = R[4] << 11, colt = (R[10] << 14 | R[3] << 6) & 0x1ffff;
        for (int x = 0; x < 32; x++, d += 8)
        {
            const uint8_t c = VR(colt + (n[x] >> 3)), b = VR(pat + n[x] * 8 + py);
            const uint16_t f = pal[c >> 4], g = pal[c & 15];
            d[0] = b & 0x80 ? f : g, d[1] = b & 0x40 ? f : g, d[2] = b & 0x20 ? f : g, d[3] = b & 0x10 ? f : g;
            d[4] = b & 8 ? f : g, d[5] = b & 4 ? f : g, d[6] = b & 2 ? f : g, d[7] = b & 1 ? f : g;
        }
        return;
    }
    if (m == MC)
    {
        const uint32_t pat = R[4] << 11;
        for (int x = 0; x < 32; x++, d += 8)
        {
            const uint8_t c = VR(pat + n[x] * 8 + (yy >> 2 & 7));
            const uint16_t f = pal[c >> 4], g = pal[c & 15];
            d[0] = d[1] = d[2] = d[3] = f;
            d[4] = d[5] = d[6] = d[7] = g;
        }
        return;
    }
    const uint32_t pmask = (R[4] & 3) << 11 | 0x7ff, cmask = (R[3] & 0x7f) << 6 | 0x3f;
    const uint8_t *pat = &VR((R[4] & 0x3c) << 11), *colt = &VR(R[10] << 14 | (R[3] & 0x80) << 6);
    const uint32_t third = (yy & 0xc0) << 5 | py;
    for (int x = 0; x < 32; x++, d += 8)
    {
        const uint32_t a = third | n[x] << 3;
        const uint8_t c = colt[a & cmask], b = pat[a & pmask];
        const uint16_t f = pal[c >> 4], g = pal[c & 15];
        d[0] = b & 0x80 ? f : g, d[1] = b & 0x40 ? f : g, d[2] = b & 0x20 ? f : g, d[3] = b & 0x10 ? f : g;
        d[4] = b & 8 ? f : g, d[5] = b & 4 ? f : g, d[6] = b & 2 ? f : g, d[7] = b & 1 ? f : g;
    }
}

static void yjk(uint16_t *d, const uint8_t *p)
{ /* V9958: four dots share J and K */
    for (int x = 0; x < 256; x += 4, p += 4, d += 4)
    {
        int k = (p[0] & 7) | (p[1] & 7) << 3, j = (p[2] & 7) | (p[3] & 7) << 3;
        k = k > 31 ? k - 64 : k;
        j = j > 31 ? j - 64 : j;
        for (int i = 0; i < 4; i++)
        {
            const int y = p[i] >> 3;
            if (R[25] & 0x10 && y & 1)
            {
                d[i] = vdp_pal16[y >> 1];
                continue;
            }
            int r = y + j, g = y + k, b = (5 * y - 2 * j - k) / 4;
            r = r < 0 ? 0 : r > 31 ? 31 : r;
            g = g < 0 ? 0 : g > 31 ? 31 : g;
            b = b < 0 ? 0 : b > 31 ? 31 : b;
            d[i] = vdp_rgb(r << 3 | r >> 2, g << 3 | g >> 2, b << 3 | b >> 2);
        }
    }
}

static void GR_HOT(bitmap)(uint16_t *d, int y, int m)
{
    const uint16_t *pal = vdp_pal16;
    const int yy = ((y + R[23]) & 255) & ((R[2] & 0x1f) << 3 | 7);
    /* the second page of a pair, by turns: blinking or in the odd field */
    const int even = (vdp.blink || (R[9] & 4 && !vdp.field)) && R[2] & 0x20;
    if (m <= G5)
    {
        const uint8_t *p = &VR(((R[2] & 0x60) ^ (even ? 0x20 : 0)) << 10 | yy << 7);
        if (m == G4)
            for (int x = 0; x < 128; x += 2, d += 4)
            {
                const uint32_t a = p[x], b = p[x + 1];
                d[0] = pal[a >> 4], d[1] = pal[a & 15], d[2] = pal[b >> 4], d[3] = pal[b & 15];
            }
        else
            for (int x = 0; x < 128; x++, d += 2)
            {
                const uint32_t a = p[x];
                d[0] = avg(pal[a >> 6], pal[a >> 4 & 3]);
                d[1] = avg(pal[a >> 2 & 3], pal[a & 3]);
            }
        return;
    }
    const uint8_t *p = &VR(((R[2] & 0x20) ^ (even ? 0x20 : 0)) << 11 | yy << 8);
    if (m == G6 && !(R[25] & 8))
        for (int x = 0; x < 256; x++)
            d[x] = avg(pal[p[x] >> 4], pal[p[x] & 15]);
    else if (R[25] & 8)
        yjk(d, p);
    else
        for (int x = 0; x < 256; x += 2)
        {
            const uint16_t a = vdp_rgb332[p[x]], b = vdp_rgb332[p[x + 1]];
            d[x] = a, d[x + 1] = b;
        }
}

void GR_HOT(vdp_draw)(uint16_t *fb, int line)
{
    const int m = mode(), n = vdp_lines();
    uint16_t back = m == G5 ? avg(vdp_pal16[R[7] >> 2 & 3], vdp_pal16[R[7] & 3])
                  : m == G7 && vdp.type ? vdp_rgb332[R[7]] : vdp_pal16[R[7] & 15];
    if (m == G7 && R[25] & 8)
        back = vdp_pal16[R[7] & 15];
    const int shown = line >= 0 && line < n && R[1] & 0x40;
    if (!shown)
    {
        const uint32_t w = back | (uint32_t)back << 16;
        for (uint32_t *p = (uint32_t *)fb, *e = p + 160; p < e;)
            *p++ = w;
        /* the sprites' flags go on in the border */
        return;
    }
    /* R18: the picture moves left or right */
    int adj = 0;
    if (vdp.type)
    {
        adj = R[18] & 15;
        adj = adj > 7 ? 16 - adj : -adj;
    }
    uint16_t *d = fb + 32 + adj;
    const uint16_t keep = vdp_pal16[0];
    if (!(R[8] & 0x20) || !vdp.type)
        vdp_pal16[0] = back; /* colour 0 lets the border through */
    const int scroll = vdp.type == 2 && (R[26] | R[27]);
    uint16_t *o = scroll ? rowbuf : d;
    switch (m)
    {
    case T1:
    case T2:
        text(o, line, m);
        break;
    case G1:
    case MC:
    case G2:
    case G3:
        tiles(o, line, m);
        break;
    case G4:
    case G5:
    case G6:
    case G7:
        bitmap(o, line, m);
        break;
    default:
        for (int x = 0; x < 256; x++)
            o[x] = back;
    }
    if (scroll)
    {
        const int s = ((R[26] & 31) * 8 - (R[27] & 7)) & 255;
        for (int x = 0; x < 256; x++)
            d[x] = rowbuf[(x + s) & 255];
    }
    vdp_pal16[0] = keep;
    for (uint16_t *p = fb; p < d; p++)
        *p = back;
    for (uint16_t *p = d + 256, *e = fb + 320; p < e; p++)
        *p = back;
    if (vdp.type == 2 && R[25] & 2)
        for (int x = 0; x < 8; x++)
            d[x] = back;
    if (m == T1 || m == T2 || (R[8] & 2 && vdp.type))
        return;
    sprites = 0;
    const int y = (line + (vdp.type ? R[23] : 0)) & 255;
    if (m < G3)
        sprites1(y);
    else
        sprites2(y);
    if (!sprites)
        return;
    static const uint16_t spr7[16] = {0x000, 0x002, 0x030, 0x032, 0x300, 0x302, 0x330, 0x332,
                                      0x472, 0x007, 0x070, 0x077, 0x700, 0x707, 0x770, 0x777};
    if (m == G7 && !(R[25] & 8))
    {
        for (int x = 0; x < 256; x++)
            if (spr[x] & 0x80)
            {
                const uint16_t c = spr7[spr[x] & 15];
                d[x] = vdp_rgb((c >> 4 & 7) * 36, (c >> 8) * 36, (c & 7) * 36);
            }
    }
    else if (m == G5)
    {
        for (int x = 0; x < 256; x++)
            if (spr[x] & 0x80)
                d[x] = avg(vdp_pal16[spr[x] >> 2 & 3], vdp_pal16[spr[x] & 3]);
    }
    else
        for (int x = 0; x < 256; x += 4)
        {
            if (!(*(uint32_t *)(spr + x) & 0x80808080u))
                continue;
            for (int i = 0; i < 4; i++)
                if (spr[x + i] & 0x80)
                    d[x + i] = vdp_pal16[spr[x + i] & 15];
        }
}
