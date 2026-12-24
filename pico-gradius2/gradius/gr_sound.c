/*
 * The sound boards, after MAME's konami/twin16.cpp and konami/gradius3.cpp
 * (license BSD-3-Clause, Phil Stroffolino, Nicola Salmoria).
 *
 * Sound CPU (Z80, 3.579545 MHz):
 *   Twin16                            Gradius III
 *   0000-7fff  ROM                    0000-efff
 *   8000-87ff  RAM                    f800-ffff
 *   9000  (w)  uPD7759 b1 reset       f000  (w)  K007232 banks
 *   a000  (r)  the latch              f010
 *   b000-b00d  K007232                f020-f02d
 *   c000-c001  YM2151                 f030-f031
 *   d000, e000 (w)  uPD7759 data, b0 start; f000 (r) busy
 * Register 12 of the K007232 sets its volumes. Interrupts (IRQ, held until
 * taken) come from the main CPU.
 *
 * The board runs a frame at a time after the main CPUs, from that frame's
 * writes and interrupts, timestamped; what the sound CPU reads from the latch
 * at a given time is what had last been written by then. It can so run on
 * core1, a frame behind. The chips are rendered up to the current cycle before
 * each register write. MAME's mix: the YM2151 at 1.0 (Gradius III: its left
 * output into both speakers), the K007232 at 0.12 and 0.20, the uPD7759 at
 * 0.20.
 */
#include "gr_internal.h"

#include "k007232.h"
#include "upd7759.h"
#include "ym2151.h"
#include "z80.h"

#define Z80_CLOCK 3579545
#define UPD_CLOCK 640000
#define SLICE 224 /* a slice of the sound CPU, about a line */

#define MAX_CHUNK 64

typedef struct
{
    z80_t cpu;
    uint8_t ram[0x800];
    uint8_t latch;
    ym2151_t ym;
    k007232_t pcm;
    upd7759_t upd;
    int per_frame; /* the CPU's cycles in a frame */

    /* the frame being made */
    int16_t *out;        /* stereo, interleaved */
    int nout, pos;       /* samples in the frame, and made so far */
    int32_t frame_cycle; /* cycles of the frame done by the current slice's start */
    int32_t slice_start; /* the CPU's icount at the start of the slice */
} sound_t;

static sound_t *board; /* from gr_sound_memory() */
#define snd (*board)
static const uint8_t *rom; /* the CPU's, a copy in SRAM or the part */

/* The host harness's choice of what is heard (--only): bit 0 the YM2151,
 * bit 1 the K007232, bit 2 the uPD7759. */
int gr_snd_mask = 7;

static inline int16_t GR_HOT(clamp16)(int32_t v)
{
    if (v > 32767)
        return 32767;
    if (v < -32768)
        return -32768;
    return (int16_t)v;
}

/* Renders the chips up to sample `upto` of the frame. */
static void GR_HOT(render_upto)(int upto)
{
    const int g3 = m.gradius3;
    if (upto > snd.nout)
        upto = snd.nout;
    while (snd.pos < upto)
    {
        int n = upto - snd.pos;
        if (n > MAX_CHUNK)
            n = MAX_CHUNK;
        int32_t l[MAX_CHUNK], r[MAX_CHUNK], a[MAX_CHUNK], u[MAX_CHUNK];
        for (int i = 0; i < n; i++)
            l[i] = r[i] = a[i] = u[i] = 0;
        GR_PROF_START(t0);
        ym2151_render(&snd.ym, l, r, n);
        GR_PROF_ADD(2, t0);
        k007232_render(&snd.pcm, a, a, n);
        if (!g3)
            upd7759_render(&snd.upd, u, n);
        const int gy = (gr_snd_mask & 1) ? 1 : 0;
        const int gp = (gr_snd_mask & 2) ? (g3 ? 51 : 31) : 0; /* Q8 of 0.20 and 0.12 */
        const int gu = (gr_snd_mask & 4) ? 26 : 0;            /* 0.20 x 32768 / 256 */
        int16_t *out = snd.out + 2 * snd.pos;
        for (int i = 0; i < n; i++)
        {
            const int32_t both = (a[i] * gp >> 8) + u[i] * gu;
            out[2 * i] = clamp16(l[i] * gy + both);
            out[2 * i + 1] = clamp16((g3 ? l[i] : r[i]) * gy + both);
        }
        snd.pos += n;
    }
}

/* The sample of the frame the sound CPU is at now. */
static inline int GR_HOT(sample_now)(void)
{
    int32_t cycle = snd.frame_cycle + (snd.slice_start - snd.cpu.icount);
    if (cycle < 0)
        cycle = 0;
    return (int)(((uint32_t)cycle * (uint32_t)snd.nout) / (uint32_t)snd.per_frame);
}

/* ---------------------------------------------------------------------------
 * Sound CPU memory
 * ------------------------------------------------------------------------ */

static uint8_t GR_HOT(pcm_read)(int reg)
{
    if (reg > 13)
        return 0;
    render_upto(sample_now());
    return k007232_read(&snd.pcm, reg);
}

static void GR_HOT(pcm_write)(int reg, uint8_t value)
{
    if (reg > 13)
        return;
    render_upto(sample_now());
    k007232_write(&snd.pcm, reg, value);
    if (reg == 12)
    {
        /* MAME's volume_callback; both outputs go to both speakers, so they
         * are added up in one */
        k007232_set_volume(&snd.pcm, 0, (value >> 4) * 0x11, 0);
        k007232_set_volume(&snd.pcm, 1, 0, (value & 0x0f) * 0x11);
    }
}

static uint8_t GR_HOT(ym_read)(int a0)
{
    render_upto(sample_now()); /* the timers' flags depend on the time */
    return ym2151_read(&snd.ym, a0);
}

static void GR_HOT(ym_write)(int a0, uint8_t value)
{
    if (a0)
        render_upto(sample_now()); /* a register: up to now with the old value */
    ym2151_write(&snd.ym, a0, value);
}

static uint8_t GR_HOT(twin_read)(z80_t *cpu, uint16_t addr)
{
    (void)cpu;
    switch (addr & 0xf000)
    {
    case 0xa000:
        return snd.latch;
    case 0xb000:
        return pcm_read(addr & 0xfff);
    case 0xc000:
        return ym_read(addr & 1);
    case 0xf000:
        render_upto(sample_now());
        return upd7759_busy_r(&snd.upd) ? 1 : 0;
    }
    return 0;
}

static void GR_HOT(twin_write)(z80_t *cpu, uint16_t addr, uint8_t value)
{
    (void)cpu;
    switch (addr & 0xf000)
    {
    case 0x9000:
        render_upto(sample_now());
        upd7759_reset_w(&snd.upd, (value >> 1) & 1);
        break;
    case 0xb000:
        pcm_write(addr & 0xfff, value);
        break;
    case 0xc000:
        ym_write(addr & 1, value);
        break;
    case 0xd000:
        upd7759_port_w(&snd.upd, value);
        break;
    case 0xe000:
        render_upto(sample_now());
        upd7759_start_w(&snd.upd, !(value & 1));
        break;
    }
}

static uint8_t GR_HOT(g3_read)(z80_t *cpu, uint16_t addr)
{
    (void)cpu;
    if (addr == 0xf010)
        return snd.latch;
    if ((addr & 0xfff0) == 0xf020)
        return pcm_read(addr & 15);
    if ((addr & 0xfffe) == 0xf030)
        return ym_read(addr & 1);
    return 0;
}

static void GR_HOT(g3_write)(z80_t *cpu, uint16_t addr, uint8_t value)
{
    (void)cpu;
    if (addr == 0xf000)
    {
        render_upto(sample_now());
        k007232_set_bank(&snd.pcm, value & 3, (value >> 2) & 3);
    }
    else if ((addr & 0xfff0) == 0xf020)
        pcm_write(addr & 15, value);
    else if ((addr & 0xfffe) == 0xf030)
        ym_write(addr & 1, value);
}

static uint8_t s_in(z80_t *cpu, uint16_t port)
{
    (void)cpu;
    (void)port;
    return 0xff;
}

static void s_out(z80_t *cpu, uint16_t port, uint8_t value)
{
    (void)cpu;
    (void)port;
    (void)value;
}

/* ---------------------------------------------------------------------------
 * Life cycle
 * ------------------------------------------------------------------------ */

int gr_sound_memory(gr_alloc_fn fast)
{
    void *tables = fast(ym2151_tables_size());
    board = (sound_t *)fast(sizeof(sound_t));
    if (!tables || !board)
        return 0;
    memset(board, 0, sizeof(*board));
    ym2151_tables(tables);
    m.fast_bytes += ym2151_tables_size() + sizeof(sound_t);
    /* the CPU's ROM, when there is room (32 KB; Gradius III's 60 KB are left
     * where they are, but for the first 32) */
    rom = (uint8_t *)fast(0x8000);
    if (rom)
    {
        memcpy((void *)(uintptr_t)rom, m.part[GR_P_SOUND], 0x8000);
        m.fast_bytes += 0x8000;
    }
    else
        rom = m.part[GR_P_SOUND];
    return 1;
}

void gr_sound_start(void)
{
    const gr_set_info_t *s = &gr_sets[m.set];
    snd.per_frame = m.gradius3 ? Z80_CLOCK / 60 : 59062;
    ym2151_init(&snd.ym, Z80_CLOCK, (uint32_t)m.samplerate);
    k007232_init(&snd.pcm, m.part[GR_P_PCM], s->part_size[GR_P_PCM], Z80_CLOCK, (uint32_t)m.samplerate);
    if (!m.gradius3)
        upd7759_init(&snd.upd, m.part[GR_P_UPD], s->part_size[GR_P_UPD], UPD_CLOCK, (uint32_t)m.samplerate);
    gr_sound_reset();
}

void gr_sound_reset(void)
{
    z80_t *cpu = &snd.cpu;
    memset(snd.ram, 0, sizeof(snd.ram));
    snd.latch = 0;
    z80_init(cpu);
    z80_reset(cpu);
    for (int p = 0; p < 256; p++)
        cpu->rd_page[p] = cpu->wr_page[p] = NULL;
    for (int p = 0; p < 0x80; p++)
        cpu->rd_page[p] = rom + p * 256;
    if (m.gradius3)
        for (int p = 0x80; p < 0xf0; p++)
            cpu->rd_page[p] = m.part[GR_P_SOUND] + p * 256;
    const int ram = m.gradius3 ? 0xf8 : 0x80;
    for (int p = 0; p < 8; p++)
        cpu->rd_page[ram + p] = cpu->wr_page[ram + p] = snd.ram + p * 256;
    cpu->read = m.gradius3 ? g3_read : twin_read;
    cpu->write = m.gradius3 ? g3_write : twin_write;
    cpu->in = s_in;
    cpu->out = s_out;
    ym2151_reset(&snd.ym);
    k007232_reset(&snd.pcm);
    if (!m.gradius3)
    {
        upd7759_reset(&snd.upd);
        /* MAME's machine_reset */
        upd7759_reset_w(&snd.upd, 0);
        upd7759_start_w(&snd.upd, 1);
    }
}

/* ---------------------------------------------------------------------------
 * A frame
 * ------------------------------------------------------------------------ */

static void GR_HOT(run_sound)(int cycles)
{
    z80_t *cpu = &snd.cpu;
    while (cycles > 0)
    {
        const int n = cycles < SLICE ? cycles : SLICE;
        if (cpu->halt && !cpu->irq_state)
        {
            /* halted with no interrupt to take: it only waits */
            cpu->icount += n;
            if (cpu->icount > 0)
                cpu->icount = 0;
        }
        else
        {
            snd.slice_start = cpu->icount + n;
            z80_run(cpu, n);
        }
        snd.frame_cycle += n;
        cycles -= n;
    }
}

void GR_HOT(gr_sound_frame)(const gr_event_t *events, int nevents, int16_t *audio, int n)
{
    if (m.set < 0)
    {
        for (int i = 0; i < 2 * n; i++)
            audio[i] = 0;
        return;
    }
    snd.out = audio;
    snd.nout = n;
    snd.pos = 0;
    snd.frame_cycle = 0;
    snd.slice_start = snd.cpu.icount;

    GR_PROF_START(t0);
    int32_t t = 0;
    for (int ev = 0; ev <= nevents; ev++)
    {
        const int32_t until =
            ev < nevents ? (int32_t)(((uint32_t)events[ev].time * (uint32_t)snd.per_frame) >> 16) : snd.per_frame;
        if (until > t)
        {
            run_sound(until - t);
            t = until;
        }
        if (ev == nevents)
            break;
        if (events[ev].kind == GR_EV_LATCH)
            snd.latch = events[ev].value;
        else
            z80_hold_irq(&snd.cpu, 0xff);
    }
    render_upto(n);
    GR_PROF_ADD(1, t0);
    m.stats.sound_pc = snd.cpu.pc.w;
}
