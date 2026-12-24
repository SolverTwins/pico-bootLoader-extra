/*
 * Amstrad CPC 6128: Z80A, gate array 40010, CRTC HD6845S, PPI 8255,
 * AY-3-8912, uPD765A, 128 KB.
 *
 * The CPU runs an instruction at a time. The gate array stretches every
 * memory cycle to 1 us, so each instruction takes a whole number of
 * microseconds (cost() below); the picture is then moved on by as many CRTC
 * characters, one each us, with the RAM, the registers and the colours as they
 * are at that moment. Reads and writes of the chips happen at their us within
 * the instruction. That is what raster effects, splits and scrolls need.
 */
#include <stdio.h>
#include <string.h>
#include <strings.h>
#include "../core/ay.h"
#include "../core/gr_port.h"
#include "../core/machine.h"
#include "../core/z80.h"
#include "fdc.h"

const char hc_name[] = "pico-CPC";
const char hc_extensions[] = ".dsk .sna";

/* The window of the monitor that is shown: 40 characters from the 18th us after
 * HSYNC, 240 lines from the 52nd after VSYNC; it moves, or gets narrower and
 * taller, for the pictures that are not there (window()) */
static int win_x = 18, win_y = 52, win_w = 40, win_h = 240;
static int pic_top, pic_bottom, pic_left, pic_right; /* what this frame displays */

typedef struct
{
    z80_t cpu;
    ay_t ay;
    /* gate array */
    uint8_t pen, ink[17], mode, newmode, romcfg, ramcfg, romsel;
    uint8_t r52, vsyncdelay;
    /* CRTC */
    uint8_t reg[32], sel;
    uint8_t hcc, vcc, vlc, vac, inadj, hdisp, vdisp, hsync, hsc, vsync, vsc;
    uint16_t base, next; /* start of this row, and of the one below */
    /* monitor */
    uint16_t col, line, lines;
    /* PPI */
    uint8_t pa, pb, pc, pctl;
    /* time */
    uint32_t now, aydone;
    uint32_t us;      /* of this instruction, already passed on the chips */
    uint32_t typeat;
} cpc_t;

static cpc_t c;
static fdc_t fdc;
static uint8_t ram[0x20000] __attribute__((aligned(4)));
static hc_host_t host;
static const uint8_t *rom_os, *rom_basic, *rom_dos; /* 16K each */
static uint8_t *rom_block, *rom_dosblock;
static uint8_t romcopy[0x4000]; /* the firmware in SRAM: it runs all the time */
static uint8_t keyrow[16], typerow[16];
static uint8_t padrow9, padrow6, padkeys[16];
static uint32_t dec[4][256];
static uint16_t colour[18]; /* the inks as framebuffer pixels; 16 border, 17 pens 0 and 1 mixed */
static uint16_t *fb;        /* this line in the framebuffer, or NULL */
static int drawing, frame_end;
static int waited;

/* sound of the frame */
static int16_t *audio;
static int nsamples, sampleleft;
static int32_t acc[3];
static int accn;
static uint32_t ratefrac, framesteps = 19968 / 8;

int hc_optval[8];
static const char *const joy_names[] = {"Joystick", "Cursors+Space", "QAOP+Space"};
static const char *const mon_names[] = {"Colour", "Green"};
static const char *const auto_names[] = {"Off", "On"};
static const char *const snd_names[] = {"Stereo", "Mono"};
enum { O_JOY, O_MON, O_AUTO, O_SND };
const hc_option_t hc_options[] = {
    {"Pad plays as", "What the d-pad and A, B are", 3, joy_names, 0, 0},
    {"Monitor", "CTM644 or GT65", 2, mon_names, 0, 0},
    {"Start disc by itself", "Types RUN\"... for you", 2, auto_names, 1, 1},
    {"Sound", "A left, B centre, C right", 2, snd_names, 0, 0},
};
const int hc_noptions = 4;

/* ------------------------------------------------------------------ memory */
static void GR_HOT(map)(void)
{
    static const uint8_t cfg[8][4] = {{0, 1, 2, 3}, {0, 1, 2, 7}, {4, 5, 6, 7}, {0, 3, 2, 7},
                                      {0, 4, 2, 3}, {0, 5, 2, 3}, {0, 6, 2, 3}, {0, 7, 2, 3}};
    const uint8_t *b = cfg[c.ramcfg & 7];
    for (int s = 0; s < 4; s++)
    {
        uint8_t *p = ram + b[s] * 0x4000;
        const uint8_t *r = p;
        if (s == 0 && !(c.romcfg & 4))
            r = romcopy;
        if (s == 3 && !(c.romcfg & 8))
            r = c.romsel == 7 && rom_dos ? rom_dos : rom_basic;
        for (int i = 0; i < 64; i++)
        {
            c.cpu.rd_page[s * 64 + i] = r + i * 256;
            c.cpu.wr_page[s * 64 + i] = p + i * 256;
        }
    }
}

/* ------------------------------------------------------------------- sound */
#define US_PER_FRAME 19968
static void GR_HOT(sound)(void)
{
    uint32_t steps = (c.now >> 3) - c.aydone;
    c.aydone += steps;
    while (steps)
    {
        const int k = steps < (uint32_t)sampleleft ? (int)steps : sampleleft;
        ay_run(&c.ay, k, acc);
        accn += k;
        steps -= k;
        if ((sampleleft -= k) == 0)
        {
            if (audio && nsamples < HC_MAX_SAMPLES)
            {
                int l, r;
                if (hc_optval[O_SND])
                    l = r = (acc[0] + acc[1] + acc[2]) * 2 / accn;
                else
                {
                    l = (acc[0] * 3 + acc[1] * 2 + acc[2]) / accn;
                    r = (acc[2] * 3 + acc[1] * 2 + acc[0]) / accn;
                }
                /* the DC of the chip's output goes, as after the capacitor */
                c.ay.dc[0] += (l << 8) - c.ay.dc[0] >> 9;
                c.ay.dc[1] += (r << 8) - c.ay.dc[1] >> 9;
                audio[2 * nsamples] = (l - (c.ay.dc[0] >> 8)) * 5 / 4;
                audio[2 * nsamples + 1] = (r - (c.ay.dc[1] >> 8)) * 5 / 4;
                nsamples++;
            }
            acc[0] = acc[1] = acc[2] = accn = 0;
            /* 882 samples to a picture of 2496 steps */
            ratefrac += framesteps;
            sampleleft = ratefrac / 882;
            ratefrac %= 882;
        }
    }
}

/* -------------------------------------------------------- gate array, CRTC */
static const uint8_t GR_RAM_CONST hwcol[32] = {/* red, green, blue: 0 to 2, base 3 */
    13, 13, 0 + 6 + 1, 18 + 6 + 1, 1, 18 + 1, 3 + 1, 18 + 3 + 1, 18 + 1, 18 + 6 + 1, 18 + 6, 26, 18, 18 + 2, 18 + 3, 18 + 3 + 2,
    1, 6 + 1, 6, 6 + 2, 0, 2, 3, 3 + 2, 9 + 1, 9 + 6 + 1, 9 + 6, 9 + 6 + 2, 9, 9 + 2, 9 + 3, 9 + 3 + 2};

static uint16_t rgbtab[32], mixtab_ok;
static uint8_t rgb8[32][3];

static void colours(void)
{
    static const uint8_t lev[3] = {0, 0x70, 0xff};
    for (int i = 0; i < 32; i++)
    {
        int r = lev[hwcol[i] / 9], g = lev[hwcol[i] / 3 % 3], b = lev[hwcol[i] % 3];
        if (hc_optval[O_MON])
        {
            g = (hwcol[i] / 9 * 3 + hwcol[i] / 3 % 3 * 9 + hwcol[i] % 3) * 255 / 26;
            r = g / 6;
            b = g / 4;
        }
        rgb8[i][0] = r, rgb8[i][1] = g, rgb8[i][2] = b;
        rgbtab[i] = host.rgb(r, g, b);
    }
    (void)mixtab_ok;
}

static void GR_HOT(ink)(int n)
{
    colour[n] = rgbtab[c.ink[n]];
    if (n < 2)
    {
        const uint8_t *a = rgb8[c.ink[0]], *b = rgb8[c.ink[1]];
        colour[17] = host.rgb((a[0] + b[0]) / 2, (a[1] + b[1]) / 2, (a[2] + b[2]) / 2);
    }
}

static inline __attribute__((always_inline)) void irqline(int on) { z80_set_irq_line(&c.cpu, on); }

static uint8_t GR_HOT(irqack)(void *x)
{
    (void)x;
    c.r52 &= 0x1f;
    irqline(0);
    c.us = 0x80; /* cost() is told */
    return 0xff;
}

static void GR_HOT(newline)(void)
{ /* the beam flies back */
    c.col = 0;
    c.line++;
    if (c.line > 370)
        c.line = 0; /* no VSYNC: the picture rolls */
    if (c.line == win_y)
        frame_end = 1;
    const unsigned y = c.line - win_y;
    fb = drawing && y < (unsigned)win_h ? host.line(y) : 0;
}

static void GR_HOT(newframe)(void)
{
    c.vcc = c.vlc = c.inadj = 0;
    c.next = c.base = c.reg[12] << 8 | c.reg[13];
    c.vdisp = 1;
}

/* a new row of characters: what R6 and R7 say of it */
static void GR_HOT(rowtests)(void)
{
    if (c.vcc == c.reg[6])
        c.vdisp = 0;
    if (c.vcc == c.reg[7] && !c.vsync)
    {
        c.vsync = 1;
        c.vsc = 0;
        c.vsyncdelay = 2;
        if (c.line > 200)
            c.line = 0;
    }
}

static void GR_HOT(lineend)(void)
{
    c.hcc = 0;
    c.hdisp = 1;
    if (c.vsync)
    {
        c.vsc++;
        const int w = c.reg[3] >> 4;
        if (c.vsc == (w ? w : 16))
            c.vsync = 0;
    }
    if (c.inadj)
    {
        c.vlc = (c.vlc + 1) & 31;
        if (++c.vac >= c.reg[5])
        {
            newframe();
            rowtests();
        }
        else
            c.base = c.vlc ? c.base : c.next;
        return;
    }
    if (c.vlc == c.reg[9])
    {
        c.vlc = 0;
        c.base = c.next;
        if (c.vcc == c.reg[4])
        {
            if (c.reg[5])
            {
                c.inadj = 1;
                c.vac = 0;
                c.vcc = (c.vcc + 1) & 127;
            }
            else
                newframe();
        }
        else
            c.vcc = (c.vcc + 1) & 127;
        rowtests();
    }
    else
        c.vlc = (c.vlc + 1) & 31;
}

static void GR_HOT(hsyncend)(void)
{
    if (++c.r52 == 52)
    {
        c.r52 = 0;
        irqline(1);
    }
    if (c.vsyncdelay && --c.vsyncdelay == 0)
    {
        if (c.r52 >= 32)
            irqline(1);
        c.r52 = 0;
    }
}

/* n us of the CRTC, the gate array and the beam */
static void GR_HOT(crtc)(int n)
{
    while (n-- > 0)
    {
        c.now++;
        const unsigned x = c.col - win_x;
        if (fb && x < (unsigned)win_w)
        {
            uint16_t *d = fb + x * 8;
            if (c.hdisp && c.vdisp)
            {
                const uint32_t ma = c.base + c.hcc;
                const uint8_t *p = ram + ((ma & 0x3000) << 2 | (c.vlc & 7) << 11 | (ma & 0x3ff) << 1);
                const uint32_t *t = dec[c.mode];
                uint32_t v = t[p[0]];
                d[0] = colour[v & 31];
                d[1] = colour[v >> 8 & 31];
                d[2] = colour[v >> 16 & 31];
                d[3] = colour[v >> 24];
                v = t[p[1]];
                d[4] = colour[v & 31];
                d[5] = colour[v >> 8 & 31];
                d[6] = colour[v >> 16 & 31];
                d[7] = colour[v >> 24];
            }
            else
            {
                const uint16_t b = colour[16];
                d[0] = d[1] = d[2] = d[3] = d[4] = d[5] = d[6] = d[7] = b;
            }
        }
        if (++c.col >= 72)
            newline(); /* no HSYNC */
        if (c.hsync)
        {
            if (++c.hsc == (c.reg[3] & 15))
            {
                c.hsync = 0;
                hsyncend();
            }
        }
        if (c.hcc == c.reg[0])
            lineend();
        else
            c.hcc++;
        if (c.hcc == c.reg[1])
        {
            c.hdisp = 0;
            if (c.vdisp)
            { /* where the picture is */
                const int r = c.col, l = r - c.reg[1];
                if (c.line < pic_top)
                    pic_top = c.line;
                if (c.line > pic_bottom)
                    pic_bottom = c.line;
                if (l < pic_left)
                    pic_left = l;
                if (r > pic_right)
                    pic_right = r;
            }
            if (c.vlc == c.reg[9])
                c.next = c.base + c.reg[1];
        }
        if (c.hcc == c.reg[2] && !c.hsync && c.reg[3] & 15)
        {
            c.hsync = 1;
            c.hsc = 0;
            c.mode = c.newmode;
            if (c.col > 40)
                newline();
        }
    }
}

/* ------------------------------------------------------------ keys, PPI, IO */
static uint8_t GR_HOT(keys)(void)
{
    const int r = c.pc & 15;
    uint8_t v = keyrow[r] | typerow[r] | padkeys[r];
    if (r == 9)
        v |= padrow9;
    if (r == 6)
        v |= padrow6;
    return ~v;
}

static void GR_HOT(psg)(void)
{ /* BDIR and BC1 changed, or the bus did */
    switch (c.pc >> 6)
    {
    case 3:
        c.ay.sel = c.pa & 15;
        break;
    case 2:
        sound();
        ay_write(&c.ay, c.ay.sel, c.pa);
        break;
    }
}

/* the chips are asked `at` us into the instruction */
static void GR_HOT(catchup)(uint32_t at)
{
    const uint32_t done = c.us & 0x7f;
    if (at > done)
    {
        c.us += at - done;
        crtc(at - done);
    }
}
#define IOAT (c.cpu.prvpc.w + 2 == c.cpu.pc.w && ED() ? 3 : 2)
static inline __attribute__((always_inline)) int ED(void) { return c.cpu.rd_page[c.cpu.prvpc.b.h][c.cpu.prvpc.b.l] == 0xed; }

static uint8_t GR_HOT(in)(z80_t *z, uint16_t port)
{
    uint8_t v = 0xff;
    (void)z;
    catchup(IOAT);
    if (!(port & 0x4000))
    {
        if ((port & 0x300) == 0x300)
            v = c.sel >= 12 && c.sel < 18 ? c.reg[c.sel] : 0;
    }
    if (!(port & 0x0800))
        switch (port >> 8 & 3)
        {
        case 0:
            v = c.pa;
            if (c.pctl & 0x10)
                v = (c.pc >> 6) == 1 ? c.ay.sel == 14 ? keys() : c.ay.reg[c.ay.sel & 15] : 0xff;
            break;
        case 1:
            v = 0x5e | c.vsync; /* Amstrad, 50 Hz, no printer */
            break;
        case 2:
            v = c.pc;
            break;
        }
    if (!(port & 0x0480) && port & 0x100)
        v = port & 1 ? fdc_read(&fdc, c.now) : fdc_status(&fdc, c.now);
    return v;
}

static void GR_HOT(out)(z80_t *z, uint16_t port, uint8_t v)
{
    (void)z;
    catchup(IOAT);
    if ((port & 0xc000) == 0x4000)
        switch (v >> 6)
        {
        case 0:
            c.pen = v & 16 ? 16 : v & 15;
            break;
        case 1:
            c.ink[c.pen] = v & 31;
            ink(c.pen);
            break;
        case 2:
            c.newmode = v & 3;
            if (v & 16)
            {
                c.r52 = 0;
                irqline(0);
            }
            if ((c.romcfg ^ v) & 12)
            {
                c.romcfg = v;
                map();
            }
            break;
        case 3:
            if (c.ramcfg != v)
            {
                c.ramcfg = v;
                map();
            }
            break;
        }
    if (!(port & 0x4000))
        switch (port >> 8 & 3)
        {
        case 0:
            c.sel = v & 31;
            break;
        case 1:
        {
            static const uint8_t mask[16] = {255, 255, 255, 255, 127, 31, 127, 127, 243, 31, 127, 31, 63, 255, 63, 255};
            if (c.sel < 16)
            {
                c.reg[c.sel] = v & mask[c.sel];
                if (c.sel == 7 && !c.vsync && !c.vlc)
                    rowtests();
                else if (c.sel == 6 && c.vcc == c.reg[6] && !c.vlc)
                    c.vdisp = 0;
            }
            break;
        }
        }
    if (!(port & 0x2000) && c.romsel != v)
    {
        c.romsel = v;
        if (!(c.romcfg & 8))
            map();
    }
    if (!(port & 0x0800))
        switch (port >> 8 & 3)
        {
        case 0:
            c.pa = v;
            psg();
            break;
        case 2:
            c.pc = v;
            psg();
            break;
        case 3:
            if (v & 0x80)
            {
                c.pctl = v;
                c.pa = c.pc = 0;
            }
            else
            {
                const uint8_t b = 1 << (v >> 1 & 7);
                c.pc = v & 1 ? c.pc | b : c.pc & ~b;
                psg();
            }
            break;
        }
    if (!(port & 0x0480))
    {
        if (port & 0x100)
        {
            if (port & 1)
                fdc_write(&fdc, c.now, v);
        }
        else
            fdc.motor = v & 1;
    }
}

static uint8_t nord(z80_t *z, uint16_t a) { (void)z; (void)a; return 0xff; }
static void nowr(z80_t *z, uint16_t a, uint8_t v) { (void)z; (void)a; (void)v; }

/* --------------------------------------------------------------- the clock */
/* The us an instruction takes: its T states in fours, and one more for those
 * whose memory cycles fall badly. 1: always, 2: only when it took 11 T (RET cc
 * taken), 3: 8 T (DJNZ not taken) */
static uint8_t more[256], moreed[256];
static void costs(void)
{
    static const uint8_t one[] = {0xc5, 0xd5, 0xe5, 0xf5, 0xc7, 0xcf, 0xd7, 0xdf, 0xe7, 0xef, 0xf7, 0xff, 0xe3, 0x22, 0x2a};
    static const uint8_t oneed[] = {0x43, 0x4b, 0x53, 0x5b, 0x63, 0x6b, 0x73, 0x7b, 0xa0, 0xa8, 0xa2, 0xa3, 0xaa, 0xab};
    for (unsigned i = 0; i < sizeof(one); i++)
        more[one[i]] = 1;
    for (int i = 0xc0; i < 0x100; i += 8)
        more[i] = 2;
    more[0x10] = 3;
    for (unsigned i = 0; i < sizeof(oneed); i++)
        moreed[oneed[i]] = 1;
    for (int i = 0x40; i < 0x80; i += 8)
        moreed[i] = moreed[i + 1] = 1;
    moreed[0xb0] = moreed[0xb8] = moreed[0xb2] = moreed[0xb3] = moreed[0xba] = moreed[0xbb] = 4; /* the last round, 16 T */
}

static void GR_HOT(run)(int limit)
{
    z80_t *z = &c.cpu;
    const uint32_t t0 = c.now;
    frame_end = 0;
    while (!frame_end && (int)(c.now - t0) < limit)
    {
        c.us = 0;
        z->icount = 0;
        z80_run(z, 1);
        int t = 1 - z->icount;
        const uint16_t pc = z->prvpc.w;
        uint8_t op = z->rd_page[pc >> 8][pc & 255];
        int us = 0;
        if (c.us & 0x80)
        { /* an interrupt came first */
            t -= z->im == 2 ? 19 : 13;
            us = z->im == 2 ? 7 : 5;
        }
        if (z->halt)
            us += t >> 2;
        else
        {
            int e = more[op];
            if (op >= 0xcb && (op == 0xed || op == 0xdd || op == 0xfd))
            {
                const uint16_t p1 = pc + 1;
                const uint8_t o2 = z->rd_page[p1 >> 8][p1 & 255];
                if (op == 0xed)
                    e = moreed[o2];
                else
                    e = o2 == 0xcb || o2 == 0x36 ? 1 : more[o2];
            }
            us += (t + 3) >> 2;
            if (e && (e == 1 || (e == 2 && t == 11) || (e == 3 && t == 8) || (e == 4 && t == 16)))
                us++;
        }
        us -= c.us & 0x7f;
        crtc(us);
    }
}

/* Moves the window to the picture, once it has stayed the same for a while */
static void window(void)
{
    static int same, was[4];
    const int now[4] = {pic_top, pic_bottom, pic_left, pic_right};
    if (memcmp(was, now, sizeof(now)))
        same = 0;
    else
        same++;
    memcpy(was, now, sizeof(now));
    const int h = pic_bottom - pic_top + 1, w = pic_right - pic_left;
    if (same == 8 && h > 32 && w > 8 &&
        (pic_top < win_y || pic_bottom >= win_y + win_h || pic_left < win_x || pic_right > win_x + win_w))
    {
        win_w = h > 240 && w <= 35 ? 35 : 40;
        win_h = win_w == 35 ? 272 : 240;
        win_x = win_w == 40 && pic_left >= 18 && pic_right <= 58 ? 18 : pic_left + (w - win_w) / 2;
        win_y = pic_top >= 52 && pic_bottom < 52 + win_h ? 52 : pic_top + (h - win_h) / 2;
        if (win_x < 0)
            win_x = 0;
        if (win_y < 0)
            win_y = 0;
    }
    pic_top = pic_left = 9999;
    pic_bottom = pic_right = -1;
}

void hc_canvas(int *w, int *h)
{
    *w = win_w * 8;
    *h = win_h;
}

/* ------------------------------------------------------- typing by itself */
static char typing[40];
static int typepos = -1, typewait;

/* key and shift for a character: row << 4 | bit, + 0x100 shift; -1 none */
static int keyfor(char ch)
{
    static const char plain[] = "\xff\xff\xff\xff\xff\xff\xff\xff" "\xff\xff\xff\xff\xff\xff\xff\xff" "\xff[\r]\xff\xff\\\xff" "^-@p;:/."
                                "09oilkm," "87uyhjn " "65rtgfbv" "43ewsdcx" "12\xffq\xff" "a\xffz";
    static const char shifted[] = "!\"#$%&'()_=~|+*?><{";
    static const char base[] = "1234567890-^@;:/.,[";
    int sh = 0;
    if (ch >= 'A' && ch <= 'Z')
        ch += 32;
    const char *q = strchr(shifted, ch);
    if (q && ch)
        ch = base[q - shifted], sh = 0x100;
    for (int i = 0; i < 72; i++)
        if (plain[i] == ch)
            return (i / 8 << 4 | i % 8) | sh;
    return -1;
}

static void type(const char *s)
{
    snprintf(typing, sizeof(typing), "%s", s);
    typepos = 0;
    typewait = 0;
}

static void typestep(void)
{
    memset(typerow, 0, sizeof(typerow));
    if (typepos < 0)
        return;
    if (!typing[typepos])
    {
        typepos = -1;
        return;
    }
    const int k = keyfor(typing[typepos]);
    if (typewait < 3 && k >= 0)
    {
        if (k & 0x100)
            typerow[2] |= 0x20;
        if (typewait || !(k & 0x100))
            typerow[k >> 4 & 15] |= 1 << (k & 7);
    }
    if (++typewait >= 6 || k < 0)
    {
        typewait = 0;
        typepos++;
    }
}

int hc_typing(void) { return typepos >= 0; }

/* The program of the disc: what its catalogue shows, a loader first */
static void autostart(char *cmd, size_t n)
{
    int first = fdc_first(&fdc, 0), cyl = 0;
    cmd[0] = 0;
    if (first < 0)
        return;
    const int sys = (first & 0xc0) == 0x40;
    if (sys)
        cyl = 2;
    else if ((first & 0xc0) == 0 && first == 1)
        cyl = 1; /* IBM format */
    char best[16] = "";
    int bestscore = -1000;
    for (int s = 0; s < 4; s++)
    {
        uint32_t len;
        const uint8_t *d = fdc_sector(&fdc, cyl, 0, (first & 0xc0) + 1 + s, &len);
        if (!d || len < 512)
            continue;
        for (int e = 0; e < 16; e++, d += 32)
        {
            char name[9], ext[4], full[16];
            int ok = 1, nl = 0;
            if (d[0] > 15 || d[12] & 0x1f)
                continue; /* deleted, or a later extent */
            for (int i = 0; i < 11; i++)
            {
                const int ch = d[1 + i] & 0x7f;
                if (ch < 32 || ch == 127)
                    ok = 0;
                if (i < 8)
                {
                    name[i] = ch;
                    if (ch != ' ')
                        nl = i + 1;
                }
                else
                    ext[i - 8] = ch;
            }
            name[nl] = ext[3] = 0;
            if (!ok || !nl)
                continue;
            for (int i = 0; i < nl; i++)
                if (keyfor(name[i]) < 0)
                    ok = 0;
            if (!ok)
                continue;
            int score = 0;
            if (!strcmp(ext, "BAS"))
                score = 40;
            else if (!strcmp(ext, "   "))
                score = 30;
            else if (!strcmp(ext, "BIN"))
                score = 20;
            else
                score = -20;
            if (d[10] & 0x80)
                score -= 15; /* hidden */
            if (d[0])
                score -= 25;
            if (!strcmp(name, "DISC") || !strcmp(name, "DISK"))
                score += 60;
            else if (!strncmp(name, "DIS", 3) || !strcmp(name, "RUN") || !strcmp(name, "MENU") || !strcmp(name, "LOADER"))
                score += 12;
            if (name[0] == '-' || name[0] == '!')
                score += 5;
            score -= s * 16 + e > 0 ? 1 : 0;
            if (score > bestscore)
            {
                bestscore = score;
                if (!strcmp(ext, "   "))
                    snprintf(full, sizeof(full), "%s", name);
                else if (!strcmp(ext, "BAS") || !strcmp(ext, "BIN"))
                    snprintf(full, sizeof(full), "%s", name);
                else
                {
                    char e2[4];
                    snprintf(e2, sizeof(e2), "%s", ext);
                    for (int i = 2; i >= 0 && e2[i] == ' '; i--)
                        e2[i] = 0;
                    snprintf(full, sizeof(full), "%s.%s", name, e2);
                }
                strcpy(best, full);
            }
        }
    }
    /* a system disc without anything to run, or one that is no AMSDOS disc */
    if (bestscore > -1000 && !(sys && bestscore < 10))
        snprintf(cmd, n, "run\"%s\r", best);
    else if (sys || fdc_sector(&fdc, 0, 0, 0x41, &(uint32_t){0}))
        snprintf(cmd, n, "|cpm\r");
    else if (bestscore > -1000)
        snprintf(cmd, n, "run\"%s\r", best);
    else
        snprintf(cmd, n, "cat\r");
}

/* ---------------------------------------------------------------- machine */
void hc_init(const hc_host_t *h)
{
    host = *h;
    costs();
    for (int i = 0; i < 256; i++)
    {
        const int p0 = (i >> 7 & 1) | (i >> 3 & 1) << 1 | (i >> 5 & 1) << 2 | (i >> 1 & 1) << 3;
        const int p1 = (i >> 6 & 1) | (i >> 2 & 1) << 1 | (i >> 4 & 1) << 2 | (i & 1) << 3;
        dec[0][i] = p0 | p0 << 8 | p1 << 16 | (uint32_t)p1 << 24;
        dec[3][i] = dec[0][i] & 0x03030303;
        uint32_t a = 0, b = 0;
        for (int k = 0; k < 4; k++)
        {
            a |= (uint32_t)((i >> (7 - k) & 1) | (i >> (3 - k) & 1) << 1) << (8 * k);
            const int two = i >> (6 - 2 * k) & 3;
            b |= (uint32_t)(two == 0 ? 0 : two == 3 ? 1 : 17) << (8 * k);
        }
        dec[1][i] = a;
        dec[2][i] = b;
    }
    for (int i = 0; i < hc_noptions; i++)
        hc_optval[i] = hc_options[i].def;
}

void hc_reset(void)
{
    memset(&c, 0, sizeof(c));
    z80_init(&c.cpu);
    z80_reset(&c.cpu);
    c.cpu.read = nord;
    c.cpu.write = nowr;
    c.cpu.in = in;
    c.cpu.out = out;
    c.cpu.irq_ack = irqack;
    ay_reset(&c.ay);
    fdc_reset(&fdc);
    memset(ram, 0, sizeof(ram));
    memset(typerow, 0, sizeof(typerow));
    typepos = -1;
    static const uint8_t r[] = {63, 40, 46, 0x8e, 38, 0, 25, 30, 0, 7};
    memcpy(c.reg, r, sizeof(r));
    for (int i = 0; i < 17; i++)
        c.ink[i] = 20;
    colours();
    for (int i = 0; i < 17; i++)
        ink(i);
    c.pctl = 0x9b;
    sampleleft = 3;
    acc[0] = acc[1] = acc[2] = accn = 0;
    map();
}

static void boot(void)
{
    hc_reset();
    drawing = 0;
    fb = 0;
    audio = 0;
    char cmd[40];
    if (fdc.img && hc_optval[O_AUTO])
    {
        autostart(cmd, sizeof(cmd));
        printf("Disc: %s\n", cmd);
        for (int i = 0; i < 70; i++)
            run(US_PER_FRAME * 2);
        type(cmd);
        while (typepos >= 0)
        {
            typestep();
            run(US_PER_FRAME * 2);
        }
    }
}

/* .SNA, versions 1 to 3 */
static const char *snapshot(const uint8_t *d, uint32_t n)
{
    if (n < 0x100 || memcmp(d, "MV - SNA", 8))
        return "Not a CPC snapshot";
    hc_reset();
    z80_t *z = &c.cpu;
    uint32_t size = (d[0x6b] | d[0x6c] << 8) * 1024u;
    if (size)
        memcpy(ram, d + 0x100, size < sizeof(ram) ? size < n - 0x100 ? size : n - 0x100 : sizeof(ram));
    else
        for (uint32_t p = 0x100; p + 8 <= n;)
        { /* version 3: compressed chunks */
            const uint32_t len = d[p + 4] | d[p + 5] << 8 | d[p + 6] << 16 | (uint32_t)d[p + 7] << 24;
            if (!memcmp(d + p, "MEM", 3) && d[p + 3] < '2')
            {
                uint8_t *o = ram + (d[p + 3] - '0') * 0x10000, *oe = o + 0x10000;
                const uint8_t *s = d + p + 8, *e = s + len;
                if (e > d + n)
                    break;
                if (len == 0x10000)
                    memcpy(o, s, len);
                else
                    while (s < e && o < oe)
                    {
                        if (*s != 0xe5)
                            *o++ = *s++;
                        else if (s[1] == 0)
                            *o++ = 0xe5, s += 2;
                        else
                        {
                            for (int k = s[1]; k && o < oe; k--)
                                *o++ = s[2];
                            s += 3;
                        }
                    }
            }
            p += 8 + len;
        }
#define W(o) (d[o] | d[(o) + 1] << 8)
    z80_t t = *z;
    /* AF through a POP, so that the core unpacks the flags */
    z->bc.w = W(0x13), z->de.w = W(0x15), z->hl.w = W(0x17);
    z->ix.w = W(0x1d), z->iy.w = W(0x1f);
    z->af2.w = W(0x26), z->bc2.w = W(0x28), z->de2.w = W(0x2a), z->hl2.w = W(0x2c);
    (void)t;
    static uint8_t tiny[256];
    tiny[0] = 0xf1; /* POP AF at 0000, the stack at 0010 */
    tiny[0x10] = d[0x11], tiny[0x11] = d[0x12];
    const uint8_t *keep = z->rd_page[0];
    z->rd_page[0] = tiny;
    z->pc.w = 0;
    z->sp.w = 0x10;
    z->icount = 0;
    z80_run(z, 1);
    z->rd_page[0] = keep;
    z->icount = 0;
    z->r = d[0x19], z->r2 = d[0x19] & 0x80, z->i = d[0x1a];
    z->iff1 = d[0x1b] & 1, z->iff2 = d[0x1c] & 1;
    z->sp.w = W(0x21), z->pc.w = W(0x23), z->im = d[0x25] & 3;
    c.pen = d[0x2e] & 31;
    if (c.pen > 16)
        c.pen = 16;
    for (int i = 0; i < 17; i++)
    {
        c.ink[i] = d[0x2f + i] & 31;
        ink(i);
    }
    c.romcfg = d[0x40];
    c.mode = c.newmode = d[0x40] & 3;
    c.ramcfg = d[0x41];
    c.sel = d[0x42] & 31;
    memcpy(c.reg, d + 0x43, 18);
    c.romsel = d[0x55];
    c.pa = d[0x56], c.pc = d[0x58], c.pctl = d[0x59] | 0x80;
    for (int i = 0; i < 16; i++)
        ay_write(&c.ay, i, d[0x5b + i]);
    c.ay.sel = d[0x5a] & 15;
    c.next = c.base = c.reg[12] << 8 | c.reg[13];
    map();
    return 0;
#undef W
}

static uint8_t *file;
static uint32_t filesize;
static int issna;

const char *hc_start(const char *path, uint8_t *data, uint32_t size)
{
    if (!rom_block)
    {
        uint32_t n = 0;
        static const char *const os[] = {"/BIOS/CPC/cpc6128.rom", "/BIOS/cpc6128.rom", "/BIOS/CPC/6128.rom"};
        static const char *const dos[] = {"/BIOS/CPC/cpcados.rom", "/BIOS/cpcados.rom", "/BIOS/CPC/amsdos.rom"};
        for (unsigned i = 0; i < 3 && !rom_block; i++)
        {
            rom_block = host.load(os[i], &n);
            if (rom_block && n < 0x8000)
            {
                host.free(rom_block);
                rom_block = 0;
            }
        }
        for (unsigned i = 0; i < 3 && !rom_dosblock; i++)
        {
            rom_dosblock = host.load(dos[i], &n);
            if (rom_dosblock && n < 0x4000)
            {
                host.free(rom_dosblock);
                rom_dosblock = 0;
            }
        }
        if (!rom_block)
            return "No /BIOS/CPC/cpc6128.rom";
        rom_os = rom_block;
        rom_basic = rom_block + 0x4000;
        rom_dos = rom_dosblock;
        memcpy(romcopy, rom_os, 0x4000);
    }
    file = data;
    filesize = size;
    issna = size > 8 && !memcmp(data, "MV - SNA", 8);
    fdc_insert(&fdc, 0, 0);
    win_x = 18, win_y = 52, win_w = 40, win_h = 240;
    if (issna)
        return snapshot(data, size);
    if (!rom_dos)
        return "No /BIOS/CPC/cpcados.rom";
    if (!fdc_insert(&fdc, data, size))
        return "Not a DSK disc";
    (void)path;
    boot();
    return 0;
}

void hc_stop(void) { fdc_insert(&fdc, 0, 0); }
int hc_fps(void) { return 50; }

const char *hc_insert(uint8_t *data, uint32_t size) { return fdc_insert(&fdc, data, size) ? 0 : "Not a DSK disc"; }
int hc_disk_dirty(void) { return fdc.dirty; }
void hc_disk_clean(void) { fdc.dirty = 0; }
const uint8_t *hc_disk(uint32_t *size)
{
    *size = fdc.size;
    return fdc.img;
}
int hc_disk_led(void) { return fdc.led; }

int hc_frame(int draw, int16_t *a)
{
    static int mon = -1;
    if (mon != hc_optval[O_MON])
    {
        mon = hc_optval[O_MON];
        colours();
        for (int i = 0; i < 17; i++)
            ink(i);
    }
    if (typepos >= 0)
        typestep();
    if (fdc.led)
        fdc.led--;
    audio = a;
    nsamples = 0;
    drawing = draw;
    fb = draw && c.line == win_y ? host.line(0) : 0;
    const uint32_t t0 = c.now;
    run(US_PER_FRAME * 3 / 2);
    /* 882 samples whatever the picture's length: it is shown for 1/50 s */
    framesteps = framesteps ? (c.now - t0) >> 3 : US_PER_FRAME / 8;
    if (framesteps < 2000 || framesteps > 3000)
        framesteps = US_PER_FRAME / 8;
    window();
    sound();
    audio = 0;
#ifdef TRACE
    printf("pc %04x halt %d iff %d r1 %d r6 %d r7 %d r4 %d line %d\n", c.cpu.pc.w, c.cpu.halt, c.cpu.iff1, c.reg[1], c.reg[6], c.reg[7], c.reg[4], c.line);
#endif
    return nsamples;
}

uint8_t *hc_battery(uint32_t *size)
{
    (void)size;
    return 0;
}

void hc_keys(const uint8_t rows[16]) { memcpy(keyrow, rows, 16); }

void hc_pads(uint32_t p1, uint32_t p2)
{
    /* up, down, left, right, A, B */
    static const uint8_t keysof[2][6] = {{0x00, 0x02, 0x10, 0x01, 0x57, 0x22}, {0x83, 0x85, 0x42, 0x33, 0x57, 0x22}};
    memset(padkeys, 0, sizeof(padkeys));
    padrow9 = padrow6 = 0;
    if (hc_optval[O_JOY])
    {
        for (int i = 0; i < 6; i++)
            if (p1 >> i & 1)
                padkeys[keysof[hc_optval[O_JOY] - 1][i] >> 4] |= 1 << (keysof[hc_optval[O_JOY] - 1][i] & 7);
    }
    else
        padrow9 = p1 & 0x3f;
    padrow6 = p2 & 0x3f;
}

int hc_state(hc_state_fn fn, void *ctx, int loading)
{
    z80_t keep = c.cpu;
    int ok = fn(ctx, &c, sizeof(c)) && fn(ctx, ram, sizeof(ram));
    if (loading)
    {
        c.cpu.read = keep.read, c.cpu.write = keep.write, c.cpu.in = keep.in, c.cpu.out = keep.out;
        c.cpu.irq_ack = keep.irq_ack, c.cpu.irq_ack_ctx = keep.irq_ack_ctx, c.cpu.reti = keep.reti;
        c.cpu.user = keep.user, c.cpu.op_page = keep.op_page;
        for (int i = 0; i < 17; i++)
            ink(i);
        map();
        const uint8_t m = fdc.motor;
        fdc_reset(&fdc);
        fdc.motor = m;
    }
    return ok;
}

/* ------------------------------------------------------------------ keys */
enum { K_ESC, K_1, K_2, K_3, K_4, K_5, K_6, K_7, K_8, K_9, K_0, K_MIN, K_HAT, K_CLR, K_DEL,
       K_TAB, K_Q, K_W, K_E, K_R, K_T, K_Y, K_U, K_I, K_O, K_P, K_AT, K_LB, K_RET,
       K_CAPS, K_A, K_S, K_D, K_F, K_G, K_H, K_J, K_K, K_L, K_COL, K_SEM, K_RB,
       K_SHIFT, K_Z, K_X, K_C, K_V, K_B, K_N, K_M, K_COM, K_DOT, K_SLA, K_BSL,
       K_CTRL, K_COPY, K_SPC, K_ENT, K_UP, K_DOWN, K_LEFT, K_RIGHT,
       K_F0, K_F1, K_F2, K_F3, K_F4, K_F5, K_F6, K_F7, K_F8, K_F9, K_COUNT };
const hc_key_t hc_keylist[] = {
    {"Esc", 8, 2, 0x29}, {"1", 8, 0, 0x1e}, {"2", 8, 1, 0x1f}, {"3", 7, 1, 0x20}, {"4", 7, 0, 0x21}, {"5", 6, 1, 0x22},
    {"6", 6, 0, 0x23}, {"7", 5, 1, 0x24}, {"8", 5, 0, 0x25}, {"9", 4, 1, 0x26}, {"0", 4, 0, 0x27}, {"-", 3, 1, 0x2d},
    {"^", 3, 0, 0x2e}, {"Clr", 2, 0, 0x4c}, {"Del", 9, 7, 0x2a},
    {"Tab", 8, 4, 0x2b}, {"Q", 8, 3, 0x14}, {"W", 7, 3, 0x1a}, {"E", 7, 2, 0x08}, {"R", 6, 2, 0x15}, {"T", 6, 3, 0x17},
    {"Y", 5, 3, 0x1c}, {"U", 5, 2, 0x18}, {"I", 4, 3, 0x0c}, {"O", 4, 2, 0x12}, {"P", 3, 3, 0x13}, {"@", 3, 2, 0x2f},
    {"[", 2, 1, 0x30}, {"Return", 2, 2, 0x28},
    {"Caps", 8, 6, 0x39}, {"A", 8, 5, 0x04}, {"S", 7, 4, 0x16}, {"D", 7, 5, 0x07}, {"F", 6, 5, 0x09}, {"G", 6, 4, 0x0a},
    {"H", 5, 4, 0x0b}, {"J", 5, 5, 0x0d}, {"K", 4, 5, 0x0e}, {"L", 4, 4, 0x0f}, {":", 3, 5, 0x33}, {";", 3, 4, 0x34},
    {"]", 2, 3, 0x31},
    {"Shift", 2, 5, 0}, {"Z", 8, 7, 0x1d}, {"X", 7, 7, 0x1b}, {"C", 7, 6, 0x06}, {"V", 6, 7, 0x19}, {"B", 6, 6, 0x05},
    {"N", 5, 6, 0x11}, {"M", 4, 6, 0x10}, {",", 4, 7, 0x36}, {".", 3, 7, 0x37}, {"/", 3, 6, 0x38}, {"\\", 2, 6, 0x35},
    {"Ctrl", 2, 7, 0}, {"Copy", 1, 1, 0x4d}, {"Space", 5, 7, 0x2c}, {"Enter", 0, 6, 0x58},
    {"Up", 0, 0, 0x52}, {"Down", 0, 2, 0x51}, {"Left", 1, 0, 0x50}, {"Right", 0, 1, 0x4f},
    {"F0", 1, 7, 0x43}, {"F1", 1, 5, 0x3a}, {"F2", 1, 6, 0x3b}, {"F3", 0, 5, 0x3c}, {"F4", 2, 4, 0x3d}, {"F5", 1, 4, 0x3e},
    {"F6", 0, 4, 0x3f}, {"F7", 1, 2, 0x40}, {"F8", 1, 3, 0x41}, {"F9", 0, 3, 0x42},
};
const int hc_nkeys = K_COUNT;
const uint8_t hc_hid_shift = 0x25, hc_hid_ctrl = 0x27, hc_hid_graph = 0x11;
const uint8_t hc_osk_shift = K_SHIFT;
const uint8_t hc_osk[] = {
    K_F0, K_F1, K_F2, K_F3, K_F4, K_F5, K_F6, K_F7, K_F8, K_F9, K_COPY, 0xff,
    K_ESC, K_1, K_2, K_3, K_4, K_5, K_6, K_7, K_8, K_9, K_0, K_MIN, K_HAT, K_DEL, 0xff,
    K_TAB, K_Q, K_W, K_E, K_R, K_T, K_Y, K_U, K_I, K_O, K_P, K_AT, K_LB, K_RET, 0xff,
    K_A, K_S, K_D, K_F, K_G, K_H, K_J, K_K, K_L, K_COL, K_SEM, K_RB, K_ENT, 0xff,
    K_SHIFT, K_Z, K_X, K_C, K_V, K_B, K_N, K_M, K_COM, K_DOT, K_SLA, K_BSL, 0xff,
    K_CTRL, K_SPC, K_UP, K_DOWN, K_LEFT, K_RIGHT, 0xff, 0xfe};
