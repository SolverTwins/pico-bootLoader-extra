/*
 * Cliff Hanger (Stern, 1983): a Z80 at 4 MHz, a TMS9128 whose picture lies
 * over the disc's, and a Pioneer PR-8210 on one wire. The memory map, the
 * switches and the tones follow MAME's stern/cliffhgr.cpp and cliffhgr_a.cpp
 * (BSD-3-Clause, Aaron Giles and Ernesto Corvi).
 */
#include <string.h>

#include "dl_port.h"
#include "game.h"
#include "pr8210.h"
#include "tms9128.h"
#include "z80.h"

#define CPU_HZ 4000000
#define FIELD_Q8 ((uint32_t)(((uint64_t)CPU_HZ * 1000u << 8) / 59940))

z80_t ld_z80; /* 2 KB of tables: one for all the games with a Z80 */
#define cpu ld_z80
static tms9128_t vdp;
static pr8210_t pr;
static uint8_t *ram, *vram, bank, sound, inputs5, inputs6;
static const uint8_t *opt;
static uint32_t code, frac, seg_end, fields, rate;
static uint64_t cycles; /* at the start of the field */
static uint32_t tone[2], step[2];
static int32_t lp[2];
static int16_t *out;
static int out_n, out_done;

static inline uint32_t now(void)
{
    const int32_t p = (int32_t)seg_end - cpu.icount;
    return p < 0 ? 0 : (uint32_t)p;
}

/* two 555s, 696 and 327 Hz, high three quarters of the time, behind an RC */
static void DL_HOT(render)(int to)
{
    for (; out_done < to; out_done++)
    {
        int32_t s = 0;
        for (int i = 0; i < 2; i++)
        {
            tone[i] += step[i];
            const int32_t in = !(sound & (1 << i)) ? 0 : (tone[i] >> 16) < 50600 ? 9000 : -9000;
            lp[i] += (in - lp[i]) >> 4;
            s += lp[i];
        }
        s += out[out_done];
        out[out_done] = (int16_t)(s > 32767 ? 32767 : s < -32768 ? -32768 : s);
    }
}

static uint8_t none_r(z80_t *c, uint16_t a)
{
    (void)c;
    (void)a;
    return 0xff;
}
static void none_w(z80_t *c, uint16_t a, uint8_t v)
{
    (void)c;
    (void)a;
    (void)v;
}

static uint8_t banks(void)
{
    const uint8_t lives = opt[0], hints = opt[1], diff = opt[2], endless = opt[3], hanging = opt[4], shorts = opt[5];
    switch (bank)
    {
    case 1:
        return (uint8_t)((hints ? (3 - hints) << 6 | 0 : 0xc0) | (hanging ? 0x04 : 0) | (3 - lives));
    case 3:
        return (uint8_t)(0x37 | (endless ? 0 : 0x08) | (shorts ? 0x40 : 0));
    case 4:
        return (uint8_t)(0xf0 | (15 - 5 * diff));
    case 5:
        return inputs5;
    case 6:
        return inputs6;
    default:
        return 0xff;
    }
}

static uint8_t DL_HOT(port_r)(z80_t *c, uint16_t port)
{
    (void)c;
    switch (port & 0xff)
    {
    case 0x45:
        return tms_data_r(&vdp);
    case 0x50:
    case 0x51:
    case 0x52:
        return (uint8_t)(code >> (8 * (port & 3)));
    case 0x53:
        z80_set_irq_line(&cpu, 0);
        return 0;
    case 0x55:
    {
        const uint8_t v = tms_status_r(&vdp);
        z80_set_nmi_line(&cpu, 0);
        return v;
    }
    case 0x62:
        return banks();
    default:
        return 0xff;
    }
}

static void DL_HOT(port_w)(z80_t *c, uint16_t port, uint8_t v)
{
    (void)c;
    switch (port & 0xff)
    {
    case 0x44:
        tms_data_w(&vdp, v);
        break;
    case 0x46:
        if (out && ((sound ^ v) & 3))
            render((int)((uint64_t)now() * (uint32_t)out_n / (FIELD_Q8 >> 8)) < out_n
                       ? (int)((uint64_t)now() * (uint32_t)out_n / (FIELD_Q8 >> 8))
                       : out_n);
        sound = v;
        ld_log("sound", v);
        break;
    case 0x54:
        tms_ctrl_w(&vdp, v);
        z80_set_nmi_line(&cpu, tms_int(&vdp));
        break;
    case 0x60:
        bank = v == 0x0f ? 0 : v & 0x0f;
        break;
    case 0x66:
        pr_wire(&pr, v & 1, (cycles + now()) >> 2);
        break;
    default:
        break;
    }
}

static void reset(void)
{
    z80_reset(&cpu);
    cpu.icount = 0;
    memset(ram + 0x800, 0, 0x800);
    memset(vram, 0, 0x4000);
    tms_reset(&vdp, vram);
    pr_reset(&pr, &ld_player);
    bank = sound = 0;
    code = frac = 0;
    ld_overlay_serial++;
}

static void init(uint8_t *mem, const uint8_t *dips, uint32_t samplerate)
{
    ram = mem + 0xa000;
    vram = mem + 0xb000;
    opt = dips;
    rate = samplerate;
    step[0] = (uint32_t)((696ull << 32) / rate);
    step[1] = (uint32_t)((327ull << 32) / rate);
    for (int i = 0; i < 16; i++)
        memcpy(ld_overlay_rgb[i], tms_rgb[i], 3);
    z80_init(&cpu);
    cpu.read = none_r;
    cpu.write = none_w;
    cpu.in = port_r;
    cpu.out = port_w;
    for (int p = 0; p < 0xa0; p++)
        cpu.rd_page[p] = mem + (p << 8);
    for (int p = 0; p < 16; p++)
        cpu.rd_page[0xe0 + p] = cpu.wr_page[0xe0 + p] = ram + (p << 8);
    memset(ram, 0, 0x1000);
    reset();
}

static void DL_HOT(field)(uint16_t in, int16_t *audio, int n)
{
    inputs5 = (uint8_t)~((in & LD_COIN ? 0x01 : 0) | (in & (LD_B2 | LD_START1) ? 0x04 : 0) | (in & LD_START2 ? 0x08 : 0) |
                         (in & LD_B1 ? 0x10 : 0));
    inputs6 = (uint8_t)~((in & LD_UP ? 1 : 0) | (in & LD_RIGHT ? 2 : 0) | (in & LD_DOWN ? 4 : 0) | (in & LD_LEFT ? 8 : 0));
    frac += FIELD_Q8;
    const uint32_t len = frac >> 8;
    frac &= 0xff;
    out = audio;
    out_n = n;
    out_done = 0;
    ldp_vsync(&ld_player);
    /* the picture's number is in the lines above the first of its two fields */
    const uint32_t at_code = 17 * 254;
    seg_end = at_code;
    z80_run(&cpu, (int)at_code);
    if (!(fields & 1))
    {
        code = pr_code(&pr);
        if (code)
            z80_set_irq_line(&cpu, 1);
    }
    seg_end = 216 * 254;
    z80_run(&cpu, (int)(seg_end - at_code));
    const uint32_t serial = vdp.serial;
    tms_vblank(&vdp);
    z80_set_nmi_line(&cpu, tms_int(&vdp));
    seg_end = len;
    z80_run(&cpu, (int)(len - 216 * 254));
    render(n);
    out = NULL;
    cycles += len;
    fields++;
    static uint32_t shown;
    if (vdp.serial != shown || serial != shown)
    {
        shown = vdp.serial;
        ld_overlay_serial++;
    }
}

static bool DL_HOT(overlay)(int y, uint8_t row[320])
{
    return tms_line(&vdp, y - 24, row);
}

static uint8_t *nvram(uint32_t *size)
{
    *size = 0x800;
    return ram;
}

static const ld_romfile_t roms[] = {
    {"cliff_u1.bin", 0xa86ec38f, 0x2000, 0x0000, 0xff}, {"cliff_u2.bin", 0xb8d33b6b, 0x2000, 0x2000, 0xff},
    {"cliff_u3.bin", 0x75a64cd2, 0x2000, 0x4000, 0xff}, {"cliff_u4.bin", 0x906b2af1, 0x2000, 0x6000, 0xff},
    {"cliff_u5.bin", 0x5922e710, 0x2000, 0x8000, 0xff},
};
static const char *const n_lives[] = {"3", "4", "5", "6"};
static const char *const n_hints[] = {"Never", "After 1st mistake", "After 2nd mistake", "After 3rd mistake"};
static const char *const n_diff[] = {"Easy", "Medium", "Hard", "Hardest"};
static const char *const n_onoff[] = {"Off", "On"};
static const ld_dip_t dips[] = {
    {"Lives", n_lives, 4, 2},          {"Move hints", n_hints, 4, 1},   {"Difficulty", n_diff, 4, 0},
    {"Endless lives", n_onoff, 2, 0},  {"Hanging scene", n_onoff, 2, 1}, {"Short scenes", n_onoff, 2, 0},
};

const ld_game_t game_cliff = {
    "Cliff Hanger", "Stern, 1983", "CLIFFHGR", "cliffhgr.zip", "cliff.pld", "cliff.txt", roms, 5, 1, 0xa000, dips, 6, 1, 160,
    init, reset, field, overlay, nvram,
};
