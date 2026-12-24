/*
 * Super Don Quix-ote (Universal, 1984): a Z80 at 2.5 MHz, a map of 32x32 tiles
 * over the disc's picture, an SN76496 and a Pioneer LD-V1000. After MAME's
 * universal/superdq.cpp (BSD-3-Clause, Ernesto Corvi).
 */
#include <string.h>

#include "dl_port.h"
#include "game.h"
#include "ldv1000.h"
#include "psg.h"
#include "z80.h"

#define CPU_HZ 2500000
#define FIELD_Q8 ((uint32_t)(((uint64_t)CPU_HZ * 1000u << 8) / 59940))

extern z80_t ld_z80; /* in g_cliff.c */
#define cpu ld_z80
static ldv1000_t ldv;
static psg_t psg;
static uint8_t *ram, *tiles, *gfx, *prom;
static uint8_t in0, in1, status, command, io;
static const uint8_t *opt;
static uint32_t frac, seg_end, rate;
static int16_t *out;
static int out_n, out_done;

static inline uint32_t now(void)
{
    const int32_t p = (int32_t)seg_end - cpu.icount;
    return p < 0 ? 0 : (uint32_t)p;
}

static bool stale;
static void look(void);

static void colours(void)
{
    /* 820, 390 and 200 ohm on red and green, 390 and 200 on blue */
    static const uint8_t w3[8] = {0, 36, 73, 109, 146, 182, 219, 255}, w2[4] = {0, 86, 169, 255};
    for (int i = 0; i < 32; i++)
    {
        const uint8_t c = prom[i];
        uint8_t *o = ld_overlay_rgb[i];
        o[0] = w3[c >> 5];
        o[1] = w3[(c >> 2) & 7];
        o[2] = w2[c & 3];
    }
    memset(ld_overlay_rgb[17], 0, 3);
    memcpy(ld_overlay_rgb[16], ld_overlay_rgb[0], 3); /* see overlay() */
}

static uint8_t none_r(z80_t *c, uint16_t a)
{
    (void)c;
    (void)a;
    return 0xff;
}

static void DL_HOT(mem_w)(z80_t *c, uint16_t a, uint8_t v)
{
    (void)c;
    if (a >= 0x5c00 && a < 0x6000 && tiles[a & 0x3ff] != v)
    {
        tiles[a & 0x3ff] = v;
        ld_overlay_serial++;
        stale = true;
    }
}

static uint8_t DL_HOT(port_r)(z80_t *c, uint16_t port)
{
    (void)c;
    const uint8_t diff = opt[0], lives = opt[1], bonus = opt[2], endless = opt[3];
    static const uint8_t l[4] = {0x00, 0x30, 0x20, 0x10}; /* 2 3 4 5 */
    switch (port & 0xff)
    {
    case 0:
        return in0;
    case 1:
        return in1;
    case 2:
        return (uint8_t)((3 - diff) | 0x04 | (bonus ? 0x08 : 0) | l[lives] | (endless ? 0 : 0x40) | 0x80);
    case 4:
        return status;
    default:
        return 0xff;
    }
}

static void DL_HOT(port_w)(z80_t *c, uint16_t port, uint8_t v)
{
    (void)c;
    switch (port & 0xff)
    {
    case 0:
        command = v;
        break;
    case 4:
        if (out)
        {
            int to = (int)((uint64_t)now() * (uint32_t)out_n / (FIELD_Q8 >> 8));
            to = to > out_n ? out_n : to;
            if (to > out_done)
            {
                psg_render(&psg, out + out_done, to - out_done, 5000);
                out_done = to;
            }
        }
        psg_write(&psg, v);
        break;
    case 8:
        if (v & 0x40)
            z80_set_irq_line(&cpu, 0);
        if ((v ^ io) & 0x82)
            ld_overlay_serial++;
        if ((v ^ io) & 0x80)
            ld_log("video", v >> 7);
        io = v;
        ld_blank = !(v & 0x80);
        break;
    default:
        break;
    }
}

static void reset(void)
{
    z80_reset(&cpu);
    cpu.icount = 0;
    memset(ram, 0, 0x800);
    memset(tiles, 0, 0x400);
    ldv_reset(&ldv);
    psg_reset(&psg, CPU_HZ, rate);
    status = 0;
    command = 0xff;
    io = 0;
    stale = true;
    ld_blank = true;
    ld_overlay_serial++;
}

static void init(uint8_t *mem, const uint8_t *dips, uint32_t samplerate)
{
    gfx = mem + 0x4000;
    prom = mem + 0x6000;
    ram = mem + 0x6100;
    tiles = mem + 0x6900;
    opt = dips;
    rate = samplerate;
    colours();
    look();
    z80_init(&cpu);
    cpu.read = none_r;
    cpu.write = mem_w;
    cpu.in = port_r;
    cpu.out = port_w;
    for (int p = 0; p < 0x40; p++)
        cpu.rd_page[p] = mem + (p << 8);
    for (int p = 0; p < 8; p++)
        cpu.rd_page[0x40 + p] = cpu.wr_page[0x40 + p] = ram + (p << 8);
    for (int p = 0; p < 4; p++)
        cpu.rd_page[0x5c + p] = tiles + (p << 8);
    ldv_init(&ldv, &ld_player);
    reset();
}

static void DL_HOT(field)(uint16_t in, int16_t *audio, int n)
{
    in0 = (uint8_t)~((in & LD_LEFT ? 0x02 : 0) | (in & LD_DOWN ? 0x08 : 0) | (in & LD_RIGHT ? 0x20 : 0) | (in & LD_UP ? 0x80 : 0));
    in1 = (uint8_t)~((in & LD_COIN ? 0x08 : 0) | (in & (LD_B1 | LD_B2) ? 0x30 : 0) | (in & LD_START2 ? 0x40 : 0) |
                     (in & LD_START1 ? 0x80 : 0) | (in & LD_SERVICE ? 0x01 : 0));
    frac += FIELD_Q8;
    const uint32_t len = frac >> 8;
    frac &= 0xff;
    out = audio;
    out_n = n;
    out_done = 0;
    ldp_vsync(&ld_player);
    status = ldv_read(&ldv);
    if (command != 0xff)
        ld_log("command", command);
    ldv_write(&ldv, command);
    z80_set_irq_line(&cpu, 1);
    seg_end = len;
    z80_run(&cpu, (int)len);
    psg_render(&psg, audio + out_done, n - out_done, 5000);
    out = NULL;
}

static uint8_t seen[256];  /* tiles with something to see */
/* stale: the tiles have changed since lines was made */
static uint32_t lines;     /* the rows of tiles with one of those */

static void look(void)
{
    for (int t = 0; t < 256; t++)
    {
        seen[t] = 0;
        for (int i = 0; i < 64; i++)
        {
            const uint8_t k = i & 1 ? gfx[32 * t + i / 2] & 15 : gfx[32 * t + i / 2] >> 4;
            seen[t] |= (k != 7 && k != 15 ? 1 : 0); /* the second bank is all hidden */
        }
    }
}

/* a row of tiles; the program uses the first 28 columns and 28 rows, which go
 * in the middle of the screen */
static uint8_t DL_HOT(tile_row)(int y, uint8_t *row)
{
    if (!(lines >> (y >> 3) & 1))
        return 0;
    const uint8_t *t = tiles + ((y >> 3) << 5), *g = gfx + ((y & 7) << 2);
    uint8_t any = 0;
    for (int c = 0; c < 32; c++, row += 8)
    {
        if (!seen[t[c]])
            continue;
        const uint32_t w = *(const uint32_t *)(g + (t[c] << 5));
        for (int i = 0; i < 8; i++)
        {
            const uint8_t k = (w >> (4 * (i ^ 1))) & 15;
            any |= row[i] = k == 7 || k == 15 ? 0 : k ? k : 16; /* colour 0 is one that shows */
        }
    }
    return any;
}

static bool DL_HOT(overlay)(int y, uint8_t row[320])
{
    if (stale)
    {
        stale = false;
        lines = 0;
        for (int i = 0; i < 0x400; i++)
            lines |= (uint32_t)seen[tiles[i]] << (i >> 5);
    }
    if ((io & 2) || !((lines >> (y >> 3) | (y ? lines >> ((y - 1) >> 3) : 0)) & 1))
        return false;
    memset(row, 0, 320);
    uint8_t any = tile_row(y, row + 48);
    if (opt[4])
    {
        /* yellow letters over a yellow sky: a black pixel under and beside each */
        uint8_t up[256];
        memset(up, 0, sizeof(up));
        any |= y ? tile_row(y - 1, up) : 0;
        if (any)
            for (int x = 255; x > 0; x--)
                if (!row[48 + x] && (row[47 + x] || up[x - 1] || up[x]))
                    row[48 + x] = 17;
    }
    return any;
}

static const ld_romfile_t roms[] = {
    {"sdq-prog.bin", 0x96b931e2, 0x4000, 0x0000, 0xff},
    {"sdq-char.bin", 0x5fb0e440, 0x2000, 0x4000, 0xff},
    {"sdq-cprm.bin", 0x96701569, 0x20, 0x6000, 0xff},
};
static const char *const n_diff[] = {"Easy", "Normal", "Hard", "Very hard"};
static const char *const n_lives[] = {"2", "3", "4", "5"};
static const char *const n_bonus[] = {"Never", "100000"};
static const char *const n_onoff[] = {"Off", "On"};
static const ld_dip_t dips[] = {
    {"Difficulty", n_diff, 4, 0},
    {"Lives", n_lives, 4, 3},
    {"Extra life", n_bonus, 2, 1},
    {"Endless lives", n_onoff, 2, 0},
    {"Shadow of the text", n_onoff, 2, 1},
};

const ld_game_t game_sdq = {
    "Super Don Quix-ote", "Universal, 1984", "SUPERDQ", "superdq.zip", "sdq.pld", "sdq.txt", roms, 3, 1, 0x6020, dips, 5, 1, 160,
    init, reset, field, overlay, 0,
};
