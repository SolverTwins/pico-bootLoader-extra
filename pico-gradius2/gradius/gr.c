/*
 * The main CPUs' side of the boards, after MAME's konami/twin16.cpp (license
 * BSD-3-Clause, Phil Stroffolino) and konami/gradius3.cpp (license
 * BSD-3-Clause, Nicola Salmoria).
 *
 * Twin16, two 68000s at 9.216 MHz, 576 cycles for each of 264 lines:
 *   CPU A                             CPU B
 *   000000-03ffff  ROM                000000-03ffff
 *   040000-043fff  shared RAM         040000-043fff
 *   060000-063fff  work RAM           060000-063fff
 *   080000-080fff  palette: the low   080000-09ffff  data ROM (Devil World)
 *                  bytes, 1024 of xBGR555
 *   0a0000  (r)    coins, starts      0a0000  (w)  b0 rising interrupts A
 *           (w)    b3 rising interrupts            (IRQ6), b1 IRQ5 enable,
 *                  the sound CPU, b4 rising        b2 the bank at 700000
 *                  interrupts B (IRQ6), b5
 *                  IRQ5 enable, b6 stops the
 *                  sprite preprocessor
 *   0a0002-6       P1, P2, P3
 *   0a0009  (w)    sound latch
 *   0a0010-18      DSW2, DSW1, DSW3
 *   0c0000-0f (w)  video register, scroll; 0e (r) b0 the sprite chip is busy
 *   100000-103fff  text RAM
 *   120000-123fff  layers             480000-483fff
 *   140000-143fff  sprite RAM         400000-403fff
 *                                     500000-53ffff  the layers' characters
 *                                     600000-77ffff  sprite ROM, the last
 *                                                    512 KB banked
 *                                     780000-79ffff  sprites in RAM
 * IRQ5 of both at the start of vblank while enabled.
 *
 * Gradius III, two 68000s at 10 MHz, 60 Hz, 256 lines:
 *   000000-03ffff  ROM                000000-0fffff
 *   040000-043fff  work RAM           100000-103fff
 *   080000-080fff  palette: 2048 of xRGB555
 *   0c0000  (w)    high byte: b2 layer order, b3 runs B, b5 IRQ2 enable
 *   0c8000-06, 0d0000-02  inputs, DSW3, DSW1, DSW2
 *   0d8000  (w)    interrupts B (IRQ4)
 *   0e8000  (w)    high byte: sound latch; 0f0000 interrupts the sound CPU
 *   100000-103fff  shared RAM         200000-203fff
 *   14c000-153fff  K052109, a byte    24c000-253fff
 *                  a word
 *   180000-19ffff  its characters     280000-29ffff
 *                                     140000  (w) high byte: b0-2 enable
 *                                             IRQ1, IRQ2, IRQ4
 *                                     2c0000-2c0fff  K051937, K051960
 *                                     400000-5fffff  sprite ROM
 * IRQ2 of A and IRQ1 of B at the start of vblank, IRQ2 of B at line 16.
 *
 * The interrupts are held until taken. The CPUs take turns, a line each (Devil
 * World: a quarter), where MAME does 2.6 lines at most.
 */
#include "gr_internal.h"

#include "gr_bus.h"
#include "m68k.h"

gr_t m = {.set = -1};

static gr_map_t map[2];
gr_map_t *gr_bus = &map[0];

/* what is not mapped executes as zeros (flash) */
static const uint16_t zero_page[2048];

static struct
{
    gr_m68k_regs_t regs;
    uint8_t pending; /* bit n: interrupt n */
    int32_t debt;    /* cycles run over the last slice */
} cpu[2];
static int cur; /* the CPU whose registers Musashi has */

#if GR_FRAME_STATS
uint32_t gr_prof[GR_NPROF];
#endif

/* ---------------------------------------------------------------------------
 * Interrupts
 * ------------------------------------------------------------------------ */

static inline unsigned GR_HOT(level_of)(unsigned pending)
{
    return pending ? 31u - (unsigned)__builtin_clz(pending) : 0;
}

static void GR_HOT(raise)(int n, int level)
{
    cpu[n].pending |= (uint8_t)(1u << level);
    if (n == cur)
        m68k_set_irq(level_of(cpu[n].pending));
}

/* held until taken: taking it releases the line */
int GR_HOT(gr_m68k_int_ack)(int level)
{
    cpu[cur].pending &= (uint8_t)~(1u << level);
    m68k_set_irq(level_of(cpu[cur].pending));
    return M68K_INT_ACK_AUTOVECTOR;
}

static void GR_HOT(switch_to)(int n)
{
    if (n == cur)
        return;
    gr_m68k_swap(&cpu[cur].regs, &cpu[n].regs);
    cur = n;
    gr_bus = &map[n];
    m68k_set_irq(level_of(cpu[n].pending));
}

/* ---------------------------------------------------------------------------
 * The slow side of the bus
 * ------------------------------------------------------------------------ */

/* the running CPU's cycle of the frame */
static int32_t GR_HOT(cycle_now)(void)
{
    return m.frame_cycle + m68k_cycles_run();
}

static void GR_HOT(push_event)(uint8_t kind, uint8_t value)
{
    if (m.nevents >= GR_MAX_EVENTS)
        return;
    int32_t c = cycle_now();
    if (c < 0)
        c = 0;
    else if (c >= m.frame_cycles)
        c = m.frame_cycles - 1;
    gr_event_t *e = &m.events[m.nevents++];
    e->time = (uint16_t)(((uint32_t)c << 14) / ((uint32_t)m.frame_cycles >> 2));
    e->kind = kind;
    e->value = value;
}

static void GR_HOT(sound_latch)(unsigned v)
{
    push_event(GR_EV_LATCH, (uint8_t)v);
    m.stats.latch_writes++;
}

static void GR_HOT(sound_irq)(void)
{
    push_event(GR_EV_IRQ, 0);
    m.stats.sound_irqs++;
}

static inline unsigned GR_HOT(port_system)(int start2)
{
    unsigned v = 0xff;
    if (m.inputs & GR_IN_COIN1)
        v &= ~0x01u;
    if (m.inputs & GR_IN_COIN2)
        v &= ~0x02u;
    if (m.inputs & GR_IN_START1)
        v &= ~0x08u;
    if ((m.inputs & GR_IN_START2) && start2)
        v &= ~0x10u;
    if (m.inputs & GR_IN_SERVICE)
        v &= ~0x40u;
    return v;
}

static inline unsigned GR_HOT(port_player)(uint32_t in)
{
    return ~(in & 0x7f) & 0xff;
}

static inline void GR_HOT(combine)(uint16_t *p, unsigned v, unsigned mask)
{
    *p = (uint16_t)((*p & ~mask) | (v & mask));
}

/* --- Twin16 ----------------------------------------------------------------- */

static void GR_HOT(sprite_busy)(int32_t now)
{
    if (now >= m.busy_until)
        m.busy_until = now + 4 * m.per_line; /* MAME's guess: four lines */
}

/* The sprite preprocessor: from 40 words a sprite, wherever it is in the
 * list, to the four the sprite chip reads, by priority. */
static void GR_HOT(sprites_process)(void)
{
    uint16_t *ram = m.t.sprite;
    const uint16_t dx = m.scroll[0], dy = m.scroll[1];
    sprite_busy(cycle_now());
    for (int i = 0x1800; i < 0x2000; i++)
        ram[i] = 0xffff;
    for (const uint16_t *s = ram; s < ram + 0x1800; s += 0x28)
    {
        const unsigned priority = s[0];
        if (!(priority & 0x8000))
            continue;
        uint16_t *d = &ram[0x1800 | ((priority & 0xff) << 2)];
        const uint32_t x = ((uint32_t)s[4] << 16) | s[5], y = ((uint32_t)s[6] << 16) | s[7];
        d[0] = s[3];
        d[1] = (uint16_t)((x >> 8) - dx);
        d[2] = (uint16_t)((y >> 8) - dy);
        d[3] = (uint16_t)(0x8000 | (s[2] & 0x03ff));
    }
    m.need_process = 0;
}

static void map_rom(gr_map_t *g, uint32_t a, uint32_t bytes, const uint8_t *mem)
{
    for (uint32_t o = 0; o < bytes; o += 0x10000)
    {
        gr_region_t *r = &g->map[(a + o) >> 16];
        r->p = (uint16_t *)(uintptr_t)(mem + o);
        r->rd = 0x10000;
        r->wr = 0;
    }
    if (a < 0x100000)
        for (uint32_t o = 0; o < bytes && a + o < 0x100000; o += 4096)
            g->fetch[(a + o) >> 12] = (const uint16_t *)(uintptr_t)(mem + o);
}

static void GR_HOT(cpua_w)(unsigned v, unsigned mask)
{
    const unsigned old = m.rega;
    combine(&m.rega, v, mask);
    const unsigned rise = ~old & m.rega, fall = old & ~m.rega;
    if (rise & 0x08)
        sound_irq();
    if (fall & 0x40)
        sprites_process();
    if (rise & 0x10)
        raise(1, 6);
}

static void GR_HOT(cpub_w)(unsigned v, unsigned mask)
{
    const unsigned old = m.regb;
    combine(&m.regb, v, mask);
    if (~old & m.regb & 0x01)
        raise(0, 6);
    if ((old ^ m.regb) & 0x04)
        for (int i = 0; i < 8; i++)
            map[1].map[0x70 + i].p =
                (uint16_t *)(uintptr_t)(m.part[GR_P_GFX] + 0x100000 + ((m.regb & 4) ? 0x80000 : 0) + 0x10000 * i);
}

static unsigned GR_HOT(twin_read)(unsigned a)
{
    if (cur)
        return 0;
    if ((a >> 12) == 0x080)
        return m.pal[(a & 0xfff) >> 1];
    switch (a)
    {
    case 0x0a0000:
        return port_system(m.set != GR_SET_DEVILW);
    case 0x0a0002:
        return port_player(m.inputs);
    case 0x0a0004:
        return port_player(m.inputs >> 8);
    case 0x0a0006:
        return 0xff;
    case 0x0a0010:
        return m.dsw[GR_DIP_DSW2];
    case 0x0a0012:
        return m.dsw[GR_DIP_DSW1];
    case 0x0a0018:
        return m.dsw[GR_DIP_DSW3];
    case 0x0c000e:
        return cycle_now() < m.busy_until;
    }
    return 0;
}

static void GR_HOT(twin_write)(unsigned a, unsigned v, unsigned mask)
{
    if (cur)
    {
        if (a == 0x0a0000)
            cpub_w(v, mask);
        return;
    }
    if ((a >> 12) == 0x080)
    {
        if (mask & 0xff)
        {
            m.pal[(a & 0xfff) >> 1] = v & 0xff;
            m.pal_dirty = 1;
        }
        return;
    }
    switch (a)
    {
    case 0x0a0000:
        cpua_w(v, mask);
        break;
    case 0x0a0008:
        if (mask & 0xff)
            sound_latch(v & 0xff);
        break;
    case 0x0c0000:
        combine(&m.video_reg, v, mask);
        break;
    case 0x0c0002: case 0x0c0004: case 0x0c0006: case 0x0c0008: case 0x0c000a: case 0x0c000c:
        combine(&m.scroll[(a - 0x0c0002) >> 1], v, mask);
        break;
    }
}

/* --- Gradius III -------------------------------------------------------------- */

static inline int GR_HOT(in_vblank)(void)
{
    /* lines 240-255 and 0-15 */
    return cycle_now() < 32 * m.per_line;
}

static unsigned GR_HOT(g3_read)(unsigned a)
{
    const unsigned k = a - (cur ? 0x24c000 : 0x14c000);
    if (k < 0x8000)
        return m.g.k52[k >> 1];
    if (cur)
    {
        if (a >= 0x2c0800 && a < 0x2c1000)
            return m.g.obj[(a & 0x7ff) >> 1];
        if (a == 0x2c0000)
            return (unsigned)in_vblank();
        return 0;
    }
    if ((a >> 12) == 0x080)
        return m.pal[(a & 0xfff) >> 1];
    switch (a)
    {
    case 0x0c8000:
        return port_system(1);
    case 0x0c8002:
        return port_player(m.inputs);
    case 0x0c8004:
        return port_player(m.inputs >> 8);
    case 0x0c8006:
        return m.dsw[GR_DIP_DSW3];
    case 0x0d0000:
        return m.dsw[GR_DIP_DSW1];
    case 0x0d0002:
        return m.dsw[GR_DIP_DSW2];
    }
    return 0;
}

static void GR_HOT(g3_write)(unsigned a, unsigned v, unsigned mask)
{
    const unsigned k = a - (cur ? 0x24c000 : 0x14c000);
    if (k < 0x8000)
    {
        m.g.k52[k >> 1] = (uint8_t)((mask & 0xff) ? v : v >> 8);
        return;
    }
    if (cur)
    {
        if (a >= 0x2c0800 && a < 0x2c1000)
        {
            if (mask & 0xff)
                m.g.obj[(a & 0x7ff) >> 1] = (uint8_t)v;
        }
        else if (a >= 0x2c0000 && a < 0x2c0010)
        {
            if (mask & 0xff)
                m.k51937[(a >> 1) & 7] = (uint8_t)v;
        }
        else if (a == 0x140000 && (mask & 0xff00))
            m.irqb_mask = (v >> 8) & 7;
        return;
    }
    if ((a >> 12) == 0x080)
    {
        combine(&m.pal[(a & 0xfff) >> 1], v, mask);
        m.pal_dirty = 1;
        return;
    }
    switch (a)
    {
    case 0x0c0000:
        if (mask & 0xff00)
        {
            v >>= 8;
            m.priority = v & 0x04;
            m.irqa_on = v & 0x20;
            const uint8_t run = (v >> 3) & 1;
            if (run && !m.sub_running)
                m.sub_running = 2; /* it starts from its reset vector */
            else if (!run)
                m.sub_running = 0;
        }
        break;
    case 0x0d8000:
        if (m.irqb_mask & 4)
            raise(1, 4);
        break;
    case 0x0e8000:
        if (mask & 0xff00)
            sound_latch(v >> 8);
        break;
    case 0x0f0000:
        sound_irq();
        break;
    }
}

unsigned GR_HOT(gr_m68k_read16_slow)(unsigned a)
{
    return m.gradius3 ? g3_read(a & ~1u) : twin_read(a & ~1u);
}

void GR_HOT(gr_m68k_write_slow)(unsigned a, unsigned v, unsigned mask)
{
    if (m.gradius3)
        g3_write(a & ~1u, v, mask);
    else
        twin_write(a & ~1u, v, mask);
}

/* ---------------------------------------------------------------------------
 * Loading: the ROMs into the parts, one part at a time
 * ------------------------------------------------------------------------ */

typedef struct
{
    const gr_set_info_t *s;
    uint8_t *file[64];
    void *(*alloc)(uint32_t);
} load_t;

static uint8_t *load_dest(void *arg, int i)
{
    load_t *l = (load_t *)arg;
    if (!l->file[i])
        l->file[i] = (uint8_t *)l->alloc(l->s->files[i].size);
    return l->file[i];
}

/* the parts the main CPUs read as big-endian words, kept in the host's order */
static int swapped(int p)
{
    return p == GR_P_MAIN || p == GR_P_SUB || p == GR_P_DATA;
}

static void place(uint8_t *out, const gr_romfile_t *f, const uint8_t *src, int swap)
{
    uint32_t o = f->offset;
    switch (f->skip)
    {
    case GR_L_PLAIN:
        memcpy(out + o, src, f->size);
        break;
    case GR_L_WORD4:
        for (uint32_t k = 0; k < f->size; k += 2, o += 4)
        {
            out[o] = src[k];
            out[o + 1] = src[k + 1];
        }
        break;
    default:
        for (uint32_t k = 0; k < f->size; k++, o += f->skip)
            out[o ^ (unsigned)swap] = src[k];
        break;
    }
}

gr_files_t gr_load(gr_set_id_t set, int v, const gr_io_t *io, const char *dir, void *(*alloc)(uint32_t),
                   void (*free_fn)(void *), const uint8_t **parts)
{
    /* the largest first, while there is the most room */
    static const uint8_t order[GR_P_COUNT] = {GR_P_GFX, GR_P_SUB, GR_P_PCM, GR_P_MAIN,
                                              GR_P_DATA, GR_P_UPD, GR_P_SOUND, GR_P_FIX};
    const gr_set_info_t *s = &gr_sets[set];
    const gr_files_t all = gr_variant_files(set, v);
    gr_files_t got = 0;
    for (int p = 0; p < GR_P_COUNT; p++)
        parts[p] = NULL;
    for (int k = 0; k < GR_P_COUNT; k++)
    {
        const int p = order[k];
        if (!s->part_size[p])
            continue;
        uint8_t *out = (uint8_t *)alloc(s->part_size[p]);
        if (!out)
            break;
        memset(out, 0, s->part_size[p]);
        parts[p] = out;
        gr_files_t want = 0;
        for (int i = 0; i < s->nfiles; i++)
            if ((all & ((gr_files_t)1 << i)) && s->files[i].region == p)
                want |= (gr_files_t)1 << i;
        if (!want)
            continue;
        load_t l;
        memset(&l, 0, sizeof(l));
        l.s = s;
        l.alloc = alloc;
        const gr_files_t have = gr_load_files(set, want, io, dir, load_dest, &l);
        for (int i = 0; i < s->nfiles; i++)
        {
            if (l.file[i] && (have & ((gr_files_t)1 << i)))
                place(out, &s->files[i], l.file[i], swapped(p));
            if (l.file[i])
                free_fn(l.file[i]);
        }
        got |= have;
        if (have != want)
            break;
    }
    return got;
}

/* ---------------------------------------------------------------------------
 * Life cycle
 * ------------------------------------------------------------------------ */

void gr_init(gr_fmt_t fmt, int samplerate)
{
    m.fmt = fmt;
    m.samplerate = samplerate;
    m.set = -1;
}

static void map_ram(gr_map_t *g, uint32_t a, uint32_t bytes, uint16_t *mem)
{
    for (uint32_t o = 0; o < bytes; o += 0x10000)
    {
        gr_region_t *r = &g->map[(a + o) >> 16];
        r->p = mem + o / 2;
        r->rd = r->wr = bytes - o < 0x10000 ? bytes - o : 0x10000;
    }
    if (a < 0x100000)
        for (uint32_t o = 0; o < bytes; o += 4096)
            g->fetch[(a + o) >> 12] = mem + o / 2;
}

/* The pages of the two CPUs' ROMs copied into SRAM, in turn: the first ones of
 * each, where the interrupt handlers and the main loops of these programs
 * start; not measured. */
static void keep_pages(const gr_set_info_t *s, gr_alloc_fn fast)
{
    for (int page = 0; page < 16; page++)
        for (int n = 0; n < 2; n++)
        {
            uint16_t *copy = (uint16_t *)fast(4096);
            if (!copy)
                return;
            memcpy(copy, map[n].fetch[page], 4096);
            map[n].fetch[page] = copy;
            m.fast_bytes += 4096;
        }
    (void)s;
}

int gr_start(gr_set_id_t set, int variant, const uint8_t *const *parts, void *slow, gr_alloc_fn fast)
{
    if (set < 0 || set >= GR_SET_COUNT || variant < 0 || variant >= gr_sets[set].nvariants || !slow || !fast)
        return 0;
    const gr_set_info_t *s = &gr_sets[set];
    m.set = -1;
    m.fast_bytes = 0;
    m.gradius3 = s->gradius3;
    for (int p = 0; p < GR_P_COUNT; p++)
        m.part[p] = parts[p];
    m.tiles = (uint16_t *)slow;
    m.sprite_ram = m.gradius3 ? NULL : (uint16_t *)slow + 0x20000;

    memset(map, 0, sizeof(map));
    for (int n = 0; n < 2; n++)
        for (int p = 0; p < 256; p++)
            map[n].fetch[p] = zero_page;
    map_rom(&map[0], 0x000000, s->part_size[GR_P_MAIN], parts[GR_P_MAIN]);
    map_rom(&map[1], 0x000000, s->part_size[GR_P_SUB], parts[GR_P_SUB]);
    map_ram(&map[0], 0x040000, 0x4000, m.gradius3 ? m.work[0] : m.share);
    if (m.gradius3)
    {
        map_ram(&map[0], 0x100000, 0x4000, m.share);
        map_ram(&map[0], 0x180000, 0x20000, m.tiles);
        map_ram(&map[1], 0x100000, 0x4000, m.work[1]);
        map_ram(&map[1], 0x200000, 0x4000, m.share);
        map_ram(&map[1], 0x280000, 0x20000, m.tiles);
        map_rom(&map[1], 0x400000, 0x200000, parts[GR_P_GFX]);
        m.lines = 256;
        m.per_line = 651;
        m.frame_cycles = 166667;
    }
    else
    {
        map_ram(&map[1], 0x040000, 0x4000, m.share);
        for (int n = 0; n < 2; n++)
            map_ram(&map[n], 0x060000, 0x4000, m.work[n]);
        map_ram(&map[0], 0x100000, 0x4000, m.t.fix);
        map_ram(&map[0], 0x120000, 0x4000, m.t.video[0]);
        map_ram(&map[0], 0x140000, 0x4000, m.t.sprite);
        if (s->part_size[GR_P_DATA])
            map_rom(&map[1], 0x080000, 0x20000, parts[GR_P_DATA]);
        map_ram(&map[1], 0x400000, 0x4000, m.t.sprite);
        map_ram(&map[1], 0x480000, 0x4000, m.t.video[0]);
        map_ram(&map[1], 0x500000, 0x40000, m.tiles);
        map_rom(&map[1], 0x600000, 0x180000, parts[GR_P_GFX]);
        map_ram(&map[1], 0x780000, 0x20000, m.sprite_ram);
        m.lines = 264;
        m.per_line = 576;
        m.frame_cycles = 264 * 576;
    }
    if (!gr_sound_memory(fast))
        return 0;
    keep_pages(s, fast);

    m.set = set;
    m.variant = variant;
    uint8_t dips[GR_DIP_PORTS];
    gr_dip_defaults(set, variant, dips);
    gr_set_dips(dips);
    static int cpu_done;
    if (!cpu_done)
    {
        m68k_init();
        m68k_set_cpu_type(M68K_CPU_TYPE_68000);
        cpu_done = 1;
    }
    gr_video_init();
    gr_sound_start();
    gr_reset();
    return 1;
}

void gr_stop(void)
{
    m.set = -1;
}

int gr_running(void)
{
    return m.set;
}

uint32_t gr_fast_bytes(void)
{
    return m.fast_bytes;
}

const gr_stats_t *gr_stats(void)
{
    m.stats.main_pc = cur == 0 ? m68k_get_reg(NULL, M68K_REG_PC) : cpu[0].regs.w[1];
    m.stats.sub_pc = cur == 1 ? m68k_get_reg(NULL, M68K_REG_PC) : cpu[1].regs.w[1];
    return &m.stats;
}

void gr_set_dips(const uint8_t *ports)
{
    for (int i = 0; i < GR_DIP_PORTS; i++)
        m.dsw[i] = ports[i];
}

void gr_reset(void)
{
    if (m.set < 0)
        return;
    memset(m.work, 0, sizeof(m.work));
    memset(m.share, 0, sizeof(m.share));
    if (m.gradius3)
        memset(&m.g, 0, sizeof(m.g));
    else
    {
        memset(&m.t, 0, sizeof(m.t));
        memset(m.t.sprite_wait, 0xff, sizeof(m.t.sprite_wait));
        memset(m.t.sprite_show, 0xff, sizeof(m.t.sprite_show));
    }
    memset(m.pal, 0, sizeof(m.pal));
    memset(m.tiles, 0, gr_sets[m.set].tile_ram);
    m.pal_dirty = 1;
    m.rega = 0;
    m.video_reg = 0;
    memset(m.scroll, 0, sizeof(m.scroll));
    memset(m.k51937, 0, sizeof(m.k51937));
    m.need_process = 0;
    m.busy_until = 0;
    m.priority = m.irqa_on = m.irqb_mask = 0;
    m.sub_running = m.gradius3 ? 0 : 1;
    m.nevents = 0;
    m.frame_cycle = 0;
    memset(&m.stats, 0, sizeof(m.stats));
    if (!m.gradius3)
    {
        cur = 1;
        m.regb = 4;
        cpub_w(0, 0xffff); /* the bank at 700000 back to the first */
    }
    for (int n = 1; n >= 0; n--)
    {
        cur = n;
        gr_bus = &map[n];
        cpu[n].pending = 0;
        cpu[n].debt = 0;
        m68k_set_irq(0);
        m68k_pulse_reset();
        gr_m68k_swap(&cpu[n].regs, NULL);
    }
}

/* ---------------------------------------------------------------------------
 * Running
 * ------------------------------------------------------------------------ */

/* Runs CPU n for `cycles` from `base`, carrying the overshoot of the
 * instruction that crossed the end into its next slice. */
static void GR_HOT(run)(int n, int32_t base, int32_t cycles)
{
    const int32_t target = cycles - cpu[n].debt;
    if (target <= 0)
    {
        cpu[n].debt -= cycles;
        return;
    }
    switch_to(n);
    m.frame_cycle = base;
    if (n && m.sub_running == 2)
    {
        cpu[1].pending = 0;
        m68k_set_irq(0);
        m68k_pulse_reset();
        m.sub_running = 1;
    }
    cpu[n].debt = m68k_execute(target) - target;
}

static void GR_HOT(twin_vblank)(void)
{
    sprite_busy(0);
    if (!(m.rega & 0x40))
    {
        if (m.need_process)
            sprites_process();
        m.need_process = 1;
        /* the list goes through a buffer: a frame's lag */
        for (int i = 0; i < 0x800; i++)
        {
            m.t.sprite_show[i] = m.t.sprite_wait[i];
            m.t.sprite_wait[i] = m.t.sprite[0x1800 + i];
        }
    }
    else
        for (int i = 0; i < 0x800; i++)
            m.t.sprite_show[i] = m.t.sprite[0x1800 + i];
    if (m.rega & 0x20)
        raise(0, 5);
    if (m.regb & 0x02)
        raise(1, 5);
}

void GR_HOT(gr_run_frame)(uint32_t inputs)
{
    if (m.set < 0)
        return;
    m.inputs = inputs;
    m.nevents = 0;
    GR_PROF_START(t0);
    m.busy_until -= m.frame_cycles;
    m.frame_cycle = -m68k_cycles_run(); /* cycle_now() is 0 */
    if (!m.gradius3)
        twin_vblank();
    const int slices = gr_sets[m.set].slices;
    int32_t base = 0;
    for (int line = 0; line < m.lines; line++)
    {
        if (m.gradius3)
        {
            /* the lines count from 240 */
            if (line == 0)
            {
                if (m.irqa_on)
                    raise(0, 2);
                if ((m.irqb_mask & 1) && m.sub_running)
                    raise(1, 1);
            }
            else if (line == 32 && (m.irqb_mask & 2) && m.sub_running)
                raise(1, 2);
        }
        const int32_t end = (int32_t)(((int64_t)m.frame_cycles * (line + 1)) / m.lines);
        for (int k = 0; k < slices; k++)
        {
            const int32_t n = (end - base) / (slices - k);
            run(0, base, n);
            if (m.sub_running)
                run(1, base, n);
            base += n;
        }
    }
    GR_PROF_ADD(0, t0);
}

int gr_take_events(const gr_event_t **events)
{
    *events = m.events;
    return m.nevents;
}

#if GR_HOST
/* the host harness's look into a CPU's memory */
unsigned gr_host_peek(int n, unsigned a)
{
    switch_to(n);
    return gr_m68k_read8(a);
}
#endif
