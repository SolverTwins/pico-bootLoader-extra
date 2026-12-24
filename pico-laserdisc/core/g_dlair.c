/*
 * Dragon's Lair (rev. F2) and Space Ace (rev. A3), Cinematronics, 1983: one
 * board, a Z80 at 4 MHz, an AY-3-8910, a scoreboard of LEDs beside the screen
 * and a Pioneer LD-V1000. The timing of the laserdisc's strobes and the fast
 * boot are Hypseus'. The LEDs are shown in the first lines of the picture.
 */
#include <string.h>

#include "ay8910.h"
#include "dl_port.h"
#include "game.h"
#include "ldv1000.h"
#include "z80.h"

#define CPU_HZ 4000000
#define FIELD_Q8 ((uint32_t)(((uint64_t)CPU_HZ * 1000u << 8) / 59940))
#define IRQ_CYCLES 131072

/* cycles from the start of a field (vertical sync) to the strobe edges,
 * Hypseus' ldv1000.cpp at 4 MHz: vsync 27.1 us, status strobe 500 us after it
 * for 26 us, the command strobe 54 us later for 25 us */
#define T_STATUS_ON 2108
#define T_STATUS_OFF 2212
#define T_COMMAND_ON 2428
#define T_COMMAND_OFF 2528

extern z80_t ld_z80; /* in g_cliff.c */
#define cpu ld_z80

/* the CPU state compared by the idle skipping, see dl_machine.c */
typedef struct
{
    uint16_t pc, sp, af, bc, de, hl, ix, iy, wz, alt[4];
    uint8_t flags[8];
} dl_idle_t;

typedef struct
{
    uint8_t *rom, *ram;
    ay8910_t ay;
    ldv1000_t ldv;
    uint8_t ay_latch, dsw1, dsw2, strobes, inputs, system, ace;
    uint8_t digit[16]; /* 0-5 player 1's score, 6 its lives, 7 player 2's lives, 8-13 its score, 14-15 credits */
    uint8_t skill;     /* Space Ace's lamps: 1 cadet, 2 captain, 4 ace */
    uint32_t frac, irq_wait, seg_end, field;
    int16_t *audio;
    int audio_n, audio_done;
    /* idle skipping */
    uint8_t dirty, idle_r;
    uint16_t idle_pc;
    dl_idle_t idle_state;
    uint32_t idle_t;
} board_t;
static board_t b;
static const uint8_t *opt;
static const uint8_t empty_page[256]; /* nothing is fitted at 0x8000-0x9fff on Dragon's Lair's */

/* the CPU's position in the field, also in the middle of z80_run */
static inline uint32_t now(void)
{
    const int32_t p = (int32_t)b.seg_end - cpu.icount;
    return p < 0 ? 0 : (uint32_t)p;
}

/* Idle skipping. Most of the time the program waits: its main loop polls the
 * joystick port, and its laserdisc routines poll the strobes. When the CPU
 * reads the same port from the same instruction twice, and in between no
 * register (except R) and no byte of RAM or of the board has changed, it is
 * in a loop that repeats unchanged until something from outside changes: a
 * strobe edge, the IRQ, or the next field. Those happen only at the end of the
 * CPU's current run (see field()), so the rest of the run is skipped.
 * The R register is advanced by what the skipped turns of the loop would have
 * added (the game uses it as a source of chance), so the program behaves as
 * before; only the loop's position at the next event can differ.
 */

static inline void idle_snapshot(const z80_t *z, dl_idle_t *s)
{
    s->pc = z->pc.w;
    s->sp = z->sp.w;
    s->af = z->af.w;
    s->bc = z->bc.w;
    s->de = z->de.w;
    s->hl = z->hl.w;
    s->ix = z->ix.w;
    s->iy = z->iy.w;
    s->wz = z->wz.w;
    s->alt[0] = z->af2.w;
    s->alt[1] = z->bc2.w;
    s->alt[2] = z->de2.w;
    s->alt[3] = z->hl2.w;
    s->flags[0] = z->f.s_val;
    s->flags[1] = z->f.z_val;
    s->flags[2] = z->f.yx_val;
    s->flags[3] = z->f.h_val;
    s->flags[4] = z->f.pv_val;
    s->flags[5] = (uint8_t)((z->f.n ? 1 : 0) | (z->f.c ? 2 : 0));
    s->flags[6] = z->f.q;
    s->flags[7] = (uint8_t)(z->iff1 | (z->iff2 << 1) | (z->halt << 2) | (z->im << 3));
}

static inline void DL_HOT(idle_check)(board_t *m)
{
    z80_t *c = &cpu;
    dl_idle_t now_state;
    idle_snapshot(c, &now_state);
    const uint32_t t = now();
    if (!m->dirty && c->prvpc.w == m->idle_pc && !memcmp(&now_state, &m->idle_state, sizeof(now_state)) &&
        t > m->idle_t && c->icount > 0)
    {
        /* one turn of the loop took t - idle_t cycles and advanced R by this */
        const uint32_t turn = t - m->idle_t;
        const uint8_t dr = (uint8_t)((c->r - m->idle_r) & 0x7f);
        const uint32_t turns = (uint32_t)c->icount / turn;
        c->r = (uint8_t)(c->r + turns * dr);
        c->icount = 0; /* the run ends after this instruction */
    }
    m->idle_pc = c->prvpc.w;
    m->idle_state = now_state;
    m->idle_r = c->r;
    m->idle_t = t;
    m->dirty = 0;
}

#define AY_LEVEL 15000
static void DL_HOT(ay_catch_up)(void)
{
    if (!b.audio)
        return;
    int due = (int)((uint64_t)now() * (uint32_t)b.audio_n / b.field);
    due = due > b.audio_n ? b.audio_n : due;
    if (due > b.audio_done)
    {
        ay_render(&b.ay, b.audio + b.audio_done, due - b.audio_done, AY_LEVEL);
        b.audio_done = due;
    }
}

static uint8_t DL_HOT(mem_r)(z80_t *c, uint16_t a)
{
    (void)c;
    if (a < 0xc000 || a >= 0xe000)
        return 0;
    switch (a & 0x38)
    {
    case 0x00: /* registers 14 and 15 are the DIP switches */
        idle_check(&b);
        return ay_read(&b.ay, b.ay_latch);
    case 0x08:
        idle_check(&b);
        return b.inputs;
    case 0x10:
        idle_check(&b);
        return (uint8_t)(b.system | b.strobes);
    case 0x20:
        b.dirty = 1; /* reading it can change the player's state */
        return ldv_read(&b.ldv);
    default:
        return 0xff;
    }
}

static void DL_HOT(mem_w)(z80_t *c, uint16_t a, uint8_t v)
{
    (void)c;
    if (a >= 0xa000 && a < 0xc000)
    {
        uint8_t *p = &b.ram[a & 0x7ff]; /* not through the page table: idle_check() must know */
        if (*p != v)
        {
            *p = v;
            b.dirty = 1;
        }
        return;
    }
    if (a < 0xe000)
        return;
    b.dirty = 1;
    switch (a & 0x38)
    {
    case 0x00:
        ay_catch_up();
        ay_write(&b.ay, b.ay_latch, v);
        break;
    case 0x10:
        b.ay_latch = v & 0x0f;
        break;
    case 0x20:
        ld_log("command", v);
        /* the delays are over at the first search; Space Ace then checks its ROMs */
        if (b.ace && v == 0xf7 && b.rom[0x121b] == 0x00)
            b.rom[0x121b] = b.rom[0x123a] = 0xf0;
        ldv_write(&b.ldv, v);
        break;
    case 0x30:
    case 0x38:
    {
        const int d = ((a & 0x38) == 0x38 ? 0 : 8) + (a & 7);
        if (v == 0xcc)
        {
            const uint8_t lamp = d == 3 ? 4 : d == 5 ? 2 : d == 6 ? 1 : 0;
            if ((d == 7 || lamp) && b.skill != lamp)
            {
                b.skill = lamp;
                ld_overlay_serial++;
            }
        }
        else if (b.digit[d] != (v & 0x0f))
        {
            b.digit[d] = v & 0x0f;
            ld_overlay_serial++;
        }
        break;
    }
    default:
        break;
    }
}

static uint8_t port_r(z80_t *c, uint16_t port)
{
    (void)c;
    (void)port;
    return 0xff;
}
static void port_w(z80_t *c, uint16_t port, uint8_t v)
{
    (void)c;
    (void)port;
    (void)v;
}

static void reset(void)
{
    z80_reset(&cpu);
    cpu.icount = 0;
    memset(b.ram, 0, 0x800);
    ay_reset(&b.ay);
    if (b.ace)
    {
        /* a switch that is on reads 0: 5 lives, harder sooner; LD-V1000,
         * endless lives. All others off, the engineers' play test (0x08 of
         * the second bank), where nobody ever dies, among them. */
        b.dsw1 = (uint8_t)(0xff & ~((opt[0] ? 0x02 : 0) | (opt[1] ? 0x0c : 0)));
        b.dsw2 = (uint8_t)(0xfe & ~(opt[2] ? 0x20 : 0));
    }
    else
    {
        b.dsw1 = (uint8_t)(0x02 | (opt[0] ? 0x20 : 0));
        b.dsw2 = (uint8_t)((opt[1] == 0 ? 0xd8 : opt[1] == 1 ? 0x58 : 0x48) | (opt[2] ? 0x04 : 0));
    }
    /* two delays of about 15 s each at power-on become zero */
    b.rom[0x121b] = 0;
    b.rom[b.ace ? 0x123a : 0x1235] = 0;
    b.ay_latch = b.strobes = b.skill = 0;
    b.irq_wait = IRQ_CYCLES;
    b.frac = 0;
    memset(b.digit, 15, sizeof(b.digit));
    ldv_reset(&b.ldv);
    ld_blank = false;
    ld_overlay_serial++;
}

static void init(uint8_t *mem, const uint8_t *dips, uint32_t samplerate, uint8_t ace)
{
    static const uint8_t rgb[3][3] = {{16, 16, 24}, {240, 200, 64}, {255, 48, 32}};
    memset(&b, 0, sizeof(b));
    memcpy(ld_overlay_rgb[1], rgb, sizeof(rgb));
    b.ace = ace;
    b.rom = mem;
    b.ram = mem + 0xa000;
    opt = dips;
    ay_init(&b.ay, CPU_HZ / 2, samplerate);
    ldv_init(&b.ldv, &ld_player);
    z80_init(&cpu);
    cpu.read = mem_r;
    cpu.write = mem_w;
    cpu.in = port_r;
    cpu.out = port_w;
    for (int p = 0; p < 0xa0; p++)
        cpu.rd_page[p] = p < (ace ? 0xa0 : 0x80) ? mem + (p << 8) : empty_page;
    for (int p = 0xa0; p < 0xc0; p++)
        cpu.rd_page[p] = b.ram + ((p & 7) << 8);
    reset();
}
static void init_lair(uint8_t *mem, const uint8_t *dips, uint32_t rate) { init(mem, dips, rate, 0); }
static void init_ace(uint8_t *mem, const uint8_t *dips, uint32_t rate) { init(mem, dips, rate, 1); }

static void DL_HOT(field)(uint16_t in, int16_t *audio, int n)
{
    uint8_t p = (uint8_t)((in & LD_UP ? 1 : 0) | (in & LD_DOWN ? 2 : 0) | (in & LD_LEFT ? 4 : 0) | (in & LD_RIGHT ? 8 : 0) |
                          (in & (LD_B1 | LD_B2) ? 16 : 0));
    /* Space Ace asks for the skill just after START, on three buttons of its
     * own that it does not look at later: left, up and right press them too */
    if (b.ace)
        p |= (uint8_t)((in & LD_LEFT ? 32 : 0) | (in & LD_UP ? 64 : 0) | (in & LD_RIGHT ? 128 : 0));
    b.inputs = (uint8_t)~p;
    b.system = (uint8_t)(0x30 | (~((in & LD_START1 ? 1 : 0) | (in & LD_START2 ? 2 : 0) | (in & LD_COIN ? 4 : 0)) & 0x0f));
    b.ay.port_in[0] = (uint8_t)(b.dsw1 | (in & LD_SERVICE && !b.ace ? 0x80 : 0));
    b.ay.port_in[1] = b.dsw2;

    b.frac += FIELD_Q8;
    const uint32_t len = b.frac >> 8;
    b.frac &= 0xff;
    b.field = len;
    b.audio = audio;
    b.audio_n = n;
    b.audio_done = 0;
    ldp_vsync(&ld_player);
    b.strobes = 0;

    static const uint16_t edge_at[4] = {T_STATUS_ON, T_STATUS_OFF, T_COMMAND_ON, T_COMMAND_OFF};
    static const uint8_t edge_bits[4] = {0x40, 0x00, 0x80, 0x00};
    uint32_t pos = 0, irq_at = b.irq_wait;
    int e = 0;
    while (pos < len)
    {
        uint32_t next = len;
        if (e < 4 && edge_at[e] < next)
            next = edge_at[e];
        if (irq_at < next)
            next = irq_at;
        if (next > pos)
        {
            b.seg_end = next;
            b.dirty = 1; /* something may have changed: no skip on the first read */
            z80_run(&cpu, (int)(next - pos));
            pos = next;
        }
        if (e < 4 && pos == edge_at[e])
            b.strobes = edge_bits[e++];
        if (pos == irq_at)
        {
            z80_hold_irq(&cpu, 0xff);
            irq_at += IRQ_CYCLES;
        }
    }
    b.irq_wait = irq_at - len;
    ay_render(&b.ay, audio + b.audio_done, n - b.audio_done, AY_LEVEL);
    b.audio = NULL;
}

/* 5x7 glyphs, one byte per row, bit 4 leftmost */
static const struct
{
    char c;
    uint8_t rows[7];
} glyphs[] = {
    {'0', {0x0e, 0x11, 0x13, 0x15, 0x19, 0x11, 0x0e}}, {'1', {0x04, 0x0c, 0x04, 0x04, 0x04, 0x04, 0x0e}},
    {'2', {0x0e, 0x11, 0x01, 0x02, 0x04, 0x08, 0x1f}}, {'3', {0x1f, 0x02, 0x04, 0x02, 0x01, 0x11, 0x0e}},
    {'4', {0x02, 0x06, 0x0a, 0x12, 0x1f, 0x02, 0x02}}, {'5', {0x1f, 0x10, 0x1e, 0x01, 0x01, 0x11, 0x0e}},
    {'6', {0x06, 0x08, 0x10, 0x1e, 0x11, 0x11, 0x0e}}, {'7', {0x1f, 0x01, 0x02, 0x04, 0x08, 0x08, 0x08}},
    {'8', {0x0e, 0x11, 0x11, 0x0e, 0x11, 0x11, 0x0e}}, {'9', {0x0e, 0x11, 0x11, 0x0f, 0x01, 0x02, 0x0c}},
    {'A', {0x0e, 0x11, 0x11, 0x1f, 0x11, 0x11, 0x11}}, {'B', {0x1e, 0x11, 0x11, 0x1e, 0x11, 0x11, 0x1e}},
    {'C', {0x0e, 0x11, 0x10, 0x10, 0x10, 0x11, 0x0e}}, {'D', {0x1c, 0x12, 0x11, 0x11, 0x11, 0x12, 0x1c}},
    {'E', {0x1f, 0x10, 0x10, 0x1e, 0x10, 0x10, 0x1f}}, {'I', {0x0e, 0x04, 0x04, 0x04, 0x04, 0x04, 0x0e}},
    {'L', {0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x1f}}, {'N', {0x11, 0x19, 0x15, 0x13, 0x11, 0x11, 0x11}}, {'P', {0x1e, 0x11, 0x11, 0x1e, 0x10, 0x10, 0x10}},
    {'R', {0x1e, 0x11, 0x11, 0x1e, 0x14, 0x12, 0x11}}, {'S', {0x0f, 0x10, 0x10, 0x0e, 0x01, 0x01, 0x1e}},
    {'T', {0x1f, 0x04, 0x04, 0x04, 0x04, 0x04, 0x04}}, {'U', {0x11, 0x11, 0x11, 0x11, 0x11, 0x11, 0x0e}},
};


#define TEXT_Y 3
#define ROWS 12

static uint8_t *cell(uint8_t *d, char c, int y, uint8_t colour)
{
    for (unsigned i = 0; i < sizeof(glyphs) / sizeof(glyphs[0]); i++)
        if (glyphs[i].c == c)
            for (int x = 0; x < 5; x++)
                if (glyphs[i].rows[y] & (0x10 >> x))
                    d[x] = colour;
    return d + 6;
}
static void text(uint8_t *row, int at, const char *s, int y, uint8_t colour)
{
    for (row += 28 + 6 * at; *s; s++)
        row = cell(row, *s, y, colour);
}
static void digits(uint8_t *row, int at, const uint8_t *v, int n, int y)
{
    /* Space Ace blanks a digit with 0x0a */
    const char *map = b.ace ? "0123456789 BCDE " : "0123456789ABCDE ";
    for (row += 28 + 6 * at; n--; v++)
        row = cell(row, map[*v & 15], y, 3);
}

static bool overlay(int y, uint8_t row[320])
{
    if (y >= ROWS || !opt[3])
        return false;
    memset(row, 1, 320);
    y -= TEXT_Y;
    if (y < 0 || y > 6)
        return true;
    text(row, 0, "1UP", y, 2);
    digits(row, 4, b.digit, 6, y);
    text(row, 11, "L", y, 2);
    digits(row, 12, b.digit + 6, 1, y);
    if (b.ace)
    {
        text(row, 16, b.skill & 4 ? "  ACE" : b.skill & 2 ? "CAPTAIN" : b.skill & 1 ? " CADET" : "", y, 3);
        text(row, 25, "CR", y, 2);
        digits(row, 28, b.digit + 14, 2, y);
    }
    else
    {
        text(row, 17, "CREDITS", y, 2);
        digits(row, 25, b.digit + 14, 2, y);
    }
    text(row, 31, "2UP", y, 2);
    digits(row, 35, b.digit + 8, 6, y);
    text(row, 42, "L", y, 2);
    digits(row, 43, b.digit + 7, 1, y);
    return true;
}

static const ld_romfile_t roms_lair[] = {
    {"dl_f2_u1.bin", 0xf5ea3b9d, 0x2000, 0x0000, 0xff},
    {"dl_f2_u2.bin", 0xdcc1dff2, 0x2000, 0x2000, 0xff},
    {"dl_f2_u3.bin", 0xab514e5b, 0x2000, 0x4000, 0xff},
    {"dl_f2_u4.bin", 0xf5ec23d2, 0x2000, 0x6000, 0xff},
};
static const ld_romfile_t roms_ace[] = {
    {"sa_a3_u1.bin", 0x427522d0, 0x2000, 0x0000, 0xff},
    {"sa_a3_u2.bin", 0x18d0262d, 0x2000, 0x2000, 0xff},
    {"sa_a3_u3.bin", 0x4646832d, 0x2000, 0x4000, 0xff},
    {"sa_a3_u4.bin", 0x57db2a79, 0x2000, 0x6000, 0xff},
    {"sa_a3_u5.bin", 0x85cbcdc4, 0x2000, 0x8000, 0xff},
};
static const char *const n_lives[] = {"3", "5"};
static const char *const n_onoff[] = {"Off", "On"};
static const char *const n_hard[] = {"Easy", "Hard"};
static const char *const n_diff[] = {"Easy", "Harder after 9", "Harder after 5"};
static const ld_dip_t dips_lair[] = {
    {"Lives", n_lives, 2, 1},
    {"Difficulty", n_diff, 3, 0},
    {"Endless lives", n_onoff, 2, 0},
    {"Scoreboard", n_onoff, 2, 1},
};
static const ld_dip_t dips_ace[] = {
    {"Lives", n_lives, 2, 1},
    {"Difficulty", n_hard, 2, 0},
    {"Endless lives", n_onoff, 2, 0},
    {"Scoreboard", n_onoff, 2, 1},
};

const ld_game_t game_dlair = {
    "Dragon's Lair", "Cinematronics 1983", "DLAIR", "dlair.zip", "lair.pld", "lair.txt", roms_lair, 4, 1, 0x8000, dips_lair, 4, 2, 160,
    init_lair, reset, field, overlay, 0,
};
const ld_game_t game_ace = {
    "Space Ace", "Cinematronics 1983", "SPACEACE", "spaceace.zip", "ace.pld", "ace.txt", roms_ace, 5, 1, 0xa000, dips_ace, 4, 2, 160,
    init_ace, reset, field, overlay, 0,
};
