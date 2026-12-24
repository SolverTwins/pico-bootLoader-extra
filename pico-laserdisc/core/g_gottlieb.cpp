/*
 * The laserdisc board of Gottlieb, later Mylstar: M.A.C.H. 3 (1983), Us vs.
 * Them and Cobra Command (1984). An 8088 at 5 MHz, a screen of tiles and 64
 * sprites over the disc's picture, a Pioneer PR-8210 on a serial line, and a
 * sound board with two 6502s, two AY-3-8913s, a DAC and a chip that speaks.
 *
 * After MAME's gottlieb.cpp and gottlieb_a.cpp (BSD-3-Clause, Fabrice Frances,
 * Aaron Giles). M.A.C.H. 3 finds what there is to shoot at in the disc's
 * right sound channel, a block of 1024 bytes every 53 pictures; Daphne's
 * m3target.bin holds these blocks, and Hypseus' mach3.cpp (GPL-3.0-or-later,
 * Mark Broadhead, Warren Ondras and others) tells when each one is there.
 */
#include <string.h>

#include "ay8910.h"
#include "dl_port.h"
#include "game.h"
#include "m6502.h"
#include "pr8210.h"
#include "sp0250.h"
#include "v30.h"

/* The V30 needs fewer clocks than an 8088 for the same work */
#define MAIN_LEN (2350000 * 100 / 5994)
#define SOUND_LEN (1000000 * 100 / 5994)
#define SLICES 16
#define SEARCH_FIELDS 40 /* the picture is away for so long at least */

/* the game's memory */
#define M_ROM 0x00000 /* 6000-ffff */
#define M_RAM 0x0a000 /* 0000-2fff */
#define M_YROM 0x0d000
#define M_VRAM 0x0f000
#define M_SPR 0x0f400
#define M_PAL 0x0f500
#define M_YRAM 0x0f600
#define M_DRAM 0x0fa00
#define M_SIX 0x0fe00
/* and what is in PSRAM */
#define X_BG 0x00000
#define X_SPR 0x02000    /* as in the ROMs, a plane each 4000 */
#define X_DOTS 0x12000   /* 512 of 16x16, 4 bits a dot */
#define X_DROM 0x22000   /* its 6502 mostly waits */
#define X_TARGETS 0x24000
#define TARGETS 971776
#define X_SIZE (X_TARGETS + TARGETS)

enum { MACH3, UVT, COBRA };

extern v30_cpu ld_v30; /* in g_dlair2.cpp */
#define cpu ld_v30
static m6502_t *six; /* in the game's memory, 2 KB each */
#define ycpu six[0]
#define dcpu six[1]
static ay8910_t ay[2];
static sp0250_t sp;
static pr8210_t pr;
static uint8_t *mem;
static const uint8_t *opt;
static int which;
static uint32_t rate, fields;
static uint8_t in1, in4;

/* the main board */
static int32_t main_end;       /* the time cpu.run() stops at, in this field */
static uint64_t field_us;      /* the start of the field */
static uint8_t control, select_status, philips[3], video_on;
static uint64_t ready_at;      /* when the last command is through */
static uint32_t lost;          /* fields until there is a picture again */
static uint8_t seeks, last_cmd, audio_ready;
static uint32_t audio_block, audio_at, seen_frame;
static bool have_targets;

/* the sound board */
static int32_t y_end, d_end, nmi_at;
static uint8_t s_last, y_latch, d_latch, s_control, psg_latch, psg_data, psg_reg[2], sp_latch, nmi_rate, dac, dacvol;
static int16_t *out;
static int out_n, ay_done, dac_done;
static uint32_t sp_phase, sp_step;
static int32_t sp_from, sp_to, dac_dc;

/* --- sound ---------------------------------------------------------------- */

static inline int32_t y_now(void) { return y_end - ycpu.icount; }
static inline int32_t d_now(void) { return d_end - dcpu.icount; }
static inline int to_sample(int32_t t)
{
    const int s = (int)((uint32_t)(t < 0 ? 0 : t) * (uint32_t)out_n / SOUND_LEN);
    return s > out_n ? out_n : s;
}

static void DL_HOT(speak)(int to)
{
    /* the DAC and the speech: both change what the other must not miss */
    for (; dac_done < to; dac_done++)
    {
        const uint32_t was = sp_phase;
        sp_phase += sp_step;
        if (sp_phase < was)
        {
            sp_from = sp_to;
            sp_to = sp0250_next(&sp) * 160;
        }
        int32_t v = sp_from + (((sp_to - sp_from) * (int32_t)(sp_phase >> 20)) >> 12);
        const int32_t d = ((int32_t)dac - 128) * dacvol / 4; /* +-8160 */
        dac_dc += (d * 256 - dac_dc) >> 9;
        v += d - (dac_dc >> 8) + out[dac_done];
        out[dac_done] = (int16_t)(v > 32767 ? 32767 : v < -32768 ? -32768 : v);
    }
}

static void tones(int to)
{
    if (to > ay_done)
    {
        ay_render(&ay[0], out + ay_done, to - ay_done, 4500);
        ay_render(&ay[1], out + ay_done, to - ay_done, 4500);
        ay_done = to;
    }
}

static void psg_write(int chip, bool address, uint8_t v)
{
    if (address)
    {
        psg_reg[chip] = v;
        return;
    }
    if (psg_reg[chip] < 14)
    {
        tones(to_sample(y_now()));
        ay_write(&ay[chip], psg_reg[chip], v);
    }
}

static void y_write(m6502_t *, uint16_t a, uint8_t v)
{
    switch (a >> 13)
    {
    case 1:
        sp_latch = v;
        break;
    case 2:
    {
        const uint8_t was = s_control;
        const int chip = v & 0x08 ? 0 : 1;
        s_control = v;
        if (which == COBRA)
        {
            /* a changed board: one write latches the data, the other the
             * register, and the chip gets both */
            if (v & 0x10)
                psg_data = psg_latch;
            else
            {
                psg_write(chip, true, psg_latch);
                psg_write(chip, false, psg_data);
            }
        }
        else if ((was & 0x04) && !(v & 0x04))
            psg_write(chip, v & 0x10, psg_latch);
        if (!(was & 0x40) && (v & 0x40))
        {
            speak(to_sample(y_now()));
            sp0250_write(&sp, sp_latch);
        }
        if ((was ^ v) & 0x80)
        {
            speak(to_sample(y_now()));
            sp0250_reset(&sp);
        }
        break;
    }
    case 4:
        psg_latch = v;
        break;
    case 5:
        if (a < 0xa800)
            nmi_rate = v;
        else if (a >= 0xb000 && a < 0xb800)
        {
            /* the other 6502 comes up to here and takes it */
            dcpu.nmi = 1;
            y_end -= ycpu.icount;
            ycpu.icount = 0;
        }
        break;
    default:
        break;
    }
}

static uint8_t y_read(m6502_t *c, uint16_t a)
{
    switch (a >> 13)
    {
    case 3:
        speak(to_sample(y_now()));
        return (uint8_t)(0x7f | (sp0250_drq(&sp) ? 0x80 : 0));
    case 5:
        if (a >= 0xa800 && a < 0xb000)
        {
            ycpu.irq = 0;
            return y_latch;
        }
        if (a >= 0xb000 && a < 0xb800)
            y_write(c, a, 0);
        return 0xff;
    default:
        return 0xff;
    }
}

static void d_write(m6502_t *, uint16_t a, uint8_t v)
{
    if (a >= 0x4000 && a < 0x8000)
    {
        uint8_t *const r = a & 1 ? &dac : &dacvol;
        if (*r != v)
            speak(to_sample(d_now()));
        *r = v;
    }
}

static uint8_t d_read(m6502_t *, uint16_t a)
{
    if (a >= 0x8000 && a < 0xc000)
    {
        dcpu.irq = 0;
        return d_latch;
    }
    return 0xff;
}

/* both 6502s to that time in the field */
static void sound_run(int32_t to)
{
    for (;;)
    {
        int32_t now = y_now();
        if (now >= to)
            break;
        if (now >= nmi_at)
        {
            nmi_at += 1024 * (256 - nmi_rate);
            if (s_control & 1)
                ycpu.nmi = 1;
            continue;
        }
        const int32_t stop = nmi_at < to ? nmi_at : to;
        y_end = stop;
        m6502_run(&ycpu, stop - now - ycpu.icount);
        if (which != COBRA)
        {
            const int32_t y = y_now(), d = d_now();
            if (y > d)
            {
                d_end = y;
                m6502_run(&dcpu, y - d - dcpu.icount);
            }
        }
    }
}

static inline int32_t main_now(void)
{
    const int32_t t = main_end - cpu.m_icount;
    return t < 0 ? 0 : t;
}

static void sound_command(uint8_t v)
{
    if (v != 0xff)
    {
        /* they have done all there was to do until now */
        sound_run((int32_t)((int64_t)main_now() * SOUND_LEN / MAIN_LEN));
        y_latch = d_latch = v;
        if (s_last == 0xff)
            ycpu.irq = dcpu.irq = 1;
        ld_log("sound", v);
    }
    s_last = v;
}

/* --- the player ----------------------------------------------------------- */

static uint64_t now_us(void)
{
    return field_us + (uint64_t)main_now() * SOUND_LEN / MAIN_LEN;
}

static void command(uint8_t v)
{
    /* twelve pulses, a millisecond apart after a 0 and two after a 1 */
    uint64_t t = now_us();
    uint8_t d = v;
    for (int i = 0; i < 12; i++)
    {
        pr_wire(&pr, 1, t);
        pr_wire(&pr, 0, t + 250);
        t += d & 0x80 ? 1996 : 998;
        d = (uint8_t)(d << 1);
    }
    ready_at = t;
    if (v != last_cmd)
    {
        ld_log("command", v);
        if ((v & 0x1f) == 0x1a && (v & 0xe0) == 0x20 && ld_player.state == LDP_SEARCHING)
            lost = SEARCH_FIELDS;
    }
    last_cmd = v;
}

static uint8_t status(void)
{
    uint8_t v = philips[2] & 7;
    if (now_us() >= ready_at)
        v |= 0x10;
    if (video_on)
        v |= 0x20;
    if (have_targets)
    {
        if (audio_ready)
            v |= 0x08;
        if (!video_on || seen_frame < 53 * 44)
            v |= 0x80;
    }
    else
        v |= 0x08;
    return v;
}

/* once a field, as the code in lines 17 and 18 passes */
static void player_field(void)
{
    if (lost)
        lost--;
    const ldp_state_t st = ldp_state(&ld_player);
    video_on = !lost && (st == LDP_PLAYING || st == LDP_PAUSED);
    if (!video_on)
        return;
    const uint32_t c = pr_code(&pr);
    for (int i = 0; i < 3 && c; i++)
        philips[i] = (uint8_t)(c >> (8 * i));
    const uint32_t f = ld_player.frame;
    /* A block comes in 1.64 of the 1.77 seconds 53 pictures last: what is left
     * is there to be read for four pictures, longer than the program takes. */
    if (have_targets && f != seen_frame)
    {
        if (f % 53 == 0 && f / 53 >= 44)
        {
            audio_block = (f / 53 - 44) * 1024 + 1;
            audio_at = 0;
        }
        audio_ready = f < 43 * 53 + 4 || f % 53 < 4;
    }
    if (have_targets && st == LDP_PAUSED && !audio_ready)
    {
        /* no signal on a still: whatever came is all there will be */
        audio_ready = 1;
        audio_at = 0;
    }
    seen_frame = f;
}

/* --- the main board ------------------------------------------------------- */

static void colour(int i)
{
    /* the weights of 2000, 1000, 470 and 240 ohms */
    static const uint8_t w[16] = {0, 16, 33, 49, 70, 86, 103, 119, 136, 152, 169, 185, 206, 222, 239, 255};
    const uint8_t *p = mem + M_PAL + 2 * i;
    uint8_t *c = ld_overlay_rgb[1 + i];
    const uint8_t n[3] = {w[p[1] & 15], w[p[0] >> 4], w[p[0] & 15]};
    if (memcmp(c, n, 3))
    {
        memcpy(c, n, 3);
        ld_overlay_serial++;
    }
}

static uint8_t rd8(void *, uint32_t a)
{
    a &= 0xffff;
    if (a >= 0x3800 && a < 0x4000)
        return mem[M_VRAM + (a & 0x3ff)];
    if (a < 0x5800 || a >= 0x6000)
        return 0xff;
    switch (a & 7)
    {
    case 0:
    {
        uint8_t v = 0;
        switch (which)
        {
        case MACH3:
        {
            static const uint8_t coins[4] = {0x08, 0x01, 0x09, 0x00}, bonus[4] = {0, 0x04, 0x20, 0x24};
            v = (uint8_t)((opt[0] ? 0x10 : 0) | bonus[opt[1]] | (opt[2] ? 0x02 : 0) | coins[opt[3]] | (opt[4] ? 0x40 : 0) |
                          (opt[5] ? 0x80 : 0));
            break;
        }
        case UVT:
        {
            static const uint8_t coins[3] = {0, 0x08, 0x01};
            v = (uint8_t)(coins[opt[0]] | (opt[1] ? 0x04 : 0));
            break;
        }
        default:
        {
            static const uint8_t bonus[4] = {0, 0x10, 0x04, 0x14};
            v = (uint8_t)((opt[0] ? 0x08 : 0) | bonus[opt[1]] | (opt[2] ? 0x20 : 0) | (opt[3] ? 0 : 0x01) |
                          (opt[4] ? 0x40 : 0) | (opt[5] ? 0x02 : 0));
            break;
        }
        }
        return v;
    }
    case 1:
        return in1;
    case 4:
        return in4;
    case 5:
        return philips[0];
    case 6:
        return philips[1];
    case 7:
        if (select_status)
            return status();
        if (have_targets)
        {
            const uint32_t at = audio_block + audio_at;
            audio_at = audio_at == 0x3fe ? 0 : audio_at + 1;
            return at < TARGETS ? ld_ext[X_TARGETS + at] : 0;
        }
        return 0;
    default:
        return 0xff;
    }
}

static void wr8(void *, uint32_t a, uint8_t v)
{
    a &= 0xffff;
    if (a >= 0x3000 && a < 0x3800)
    {
        uint8_t *p = mem + M_SPR + (a & 0xff);
        if (*p != v)
        {
            *p = v;
            ld_overlay_serial++;
        }
    }
    else if (a >= 0x3800 && a < 0x4000)
    {
        uint8_t *p = mem + M_VRAM + (a & 0x3ff);
        if (*p != v)
        {
            *p = v;
            ld_overlay_serial++;
        }
    }
    else if (a >= 0x5000 && a < 0x5800)
    {
        mem[M_PAL + (a & 0x1f)] = v;
        colour((a & 0x1f) >> 1);
    }
    else if (a >= 0x5800 && a < 0x6000)
        switch (a & 7)
        {
        case 2:
            sound_command(v);
            break;
        case 3:
            if ((control ^ v) & 0x0f)
                ld_overlay_serial++;
            control = v;
            break;
        case 5:
            command(v);
            break;
        case 6:
            select_status = v & 1;
            break;
        default:
            break;
        }
}

static uint16_t rd16(void *c, uint32_t a) { return (uint16_t)(rd8(c, a) | rd8(c, a + 1) << 8); }
static void wr16(void *c, uint32_t a, uint16_t v)
{
    wr8(c, a, (uint8_t)v);
    wr8(c, a + 1, (uint8_t)(v >> 8));
}
static uint8_t in8(void *, uint32_t) { return 0xff; }
static uint16_t in16(void *, uint32_t) { return 0xffff; }
static void out8(void *, uint32_t, uint8_t) {}
static void out16(void *, uint32_t, uint16_t) {}
static int ack(void *) { return 0; }

/* --- setting up ----------------------------------------------------------- */

static void reset(void)
{
    cpu.reset();
    cpu.m_icount = 0;
    memset(mem + M_RAM + 0x1000, 0, 0x2000);
    memset(mem + M_VRAM, 0, 0x600);
    memset(mem + M_YRAM, 0, 0x800);
    for (int i = 0; i < 16; i++)
        colour(i);
    m6502_reset(&ycpu);
    m6502_reset(&dcpu);
    ycpu.icount = dcpu.icount = 0;
    for (int i = 0; i < 2; i++)
        ay_reset(&ay[i]);
    sp0250_init(&sp);
    pr_reset(&pr, &ld_player);
    control = select_status = 0;
    memset(philips, 0, sizeof(philips));
    ready_at = field_us = 0;
    lost = seeks = last_cmd = audio_ready = video_on = 0;
    audio_block = audio_at = 0;
    seen_frame = ~0u;
    main_end = y_end = d_end = 0;
    nmi_at = 1024 * 256;
    s_last = y_latch = d_latch = s_control = psg_latch = psg_data = psg_reg[0] = psg_reg[1] = sp_latch = nmi_rate = 0;
    dac = 128;
    dacvol = 0;
    dac_dc = sp_from = sp_to = 0;
    fields = 0;
    ld_overlay_serial++;
}

/* The four planes of the sprites together, the first dot in the low bits; the
 * tiles have their first dot in the high ones. */
static void unpack(void)
{
    const uint32_t plane = which == MACH3 ? 0x2000 : 0x4000;
    const uint8_t *s = ld_ext + X_SPR;
    for (uint32_t i = 0; i < 0x4000; i += 2)
    {
        uint32_t lo = 0, hi = 0;
        const uint32_t at = i & (plane - 1);
        for (int p = 0; p < 4; p++)
        {
            const uint8_t *q = s + (uint32_t)p * plane + at;
            for (int x = 0; x < 8; x++)
            {
                lo |= (uint32_t)(q[0] >> (7 - x) & 1) << (4 * x + 3 - p);
                hi |= (uint32_t)(q[1] >> (7 - x) & 1) << (4 * x + 3 - p);
            }
        }
        const uint32_t two[2] = {lo, hi};
        memcpy(ld_ext + X_DOTS + 4 * i, two, 8);
    }
    for (int i = 0; i < 0x2000; i++)
        ld_ext[X_BG + i] = (uint8_t)(ld_ext[X_BG + i] >> 4 | ld_ext[X_BG + i] << 4);
}

static void setup(int game, uint8_t *m, const uint8_t *dips, uint32_t samplerate)
{
    which = game;
    mem = m;
    opt = dips;
    rate = samplerate;
    have_targets = false;
    if (which == MACH3)
        for (int i = 0; i < 4096 && !have_targets; i++)
            have_targets = ld_ext[X_TARGETS + 1000 + i] != 0;
    unpack();

    memset(&cpu.mem, 0, sizeof(cpu.mem));
    v30_mem &b = cpu.mem;
    b.read8 = rd8;
    b.read16 = rd16;
    b.write8 = wr8;
    b.write16 = wr16;
    b.in8 = in8;
    b.in16 = in16;
    b.out8 = out8;
    b.out16 = out16;
    b.ack = ack;
    /* only 16 address lines go to the memory */
    for (int p = 0; p < 512; p++)
    {
        const uint32_t a = (uint32_t)(p & 31) << 11;
        if (a < 0x3000)
            b.rd[p] = b.wr[p] = m + M_RAM + a;
        else if (a >= 0x6000)
            b.rd[p] = m + M_ROM + a - 0x6000;
    }

    static_assert(M_SIX + 2 * sizeof(m6502_t) <= LD_MEM);
    six = (m6502_t *)(m + M_SIX);
    memset(six, 0, 2 * sizeof(m6502_t));
    ycpu.read = y_read;
    ycpu.write = y_write;
    dcpu.read = d_read;
    dcpu.write = d_write;
    const uint32_t ysize = which == MACH3 ? 0x1000 : 0x2000, dsize = which == UVT ? 0x2000 : 0x1000;
    for (int p = 0; p < 0x20; p++)
        ycpu.rd_page[p] = ycpu.wr_page[p] = m + M_YRAM + ((p & 3) << 8);
    for (int p = 0; p < 0x40; p++)
        dcpu.rd_page[p] = dcpu.wr_page[p] = m + M_DRAM + ((p & 3) << 8);
    static const uint8_t none[256] = {0};
    for (uint32_t p = 0; p < 0x40; p++)
    {
        const uint32_t up = 0x4000 - (p << 8); /* to the end of memory */
        ycpu.rd_page[0xc0 + p] = up <= ysize ? m + M_YROM + (ysize - up) : none;
        const uint32_t d = (p & 0x1f) << 8; /* seen twice */
        dcpu.rd_page[0xc0 + p] = d >= 0x2000 - dsize ? ld_ext + X_DROM + (d - (0x2000 - dsize)) : none;
    }
    ay_init(&ay[0], 2000000, rate);
    ay_init(&ay[1], 2000000, rate);
    sp_step = (uint32_t)((10000ull << 32) / rate);
    memset(ld_overlay_rgb, 0, sizeof(ld_overlay_rgb));
    memset(m + M_RAM, 0xff, 0x1000);
    memset(m + M_VRAM, 0, 0x600);
    cpu.start();
    reset();
}

static void init_mach3(uint8_t *m, const uint8_t *d, uint32_t r) { setup(MACH3, m, d, r); }
static void init_uvt(uint8_t *m, const uint8_t *d, uint32_t r) { setup(UVT, m, d, r); }
static void init_cobra(uint8_t *m, const uint8_t *d, uint32_t r) { setup(COBRA, m, d, r); }

static void field(uint16_t in, int16_t *audio, int n)
{
    in1 = (uint8_t)(0x21 ^ ((in & LD_SERVICE ? 0x01 : 0) | (in & LD_COIN ? 0x04 : 0) | (in & LD_START1 ? 0x40 : 0) |
                            (in & LD_START2 ? 0x80 : 0)));
    in4 = (uint8_t)((in & LD_UP ? 1 : 0) | (in & LD_DOWN ? 2 : 0) | (in & LD_LEFT ? 4 : 0) | (in & LD_RIGHT ? 8 : 0));
    if (which == UVT)
        in4 |= (uint8_t)((in & LD_B1 ? 0x10 : 0) | (in & LD_B2 ? 0x60 : 0));
    else
        /* Cobra Command never looks at the board's start switch */
        in4 |= (uint8_t)((in & LD_B1 ? 0x20 : 0) | (in & (which == COBRA ? LD_B2 | LD_START1 : LD_B2) ? 0x40 : 0));
    out = audio;
    out_n = n;
    ay_done = dac_done = 0;
    ldp_vsync(&ld_player);
    player_field();
    cpu.set_nmi(0);
    if (fields) /* the program must have come to its vectors */
        cpu.set_nmi(1);
    for (int s = 1; s <= SLICES; s++)
    {
        const int32_t to = (int32_t)(MAIN_LEN * s / SLICES), now = main_end - cpu.m_icount;
        if (to > now)
        {
            main_end = to;
            cpu.run(to - now - cpu.m_icount);
        }
        sound_run(SOUND_LEN * s / SLICES);
    }
    speak(n);
    tones(n);
    out = nullptr;
    main_end -= MAIN_LEN;
    y_end -= SOUND_LEN;
    d_end -= SOUND_LEN;
    nmi_at -= SOUND_LEN;
    field_us += SOUND_LEN;
    fields++;
    const bool blank = !(control & 0x04) || (!video_on && (control & 0x08));
    ld_blank = blank || !(control & 0x08);
}

/* --- the picture ---------------------------------------------------------- */

static struct
{
    int16_t x, y;
    uint16_t code;
} list[64];
static int nlist;

static bool DL_HOT(overlay)(int y, uint8_t row[320])
{
    if (y == 0)
    {
        nlist = 0;
        const uint8_t *s = mem + M_SPR;
        /* The frames of M.A.C.H. 3 are sixteen dots left of what they are
         * around in the picture (Hypseus notes the same) */
        const int right = have_targets && video_on && seen_frame >= 53 * 44 ? 16 : 0;
        for (int i = 0; i < 256; i += 4)
        {
            const int sy = s[i] - 13 + 4, sx = s[i + 1] - 4;
            /* M.A.C.H. 3 leaves what it does not need in the top right corner,
             * where a monitor of the time showed nothing */
            if (which == MACH3 && sx >= 240 && (unsigned)(sy) < 2)
                continue;
            if (sy <= -16 || sy >= 240 || sx <= -8)
                continue;
            list[nlist].x = (int16_t)(sx + right);
            list[nlist].y = (int16_t)sy;
            list[nlist++].code = (uint16_t)((255 ^ s[i + 2]) + (control & 2 ? 256 : 0));
        }
    }
    const int line = y - 4;
    if (line < 0 || line >= 232 || !(control & 0x04))
        return false;
    const uint8_t behind = control & 0x08 ? 0 : 1;
    const uint8_t *map = mem + M_VRAM + (line >> 3) * 32;
    uint32_t tiles[32], any = 0;
    for (int i = 0; i < 32; i++)
    {
        const uint32_t v = ((const uint32_t *)(ld_ext + X_BG))[map[i] * 8u + (line & 7)];
        tiles[i] = v;
        any |= v;
    }
    int first = 0;
    while (first < nlist && (unsigned)(y - list[first].y) > 15)
        first++;
    if (!any && first == nlist && !behind)
        return false;

    uint8_t dots[256 + 48];
    uint8_t *const d = dots + 16;
    memset(d, behind, 256);
    const bool over = control & 1;
    for (int pass = 0; pass < 2; pass++)
        if ((pass == 0) != over)
        {
            for (int i = 0; any && i < 32; i++)
            {
                uint32_t v = tiles[i];
                for (uint8_t *q = d + 8 * i; v; v >>= 4, q++)
                    if (v & 15)
                        *q = (uint8_t)(1 + (v & 15));
            }
        }
        else
            for (int k = first; k < nlist; k++)
            {
                const unsigned r = (unsigned)(y - list[k].y);
                if (r > 15)
                    continue;
                const uint32_t *p = (const uint32_t *)(ld_ext + X_DOTS) + list[k].code * 32u + 2 * r;
                uint8_t *q = d + list[k].x;
                for (int h = 0; h < 2; h++, q += 8)
                {
                    uint8_t *o = q;
                    for (uint32_t v = p[h]; v; v >>= 4, o++)
                        if (v & 15)
                            *o = (uint8_t)(1 + (v & 15));
                }
            }
    memset(dots, behind, 16 + 8); /* the sprites stay clear of the edge */
    if (any)
        for (int i = 0; i < 8; i++)
            if (tiles[0] >> (4 * i) & 15)
                d[i] = (uint8_t)(1 + (tiles[0] >> (4 * i) & 15));
    /* 256 dots are as wide as the disc's picture */
    const uint8_t *s = d;
    for (int x = 0; x < 320; x += 5, s += 4)
    {
        row[x] = s[0];
        row[x + 1] = s[1];
        row[x + 2] = s[2];
        row[x + 3] = row[x + 4] = s[3];
    }
    return true;
}

static uint8_t *nvram(uint32_t *size)
{
    *size = 0x1000;
    return mem + M_RAM;
}

/* --- the games ------------------------------------------------------------ */

#define X(o) (LD_EXT + (o))
static const ld_romfile_t roms_mach3[] = {
    {"m3rom4.bin", 0x8bfd5a44, 0x2000, 0x0000, 0},          {"m3rom3.bin", 0xb1b045af, 0x2000, 0x2000, 0},
    {"m3rom2.bin", 0xfbdfb03d, 0x2000, 0x4000, 0},          {"m3rom1.bin", 0x3b0ba80b, 0x2000, 0x6000, 0},
    {"m3rom0.bin", 0x70c12bf4, 0x2000, 0x8000, 0},          {"m3yrom1.bin", 0xeddf8872, 0x1000, M_YROM, 0xff},
    {"m3drom1.bin", 0xa6e29212, 0x1000, X(X_DROM), 0xff},      {"mach3bg0.bin", 0xea2f5257, 0x1000, X(X_BG), 0xff},
    {"mach3bg1.bin", 0xf543e4ce, 0x1000, X(X_BG + 0x1000), 0xff}, {"mach3fg3.bin", 0x472128b4, 0x2000, X(X_SPR), 0xff},
    {"mach3fg2.bin", 0x2a59e99e, 0x2000, X(X_SPR + 0x2000), 0xff}, {"mach3fg1.bin", 0x9b88767b, 0x2000, X(X_SPR + 0x4000), 0xff},
    {"mach3fg0.bin", 0x0bae12a5, 0x2000, X(X_SPR + 0x6000), 0xff},
    {"m3target.bin", 0xa2a9f8e5, TARGETS, X(X_TARGETS), LD_OPTIONAL},
};
static const ld_romfile_t roms_uvt[] = {
    {"usvs.rm4", 0x0d7a4072, 0x2000, 0x0000, 0xff},   {"usvs.rm3", 0x6f32a671, 0x2000, 0x2000, 0xff},
    {"usvs.rm2", 0x36770716, 0x2000, 0x4000, 0xff},   {"usvs.rm1", 0x697bc989, 0x2000, 0x6000, 0xff},
    {"usvs.rm0", 0x30cf6bd9, 0x2000, 0x8000, 0xff},   {"usvsyrom.1", 0xc3d245ca, 0x2000, M_YROM, 0xff},
    {"usvsdrom.1", 0xc0b5cab0, 0x2000, X(X_DROM), 0xff}, {"usvs.bg0", 0x8a0de09f, 0x1000, X(X_BG), 0xff},
    {"usvs.bg1", 0x6fb64d3c, 0x1000, X(X_BG + 0x1000), 0xff}, {"usvs.fg3", 0x98703015, 0x4000, X(X_SPR), 0xff},
    {"usvs.fg2", 0xd3990707, 0x4000, X(X_SPR + 0x4000), 0xff}, {"usvs.fg1", 0xa2057430, 0x4000, X(X_SPR + 0x8000), 0xff},
    {"usvs.fg0", 0x7734e53f, 0x4000, X(X_SPR + 0xc000), 0xff},
};
static const ld_romfile_t roms_cobra[] = {
    {"bh03", 0x755cbbf5, 0x2000, 0x2000, 0xff}, {"bh02", 0x928ef670, 0x2000, 0x4000, 0xff},
    {"bh01", 0x7d86ab08, 0x2000, 0x6000, 0xff}, {"bh00", 0xc19ad038, 0x2000, 0x8000, 0xff},
    {"bh04", 0xc3f61bc9, 0x2000, M_YROM, 0xff}, {"bh09", 0x8c5dfac0, 0x1000, X(X_BG), 0xff},
    {"bh0a", 0x8b8da8dc, 0x1000, X(X_BG + 0x1000), 0xff}, {"bh05", 0xd8f49994, 0x2000, X(X_SPR), 0xff},
    {"bh08", 0xd6439e2f, 0x2000, X(X_SPR + 0x4000), 0xff}, {"bh07", 0xf94668d2, 0x2000, X(X_SPR + 0x8000), 0xff},
    {"bh06", 0xab6c7cf1, 0x2000, X(X_SPR + 0xc000), 0xff},
};

static const char *const n_onoff[] = {"Off", "On"};
static const char *const n_lives[] = {"3", "5"};
static const char *const n_hard[] = {"Normal", "Hard"};
static const char *const n_bonus3[] = {"10000 10000", "10000 20000", "10000 40000", "20000 60000"};
static const char *const n_bonusc[] = {"20000", "15000 30000", "20000 40000", "30000 50000"};
static const char *const n_coins3[] = {"2 coins", "3 coins", "4 coins", "Free play"};
static const char *const n_coinsu[] = {"1 coin", "2 coins", "Free play"};
static const char *const n_coinsc[] = {"1 coin", "2 coins"};
static const ld_dip_t dips_mach3[] = {
    {"Lives", n_lives, 2, 0},     {"Bonus life", n_bonus3, 4, 0}, {"Difficulty", n_hard, 2, 0},
    {"Credit", n_coins3, 4, 0},    {"Demo sound", n_onoff, 2, 1}, {"Endless lives", n_onoff, 2, 0},
};
static const ld_dip_t dips_uvt[] = {{"Credit", n_coinsu, 3, 0}, {"Difficulty", n_hard, 2, 0}};
static const ld_dip_t dips_cobra[] = {
    {"Lives", n_lives, 2, 1},           {"Bonus life", n_bonusc, 4, 0}, {"Difficulty", n_hard, 2, 0},
    {"Credit", n_coinsc, 2, 0}, {"Random 1st level", n_onoff, 2, 0}, {"Demo sound", n_onoff, 2, 1},
};

extern "C" const ld_game_t game_mach3 = {
    "M.A.C.H. 3", "Mylstar, 1983", "MACH3", "mach3.zip", "mach3.pld", "mach3.txt", roms_mach3, 14, 1, 0xe000, dips_mach3, 6, 2, 160,
    init_mach3, reset, field, overlay, nvram, X_SIZE, true,
};
extern "C" const ld_game_t game_uvt = {
    "Us vs. Them", "Mylstar, 1984", "USVSTHEM", "usvsthem.zip", "usvsthem.pld", "uvt.txt", roms_uvt, 13, 1, 0xf000, dips_uvt, 2, 1, 160,
    init_uvt, reset, field, overlay, nvram, X_TARGETS, true,
};
extern "C" const ld_game_t game_cobra = {
    "Cobra Command", "Data East, 1984", "COBRAM3", "cobram3.zip", "cobram3.pld", "cobram3.txt", roms_cobra, 11, 1, 0xf000, dips_cobra, 6, 1, 160,
    init_cobra, reset, field, overlay, nvram, X_TARGETS, true,
};

#ifdef LD_HOST
extern "C" uint32_t gott_pc(int which_cpu) { return which_cpu ? which_cpu == 1 ? ycpu.pc : dcpu.pc : cpu.pc(); }
#endif
