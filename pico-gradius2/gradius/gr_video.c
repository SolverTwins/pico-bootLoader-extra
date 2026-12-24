/*
 * The picture, after MAME's konami/twin16_v.cpp (license BSD-3-Clause, Phil
 * Stroffolino), konami/gradius3.cpp (Nicola Salmoria) and konami/k052109.cpp,
 * k051960.cpp (Fabio Priuli, Acho A. Tang, R. Belmont), all BSD-3-Clause.
 *
 * Twin16. Two layers of 64x64 characters of 8x8, each scrolled as a whole; a
 * map word is the character (bits 0-12) and the palette (13-15), and bit 15
 * also puts the character over the sprites in one of the four orders of bits
 * 2-3 of the video register (screen_update_twin16). The sprites are those of
 * the list the preprocessor made, 512 at most, 16 to 128 pixels wide and
 * high, front to back; pen 15 darkens what is under it. The text layer is
 * always in front.
 *
 * Gradius III. The K052109's three layers of 64x32 characters, two of them
 * scrolled by the layer, by line or by column; the K051960's sprites, 128 of
 * 1x1 to 8x8 cells of 16x16 pixels, zoomed, front to back, each with the
 * layers that cover it; pen 15 may darken.
 *
 * All the pixels are 4 bits, four to a 16-bit word, the first in its top
 * bits. Drawn in bands of rows (gr_render_rows), each complete before the
 * next: a row's layers with their priority per pixel, then the sprites that
 * cross the band, front to back, then the text. Flip screen is not drawn.
 */
#include "gr_internal.h"

#define BAND 16 /* rows at a time at most */

static uint16_t GR_RAM_DATA pal16[2048]; /* the palette in the canvas's format */
static uint8_t GR_RAM_DATA dark5[32];    /* a gun of 5 bits, darkened */

/* a pixel's priority: which layers are there, and whether a sprite is */
static uint8_t GR_RAM_DATA prio[BAND][GR_W];
#define OCCUPIED 0x80

/* The host harness's choice of what is drawn (--layers): bit 0 the layers,
 * bit 1 the sprites, bit 2 the text. */
int gr_video_mask = 7;

/* ---------------------------------------------------------------------------
 * Colours
 * ------------------------------------------------------------------------ */

static inline uint16_t GR_HOT(pack)(unsigned r, unsigned g, unsigned b) /* 5 bits each */
{
    switch (m.fmt)
    {
    case GR_FMT_RGB444:
        return (uint16_t)(((r >> 1) << 8) | ((g >> 1) << 4) | (b >> 1));
    case GR_FMT_RGB565:
        return (uint16_t)((r << 11) | (((g << 1) | (g >> 4)) << 5) | b);
    default:
        return (uint16_t)((r << 10) | (g << 5) | b);
    }
}

static void GR_HOT(update_palette)(void)
{
    if (m.gradius3)
        for (int i = 0; i < 2048; i++)
        {
            const unsigned v = m.pal[i];
            pal16[i] = pack((v >> 10) & 31, (v >> 5) & 31, v & 31);
        }
    else
        for (int i = 0; i < 1024; i++)
        {
            const unsigned v = (unsigned)(m.pal[2 * i] << 8) | m.pal[2 * i + 1];
            pal16[i] = pack(v & 31, (v >> 5) & 31, (v >> 10) & 31);
        }
    m.pal_dirty = 0;
    m.stats.palette_rebuilds++;
}

/* what a shadow leaves of a pixel of the canvas */
static inline uint16_t GR_HOT(darken)(unsigned p)
{
    switch (m.fmt)
    {
    case GR_FMT_RGB444:
        return (uint16_t)(((dark5[(p >> 7) & 30] >> 1) << 8) | ((dark5[(p >> 3) & 30] >> 1) << 4) |
                          (dark5[(p << 1) & 30] >> 1));
    case GR_FMT_RGB565:
        return (uint16_t)((dark5[p >> 11] << 11) | (dark5[(p >> 6) & 31] << 6) | dark5[p & 31]);
    default:
        return (uint16_t)((dark5[(p >> 10) & 31] << 10) | (dark5[(p >> 5) & 31] << 5) | dark5[p & 31]);
    }
}

void gr_video_init(void)
{
    /* MAME's set_shadow_factor(0.4) on the Twin16, its default of 0.6 */
    const int f = m.gradius3 ? 60 : 40;
    for (int i = 0; i < 32; i++)
        dark5[i] = (uint8_t)((i * f + 50) / 100);
    m.pal_dirty = 1;
}

/* ---------------------------------------------------------------------------
 * A row of characters
 * ------------------------------------------------------------------------ */

/* eight pixels, the first in the top bits, at x (which may be off an edge);
 * `p` is added to the priority where they are drawn */
static inline __attribute__((always_inline)) void GR_HOT(put8)(uint16_t *dst, uint8_t *pri, int x, uint32_t pix, const uint16_t *colors, int opaque,
                                uint8_t p)
{
    if (!pix && !opaque)
        return;
    if (x >= 0 && x <= GR_W - 8)
    {
        uint16_t *d = dst + x;
        uint8_t *q = pri + x;
        if (opaque)
        {
            d[0] = colors[pix >> 28];
            d[1] = colors[(pix >> 24) & 15];
            d[2] = colors[(pix >> 20) & 15];
            d[3] = colors[(pix >> 16) & 15];
            d[4] = colors[(pix >> 12) & 15];
            d[5] = colors[(pix >> 8) & 15];
            d[6] = colors[(pix >> 4) & 15];
            d[7] = colors[pix & 15];
            if (p)
                for (int i = 0; i < 8; i++)
                    q[i] |= p;
            return;
        }
        unsigned pen;
#define PIXEL(i, shift)                     \
    if ((pen = (pix >> (shift)) & 15))      \
    {                                       \
        d[i] = colors[pen];                 \
        if (p)                              \
            q[i] |= p;                      \
    }
        PIXEL(0, 28)
        PIXEL(1, 24)
        PIXEL(2, 20)
        PIXEL(3, 16)
        PIXEL(4, 12)
        PIXEL(5, 8)
        PIXEL(6, 4)
        PIXEL(7, 0)
#undef PIXEL
        return;
    }
    for (int i = 0; i < 8; i++, pix <<= 4)
    {
        const unsigned pen = pix >> 28;
        if ((pen || opaque) && (unsigned)(x + i) < GR_W)
        {
            dst[x + i] = colors[pen];
            pri[x + i] |= p;
        }
    }
}

/* ---------------------------------------------------------------------------
 * Twin16
 * ------------------------------------------------------------------------ */

#define BG_OVER_SPRITES 0x01
#define BG_NO_SHADOW 0x02

/* layer n of a raster line; the characters whose top bit is set only (which =
 * 1), clear only (0) or all (2) */
static inline __attribute__((always_inline)) void GR_HOT(twin_layer)(uint16_t *dst, uint8_t *pri, int n, int L, int which, int opaque, uint8_t p)
{
    const unsigned sx = m.scroll[2 + 2 * n] & 511, sy = (m.scroll[3 + 2 * n] + (unsigned)L) & 511;
    const uint16_t *map = &m.t.video[n][(sy >> 3) * 64];
    const unsigned row = (m.video_reg & 0x20) ? 7 - (sy & 7) : sy & 7;
    const uint16_t *tiles = m.tiles + row * 2;
    const uint16_t *colors = &pal16[512 + n * 128];
    unsigned c = sx >> 3;
    for (int x = -(int)(sx & 7); x < GR_W; x += 8, c = (c + 1) & 63)
    {
        const unsigned v = map[c];
        if (which != 2 && (int)(v >> 15) != which)
            continue;
        const uint16_t *t = tiles + (v & 0x1fff) * 16;
        put8(dst, pri, x, ((uint32_t)t[0] << 16) | t[1], colors + ((v >> 13) << 4), opaque, p);
    }
}

/* Screen flip, bits of the video register: the game turns its picture itself,
 * for the way its monitor is mounted. Gradius II sets FLIPY all the time. */
#define FLIPY 0x01
#define FLIPX 0x02

static void GR_HOT(mirror)(uint16_t *dst, uint8_t *pri)
{
    for (int a = 0, b = GR_W - 1; a < b; a++, b--)
    {
        const uint16_t t = dst[a];
        dst[a] = dst[b];
        dst[b] = t;
        const uint8_t p = pri[a];
        pri[a] = pri[b];
        pri[b] = p;
    }
}

static void GR_HOT(twin_row)(uint16_t *dst, uint8_t *pri, int L)
{
    if (m.video_reg & FLIPY)
        L = 255 - L;
    switch ((m.video_reg >> 2) & 3)
    {
    case 0:
        twin_layer(dst, pri, 1, L, 2, 1, 0);
        twin_layer(dst, pri, 0, L, 2, 0, 0);
        break;
    case 1:
        twin_layer(dst, pri, 1, L, 2, 1, 0);
        twin_layer(dst, pri, 0, L, 2, 0, BG_OVER_SPRITES);
        break;
    case 2:
        twin_layer(dst, pri, 0, L, 2, 1, 0);
        twin_layer(dst, pri, 0, L, 2, 0, BG_NO_SHADOW);
        twin_layer(dst, pri, 1, L, 2, 0, 0);
        break;
    default:
        twin_layer(dst, pri, 0, L, 2, 1, 0);
        twin_layer(dst, pri, 1, L, 0, 0, 0);
        twin_layer(dst, pri, 1, L, 1, 0, BG_OVER_SPRITES | BG_NO_SHADOW);
        break;
    }
    if (m.video_reg & FLIPX)
        mirror(dst, pri);
}

static void GR_HOT(twin_text)(uint16_t *dst, int L)
{
    static uint8_t none[GR_W];
    const unsigned mx = (m.video_reg & FLIPX) ? 0x2000 : 0;
    if (m.video_reg & FLIPY)
        L = 255 - L;
    const uint16_t *map = &m.t.fix[(L >> 3) * 64];
    const uint8_t *chars = m.part[GR_P_FIX];
    for (int c = 0; c < 40; c++)
    {
        const unsigned v = map[c];
        const unsigned row = (v & 0x4000) ? 7 - (L & 7) : L & 7;
        const uint8_t *t = chars + (v & 0x1ff) * 32 + row * 4;
        uint32_t pix = ((uint32_t)t[0] << 24) | ((uint32_t)t[1] << 16) | ((uint32_t)t[2] << 8) | t[3];
        if (!pix)
            continue;
        if ((v ^ mx) & 0x2000)
        {
            pix = __builtin_bswap32(pix);
            pix = ((pix >> 4) & 0x0f0f0f0fu) | ((pix & 0x0f0f0f0fu) << 4);
        }
        put8(dst, none, mx ? GR_W - 8 - c * 8 : c * 8, pix, &pal16[((v >> 9) & 15) * 16], 0, 0);
    }
}

typedef struct
{
    int16_t x, y;        /* the top left, y in the picture */
    uint16_t w, h;
    const uint16_t *pix; /* its first row */
    const uint16_t *colors;
    uint8_t flipx, flipy;
    /* Gradius III: zoomed cells */
    uint8_t zw, zh; /* a cell's size drawn */
    uint8_t mask;   /* the layers that cover it */
    uint8_t shadow; /* b0 pen 15 darkens, b1 the others do */
} sprite_t;

#define MAX_SPRITES 512
static sprite_t sprites[MAX_SPRITES]; /* front to back */
static int nsprites;

static void GR_HOT(twin_sprites)(void)
{
    static const uint32_t bank[4] = {0, 0x40000, 0x80000, 0};
    const uint16_t *gfx = (const uint16_t *)m.part[GR_P_GFX];
    nsprites = 0;
    for (int i = 0x7fc; i >= 0; i -= 4)
    {
        const uint16_t *s = &m.t.sprite_show[i];
        const unsigned attr = s[3];
        unsigned code = s[0];
        if (code == 0xffff || !(attr & 0x8000))
            continue;
        const int h = 16 << ((attr >> 6) & 3), w = 16 << ((attr >> 4) & 3);
        int x = s[1], y = s[2];
        if (m.video_reg & FLIPY)
            y = 256 - (y > 65000 ? y - 65536 : y) - h;
        if (m.video_reg & FLIPX)
            x = 320 - (x > 65000 ? x - 65536 : x) - w;
        if (x >= 320)
            x -= 65536;
        if (y >= 256)
            y -= 65536;
        if (x + w <= 0 || y + h <= GR_FIRST_LINE || y >= GR_VBLANK_LINE)
            continue;
        const unsigned b = (code >> 12) & 3;
        const uint16_t *pix = b == 3 ? m.sprite_ram : gfx + bank[b] + ((b == 2 && (code & 0x4000)) ? 0x40000 : 0);
        code &= 0xfff;
        if ((h & w) == 64)
            code &= ~8u;
        else if ((h & w) == 32)
            code &= ~3u;
        else if ((h | w) == 48)
            code &= ~1u;
        sprite_t *o = &sprites[nsprites++];
        o->x = (int16_t)x;
        o->y = (int16_t)(y - GR_FIRST_LINE);
        o->w = (uint16_t)w;
        o->h = (uint16_t)h;
        /* a sprite in RAM may run over its end: MAME reads on, here it is cut */
        uint32_t left = b == 3 ? 0x10000 - code * 0x40 : 0x100000 - (uint32_t)(pix - gfx) - code * 0x40;
        if (code * 0x40 >= (b == 3 ? 0x10000u : 0x100000u))
        {
            nsprites--;
            continue;
        }
        if ((uint32_t)(w * h / 4) > left)
            o->h = (uint16_t)(left / (unsigned)(w / 4));
        o->pix = pix + code * 0x40;
        o->colors = &pal16[((attr & 15) + 16) * 16];
        o->flipy = ((attr >> 9) ^ m.video_reg) & 1;
        o->flipx = ((attr >> 8) ^ (m.video_reg >> 1)) & 1;
    }
    m.stats.sprites_drawn = (uint32_t)nsprites;
}

static void GR_HOT(twin_draw_sprite)(const sprite_t *s, uint16_t *fb, int stride, int y0, int y1)
{
    int a = s->y < y0 ? y0 : s->y, b = s->y + s->h;
    if (b > y1)
        b = y1;
    const int words = s->w / 4;
    for (int y = a; y < b; y++)
    {
        const int row = s->flipy ? s->h - 1 - (y - s->y) : y - s->y;
        const uint16_t *src = s->pix + row * words;
        uint16_t *dst = fb + (y - y0) * stride;
        uint8_t *pri = prio[y - y0];
        for (int k = 0; k < words; k++)
        {
            unsigned pix = src[k];
            if (!pix)
                continue;
            int x = s->flipx ? s->x + s->w - 1 - 4 * k : s->x + 4 * k;
            const int step = s->flipx ? -1 : 1;
            for (int i = 0; i < 4; i++, x += step, pix <<= 4)
            {
                const unsigned pen = (pix >> 12) & 15;
                if (!pen || (unsigned)x >= GR_W || (pri[x] & OCCUPIED))
                    continue;
                if (pen == 15)
                {
                    if (!(pri[x] & BG_NO_SHADOW))
                        dst[x] = darken(dst[x]);
                }
                else if (!(pri[x] & BG_OVER_SPRITES))
                    dst[x] = s->colors[pen];
                pri[x] |= OCCUPIED;
            }
        }
    }
}

/* ---------------------------------------------------------------------------
 * Gradius III
 * ------------------------------------------------------------------------ */

/* The scroll of layers A and B, worked out once a frame (the K052109's
 * tilemap_update): X by raster line or one, Y by column of the layer or one */
static struct
{
    uint8_t by_line, by_col;
    uint16_t x[256];
    uint8_t y[64];
} scroll[2];

static void GR_HOT(g3_scroll)(void)
{
    const uint8_t *ram = m.g.k52;
    const unsigned ctrl = ram[0x1c80];
    for (int n = 0; n < 2; n++)
    {
        const uint8_t *xs = ram + 0x1a00 + 0x2000 * n, *ys = ram + 0x1800 + 0x2000 * n;
        const unsigned mode = n ? (ctrl >> 3) & 7 : ctrl & 7; /* bits 0-1 by line, 2 by column */
        const uint8_t y = ys[0x0c];
        scroll[n].by_line = scroll[n].by_col = 0;
        scroll[n].y[0] = y;
        scroll[n].x[0] = (uint16_t)(xs[0] | (xs[1] << 8));
        if ((mode & 3) >= 2)
        {
            scroll[n].by_line = 1;
            for (int L = 0; L < 256; L++)
            {
                /* by eight lines of the layer, or by line of the screen */
                const int o = (mode & 3) == 3 ? L : ((((((L + y) & 255) >> 3) - (y >> 3)) & 31) * 8);
                scroll[n].x[L] = (uint16_t)(xs[2 * o] | (xs[2 * o + 1] << 8));
            }
        }
        else if (mode & 4)
        {
            scroll[n].by_col = 1;
            for (int c = 0; c < 64; c++)
                scroll[n].y[(c + (scroll[n].x[0] >> 3)) & 63] = ys[c];
        }
    }
}

/* layer n (0 the fixed one, 1 A, 2 B) of a raster line */
static void GR_HOT(g3_layer)(uint16_t *dst, uint8_t *pri, int n, int L, int opaque, uint8_t p)
{
    static const uint16_t colorbase[3] = {0, 512, 768};
    const uint8_t *color = m.g.k52 + 0x800 * n, *video = color + 0x2000;
    const uint16_t *colors = &pal16[colorbase[n]];
    const int flips = m.g.k52[0x1e80] & 4;
    /* the picture starts at x = 96, and A and B are drawn 6 to the right */
    unsigned sx = 96;
    if (n)
        sx += scroll[n - 1].x[scroll[n - 1].by_line ? L : 0] - 6u;
    sx &= 511;
    unsigned c = sx >> 3;
    unsigned ty = (unsigned)L;
    if (n && !scroll[n - 1].by_col)
        ty += scroll[n - 1].y[0];
    ty &= 255;
    for (int x = -(int)(sx & 7); x < GR_W; x += 8, c = (c + 1) & 63)
    {
        if (n && scroll[n - 1].by_col)
            ty = ((unsigned)L + scroll[n - 1].y[c]) & 255;
        const unsigned i = (ty >> 3) * 64 + c;
        const unsigned a = color[i];
        const unsigned code = video[i] | ((a & 1) << 8) | ((a & 0x1c) << 7);
        const unsigned row = ((a & 2) && flips) ? 7 - (ty & 7) : ty & 7;
        const uint16_t *t = m.tiles + code * 16 + row * 2;
        put8(dst, pri, x, ((uint32_t)t[0] << 16) | t[1], colors + (a >> 5) * 16, opaque, p);
    }
}

static void GR_HOT(g3_row)(uint16_t *dst, uint8_t *pri, int L)
{
    if (!m.priority)
    {
        g3_layer(dst, pri, 1, L, 1, 2);
        g3_layer(dst, pri, 2, L, 0, 4);
        g3_layer(dst, pri, 0, L, 0, 1);
    }
    else
    {
        g3_layer(dst, pri, 0, L, 1, 1);
        g3_layer(dst, pri, 1, L, 0, 2);
        g3_layer(dst, pri, 2, L, 0, 4);
    }
}

static void GR_HOT(g3_sprites)(void)
{
    static const uint8_t width[8] = {1, 2, 1, 2, 4, 2, 4, 8}, height[8] = {1, 1, 2, 2, 2, 4, 4, 8};
    static const uint8_t xofs[8] = {0, 1, 4, 5, 16, 17, 20, 21}, yofs[8] = {0, 2, 8, 10, 32, 34, 40, 42};
    /* the layers in front of a sprite, by the priority register and bits 5-6
     * of its colour */
    static const uint8_t cover[2][4] = {{1 | 4, 1, 1 | 4, 7}, {2 | 4, 4, 0, 7}};
    const uint8_t *ram = m.g.obj;
    const unsigned cfg = m.k51937[1] & 7;
    int16_t list[128];
    for (int i = 0; i < 128; i++)
        list[i] = -1;
    for (int o = 0; o < 0x400; o += 8)
        if (ram[o] & 0x80)
            list[(ram[o] & 0x7f) ^ 0x7f] = (int16_t)o;
    nsprites = 0;
    for (int k = 0; k < 128; k++)
    {
        if (list[k] < 0)
            continue;
        const uint8_t *s = ram + list[k];
        const unsigned color = s[3];
        const int shadow = ((!(cfg & 4) && ((cfg & 2) || (color & 0x80))) ? 1 : 0) ^ (int)(cfg & 1);
        unsigned code = s[2] | ((s[1] & 0x1fu) << 8) | ((color & 1) << 13);
        const int size = s[1] >> 5, w = width[size], h = height[size];
        if (w >= 2) code &= ~0x01u;
        if (h >= 2) code &= ~0x02u;
        if (w >= 4) code &= ~0x04u;
        if (h >= 4) code &= ~0x08u;
        if (w >= 8) code &= ~0x10u;
        if (h >= 8) code &= ~0x20u;
        const int ox = ((s[6] << 8) | s[7]) & 0x1ff, oy = 256 - (((s[4] << 8) | s[5]) & 0x1ff);
        const int zx = 512 * (128 - (s[6] >> 2)), zy = 512 * (128 - (s[4] >> 2));
        for (int y = 0; y < h; y++)
        {
            const int sy = oy + ((zy * y + (1 << 11)) >> 12);
            const int zh = oy + ((zy * (y + 1) + (1 << 11)) >> 12) - sy;
            if (!zh || sy + zh <= GR_FIRST_LINE || sy >= GR_VBLANK_LINE)
                continue;
            for (int x = 0; x < w; x++)
            {
                const int px = ox + ((zx * x + (1 << 11)) >> 12);
                const int zw = ox + ((zx * (x + 1) + (1 << 11)) >> 12) - px;
                const int sx = (px & 0x1ff) - 96;
                if (!zw || sx <= -zw || sx >= GR_W || nsprites == MAX_SPRITES)
                    continue;
                const unsigned c = code + xofs[(s[6] & 2) ? w - 1 - x : x] + yofs[(s[4] & 2) ? h - 1 - y : y];
                sprite_t *o = &sprites[nsprites++];
                o->x = (int16_t)sx;
                o->y = (int16_t)(sy - GR_FIRST_LINE);
                o->zw = (uint8_t)zw;
                o->zh = (uint8_t)zh;
                o->w = (uint16_t)((16 << 11) / zw); /* source pixels per pixel drawn, 5.11 */
                o->h = (uint16_t)((16 << 11) / zh);
                o->pix = (const uint16_t *)m.part[GR_P_GFX] + (c & 0x3fff) * 64;
                o->colors = &pal16[256 + ((color & 0x1e) << 3)];
                o->flipx = (s[6] >> 1) & 1;
                o->flipy = (s[4] >> 1) & 1;
                o->mask = cover[m.priority ? 1 : 0][(color >> 5) & 3];
                o->shadow = (uint8_t)(shadow | ((cfg & 1) << 1));
            }
        }
    }
    m.stats.sprites_drawn = (uint32_t)nsprites;
}

static void GR_HOT(g3_draw_sprite)(const sprite_t *s, uint16_t *fb, int stride, int y0, int y1)
{
    int a = s->y < y0 ? y0 : s->y, b = s->y + s->zh;
    if (b > y1)
        b = y1;
    for (int y = a; y < b; y++)
    {
        const unsigned v = ((unsigned)(s->flipy ? s->zh - 1 - (y - s->y) : y - s->y) * s->h) >> 11;
        /* four cells of 8x8: the right ones 16 words on, the lower ones 32 */
        const uint16_t *src = s->pix + (v & 7) * 2 + (v >> 3) * 32;
        const uint32_t pix[2] = {((uint32_t)src[0] << 16) | src[1], ((uint32_t)src[16] << 16) | src[17]};
        if (!(pix[0] | pix[1]))
            continue;
        uint16_t *dst = fb + (y - y0) * stride;
        uint8_t *pri = prio[y - y0];
        for (int i = 0; i < s->zw; i++)
        {
            const int x = s->x + i;
            if ((unsigned)x >= GR_W)
                continue;
            const unsigned u = ((unsigned)(s->flipx ? s->zw - 1 - i : i) * s->w) >> 11;
            const unsigned pen = (pix[u >> 3] >> (28 - 4 * (u & 7))) & 15;
            if (!pen || (pri[x] & OCCUPIED))
                continue;
            if (s->shadow && (s->shadow & (pen == 15 ? 1 : 2)))
            {
                /* a shadow darkens once, and does not hide what is behind it */
                if (!(pri[x] & (s->mask | 0x40)))
                {
                    dst[x] = darken(dst[x]);
                    pri[x] |= 0x40;
                }
                continue;
            }
            if (!(pri[x] & s->mask))
                dst[x] = s->colors[pen];
            pri[x] |= OCCUPIED;
        }
    }
}

/* ---------------------------------------------------------------------------
 * The picture
 * ------------------------------------------------------------------------ */

void GR_HOT(gr_render_begin)(void)
{
    if (m.set < 0)
        return;
    if (m.pal_dirty)
        update_palette();
    if (m.gradius3)
    {
        g3_scroll();
        g3_sprites();
    }
    else
        twin_sprites();
}

static void GR_HOT(band)(uint16_t *fb, int stride, int y0, int y1)
{
    GR_PROF_START(t0);
    memset(prio, 0, sizeof(prio));
    for (int y = y0; y < y1; y++)
    {
        uint16_t *dst = fb + (y - y0) * stride;
        if (!(gr_video_mask & 1))
        {
            for (int x = 0; x < GR_W; x++)
                dst[x] = pal16[0];
            continue;
        }
        if (m.gradius3)
            g3_row(dst, prio[y - y0], y + GR_FIRST_LINE);
        else
            twin_row(dst, prio[y - y0], y + GR_FIRST_LINE);
    }
    GR_PROF_ADD(5, t0);
    GR_PROF_START(t1);
    if (gr_video_mask & 2)
        for (int k = 0; k < nsprites; k++)
        {
            const sprite_t *s = &sprites[k];
            const int h = m.gradius3 ? s->zh : s->h;
            if (s->y >= y1 || s->y + h <= y0)
                continue;
            if (m.gradius3)
                g3_draw_sprite(s, fb, stride, y0, y1);
            else
                twin_draw_sprite(s, fb, stride, y0, y1);
        }
    GR_PROF_ADD(6, t1);
    if (!m.gradius3 && (gr_video_mask & 4))
        for (int y = y0; y < y1; y++)
            twin_text(fb + (y - y0) * stride, y + GR_FIRST_LINE);
    GR_PROF_ADD(4, t0);
}

void GR_HOT(gr_render_rows)(uint16_t *fb, int stride, int y0, int y1)
{
    if (m.set < 0)
        return;
    for (; y0 < y1; y0 += BAND, fb += BAND * stride)
        band(fb, stride, y0, y0 + BAND < y1 ? y0 + BAND : y1);
}
