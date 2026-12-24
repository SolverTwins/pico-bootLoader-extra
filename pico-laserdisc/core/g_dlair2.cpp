/*
 * Dragon's Lair II: Time Warp (Leland, 1991): a PC on a board, an 8088 at
 * 10 MHz whose program copies itself to RAM, a Sony LDP-1450 on its second
 * serial port, the PC speaker, and a small serial EEPROM for the settings.
 * The ports follow Hypseus' game/lair2.cpp (GPL-2.0-or-later, Matt Ownby and
 * others) and MAME's cinematronics/dlair2.cpp. The CPU is MAME's V30, which
 * runs the same program; its clock is set to do as much work as the 8088.
 */
#include <string.h>
#include <stdio.h>
#include <stdlib.h>

#include "dl_port.h"
#include "game.h"
#include "ldp1450.h"
#include "v30.h"

#define CPU_HZ 4700000
#define SLICES 16 /* a field: about a millisecond each */

v30_cpu ld_v30; /* 4 KB of tables: one for all the games with an 8088 */
#define cpu ld_v30
static ldp1450_t ldp;
static uint8_t *mem, pads, ext, port61, pit_lo, pit_half, ier;
static uint16_t ee[128];
static uint8_t ee_old, ee_op, ee_abits, ee_bits;
static uint16_t ee_data, ee_addr;
static uint8_t rx[64], rx_head, rx_tail, vector;
static uint8_t coins, coin_was;
static uint32_t timer, frac, pit, phase, rate;
static const uint8_t *opt;

/* what the program shows of each page: 0 none, else the page of mem + 1 */
#ifdef LD_HOST
extern "C" { extern uint8_t dl2_touched[512]; uint8_t dl2_touched[512]; uint32_t dl2_pc(void); }
uint32_t dl2_pc(void) { return cpu.pc(); }
#endif

static void raise(uint8_t v)
{
    vector = v;
    cpu.set_irq(1);
}

static int ack(void *) { return vector; }

static void ee_write(uint8_t v)
{
    if (!(v & 4))
    {
        ee_op = 0xff;
        ee_addr = ee_data = 0;
        ee_bits = ee_abits = 0;
    }
    else if ((v & 2) && !(ee_old & 2))
    {
        const uint8_t d = v & 1;
        if (ee_op == 0xff)
        {
            ee_data = (uint16_t)(ee_data << 1 | d);
            if (ee_data & 4)
                ee_op = ee_data & 3;
        }
        else if (ee_abits < 8)
        {
            ee_addr = (uint16_t)(ee_addr << 1 | d);
            if (++ee_abits == 2 && (ee_op == 0 || ee_op == 3))
                ext |= 1;
            ext = (uint8_t)((ext & ~1) | ((ee[ee_addr & 127] >> 15) & 1));
        }
        else
        {
            uint16_t *w = &ee[ee_addr & 127];
            if (ee_op == 2)
                ext = (uint8_t)((ext & ~1) | ((*w >> (15 - (ee_bits & 15))) & 1));
            else if (ee_op == 1 && ee_bits < 16)
            {
                *w = (uint16_t)((ee_bits ? *w << 1 : 0) | d);
                ext |= 1;
            }
            ee_bits++;
        }
    }
    ee_old = v;
}

static uint8_t in8(void *, uint32_t p)
{
    switch (p)
    {
    case 0x61:
        return port61;
    case 0x201:
        return pads;
    case 0x202:
        return ext;
    case 0x2f8:
        return rx_head != rx_tail ? rx[rx_tail++ & 63] : 0;
    case 0x2f9:
        return ier;
    case 0x2fa:
        return rx_head != rx_tail ? 4 : 0;
    case 0x2fd:
    case 0x2fe:
        return 0x30;
    default:
        return 0;
    }
}

static void out8(void *, uint32_t p, uint8_t v)
{
    switch (p)
    {
    case 0x20:
        if (v == 0x20 && rx_head != rx_tail && ier)
            raise(0x0b);
        break;
    case 0x42:
        if (pit_half ^= 1)
            pit_lo = v;
        else
        {
            pit = pit_lo | v << 8;
            ld_log("speaker", pit);
        }
        break;
    case 0x43:
        pit_half = 0;
        break;
    case 0x61:
        if ((port61 ^ v) & 3)
            ld_log("gate", v & 3);
        port61 = v;
        break;
    case 0x202:
        if (v & 0x40)
        {
            /* the coin mechanism's answer is put away */
            if (coins)
                coins--;
            ext &= ~0x3c;
        }
        else if (coins)
            ext |= 0x04;
        ee_write(v);
        break;
    case 0x2f8:
        ldp1450_write(&ldp, v);
        break;
    case 0x2f9:
        ier = v;
        break;
    default:
        break;
    }
}

static uint16_t in16(void *c, uint32_t p) { return (uint16_t)(in8(c, p) | in8(c, p + 1) << 8); }
static void out16(void *c, uint32_t p, uint16_t v)
{
    out8(c, p, (uint8_t)v);
    out8(c, p + 1, (uint8_t)(v >> 8));
}
static uint8_t rd8(void *, uint32_t a)
{
#ifdef LD_HOST
    dl2_touched[a >> 11] |= 1;
#endif
    (void)a;
    return 0xff;
}
static uint16_t rd16(void *c, uint32_t a) { return (uint16_t)(rd8(c, a) | rd8(c, a + 1) << 8); }
static void wr8(void *, uint32_t a, uint8_t)
{
#ifdef LD_HOST
    dl2_touched[a >> 11] |= 2;
#endif
    (void)a;
}
static void wr16(void *c, uint32_t a, uint16_t v) { wr8(c, a, (uint8_t)v); }

static void reset(void)
{
    cpu.reset();
    cpu.m_icount = 0;
    memset(mem + 0x10000, 0, 0x1000);
    ext = 1;
    port61 = pit_half = ier = 0;
    pit = phase = 0;
    ee_old = 0;
    ee_op = 0xff;
    ee_abits = ee_bits = 0;
    ee_addr = ee_data = 0;
    rx_head = rx_tail = 0;
    coins = coin_was = 0;
    timer = frac = 0;
    ldp1450_reset(&ldp, &ld_player);
    ld_overlay_serial++;
}

/* The program's compiler tested "no byte has come" (ff) in 16 bits where it
 * meant 8, so the program does not wait for the player's answers. On the real
 * machine that seldom shows. inc al, nop for sub ah,ah, inc ax. */
static void mend(uint8_t *m)
{
    static const uint8_t is[6] = {0x88, 0x46, 0xff, 0x2a, 0xe4, 0x40};
    for (uint32_t i = 0; i < 0xfff0; i++)
        if (!memcmp(m + i, is, sizeof(is)) && (m[i + 6] & 0xfe) == 0x74)
        {
            m[i + 3] = 0xfe;
            m[i + 4] = 0xc0;
            m[i + 5] = 0x90;
            ld_log("mended", i);
        }
    /* At power-on it tests the RAM that is the ROM's here: say it is good.
     * The sum of the ROM, checked next, is no longer right. */
    static const uint8_t ram[10] = {0x56, 0x2b, 0xf6, 0x2b, 0xc0, 0x50, 0x56, 0xb9, 0x00, 0x10}, good[4] = {0xb8, 0x01, 0x00, 0xc3},
                         sum[5] = {0x3b, 0xc7, 0x74, 0x0f, 0xb8};
    for (uint32_t i = 0xe000; i < 0xfff0; i++)
        if (!memcmp(m + i, ram, sizeof(ram)))
            memcpy(m + i, good, sizeof(good));
        else if (!memcmp(m + i, sum, sizeof(sum)))
            m[i + 2] = 0xeb;
}

static void init(uint8_t *m, const uint8_t *dips, uint32_t samplerate)
{
    mend(m);
    mem = m;
    opt = dips;
    rate = samplerate;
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
    for (int p = 0; p < 32; p++)
    {
        /* The program copies its ROM to 10000 and stays there: both are the
         * same memory here. The loader reads it again for a reset. */
        b.rd[(0xf0000 >> 11) + p] = b.rd[(0x10000 >> 11) + p] = b.wr[(0x10000 >> 11) + p] = m + (p << 11);
    }
    /* the vectors at the bottom, and the stack it starts with */
    b.rd[0] = b.wr[0] = m + 0x10000;
    b.rd[31] = b.wr[31] = m + 0x10800;
#ifdef LD_HOST
    if (getenv("LOWRAM"))
    {
        static uint8_t low[0x10000];
        for (int p = 0; p < 32; p++)
            b.rd[p] = b.wr[p] = low + (p << 11);
    }
#endif
    memset(ld_overlay_rgb[1], 255, 3);
    memset(ld_overlay_rgb[2], 0, 3);
    memset(ee, 0, sizeof(ee));
    ldp.ldp = &ld_player;
    cpu.start();
    reset();
}

static void DL_HOT(field)(uint16_t in, int16_t *audio, int n)
{
    pads = (uint8_t)~((in & LD_UP ? 0x01 : 0) | (in & LD_DOWN ? 0x02 : 0) | (in & LD_LEFT ? 0x04 : 0) |
                      (in & LD_RIGHT ? 0x08 : 0) | (in & LD_START1 ? 0x10 : 0) | (in & LD_START2 ? 0x20 : 0) |
                      (in & (LD_B1 | LD_B2) ? 0x40 : 0) | (in & LD_SERVICE ? 0x80 : 0));
    if ((in & LD_COIN) && !coin_was)
        coins++;
    coin_was = (in & LD_COIN) != 0;
    ldp_vsync(&ld_player);
    int done = 0;
    for (int s = 0; s < SLICES; s++)
    {
        frac += (uint32_t)((uint64_t)CPU_HZ * 100000 / 5994);
#ifdef LD_HOST
        if (getenv("TRACE"))
        {
            static uint32_t ring[256], k, dead;
            for (int i = 0; i < 1500 && !dead; i++)
            {
                cpu.m_icount = 0;
                cpu.run(1);
                ring[k++ & 255] = cpu.pc();
                if (cpu.pc() < 0x10000 || (cpu.pc() & 0xf0000) == 0xe0000)
                {
                    dead = 1;
                    for (int j = 0; j < 256; j++)
                        printf("%05x ", ring[(k + j) & 255]);
                    printf("\n");
                }
            }
        }
        else
#endif
        cpu.run((int)(frac / (SLICES * 1000)));
        frac %= SLICES * 1000;
        timer += 182000;
        if (timer >= 599400u * SLICES)
        {
            timer -= 599400u * SLICES;
            raise(0x1c);
        }
        else
        {
            const int c = ldp1450_read(&ldp);
            if (c >= 0)
            {
                rx[rx_head++ & 63] = (uint8_t)c;
                ld_log("ldp says", (uint32_t)c);
            }
            if (rx_head != rx_tail && ier)
                raise(0x0b);
        }
        const int to = (s + 1) * n / SLICES;
        if ((port61 & 3) == 3 && pit > 60)
        {
            const uint32_t step = (uint32_t)((1193182ull << 32) / pit / rate);
            for (int i = done; i < to; i++)
            {
                phase += step;
                const int32_t v = audio[i] + (phase & 0x80000000u ? 5000 : -5000);
                audio[i] = (int16_t)(v > 32767 ? 32767 : v < -32768 ? -32768 : v);
            }
        }
        done = to;
    }
}

extern "C" uint8_t ld_font(int c, int line); /* the program's 8x8 letters, first pixel in bit 0 */

static bool DL_HOT(overlay)(int y, uint8_t row[320])
{
    if (!ldp.shown)
        return false;
    /* letters of twice 8x8, white with a black edge */
    const int x0 = ldp.x * 33 / 10 - 14, y0 = ldp.y * 38 / 10 - 4;
    bool any = false;
    for (int l = 0; l < 3; l++)
    {
        const int top = y0 + l * 22;
        if (y < top - 1 || y > top + 16 || !ldp.str[l][0])
            continue;
        if (!any)
            memset(row, 0, 320);
        any = true;
        for (int pass = 0; pass < 2; pass++)
            for (int dy = pass ? 0 : -1; dy <= (pass ? 0 : 1); dy++)
            {
                const int gy = y - top + dy;
                if (gy < 0 || gy > 15)
                    continue;
                for (int i = 0; ldp.str[l][i]; i++)
                {
                    const uint8_t b = ld_font((uint8_t)ldp.str[l][i], gy >> 1);
                    for (int k = 0; b && k < 16; k++)
                        if (b >> (k >> 1) & 1)
                        {
                            const int x = x0 + 16 * i + k;
                            if (x < 1 || x > 318)
                                continue;
                            if (pass)
                                row[x] = 1;
                            else
                                row[x - 1] = row[x] = row[x + 1] = 2;
                        }
                }
            }
    }
    return any;
}

static uint8_t *nvram(uint32_t *size)
{
    *size = sizeof(ee);
    return (uint8_t *)ee;
}

static const ld_romfile_t roms[] = {
    {"dl2_319.bin", 0xe9453a1b, 0x10000, 0, 0},
    {"dl2-span.bin", 0x4b9a811d, 0x10000, 0, 1},
};
static const char *const n_lang[] = {"English", "Espanol"};
static const ld_dip_t dips[] = {{"Language", n_lang, 2, 0}};

extern "C" const ld_game_t game_dlair2 = {
    "Dragon's Lair II", "Leland, 1991", "DLAIR2", "dlair2.zip", "lair2.pld", "lair2.txt", roms, 2, 2, 0x10000, dips, 1, 2, 160,
    init, reset, field, overlay, nvram,
};
