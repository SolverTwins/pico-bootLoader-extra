/*
 * MSX, MSX2 and MSX2+: Z80A at 3.58 MHz with a wait state in each opcode
 * fetch, TMS9918A / V9938 / V9958 (vdp.c), AY-3-8910, SCC, the clock chip, 512 KB
 * of mapped RAM and a disc drive, whose ROM is asked through its entry points.
 *
 * Slots: 0 the BIOS, 1 the cartridge, 2 the FM-PAC; 3-0 the MSX2's sub ROM,
 * 3-1 the disc ROM, 3-2 the RAM. An MSX1 has the RAM in 3 and the disc in 2.
 */
#include <stdio.h>
#include <string.h>
#include <strings.h>
#include "../core/ay.h"
#include "../core/gr_port.h"
#include "../core/machine.h"
#include "../core/z80.h"
#include "opll.h"
#include "vdp.h"

const char hc_name[] = "pico-MSX";
const char hc_extensions[] = ".rom .mx1 .mx2 .dsk";

enum { M_PLAIN, M_KONAMI, M_SCC, M_ASCII8, M_ASCII16, M_ASCII8S, M_ASCII16S, M_RTYPE, M_GM2, M_BLAIM, M_SYNTH, M_MAJU, M_SLR, M_GEN8, M_SOUND, M_COUNT };
#include "romdb.h"

#define LINE_T 228
#define HBL_T 60 /* from the end of a line's picture to the start of the next one's */

typedef struct
{
    z80_t cpu;
    ay_t ay;
    uint8_t slots, sub;      /* A8 and FFFF of slot 3 */
    uint8_t seg[4];          /* the RAM mapper */
    uint8_t kbrow, ppic;
    uint8_t rtcreg, rtcmode, rtc[4][13];
    /* cartridge */
    uint8_t bank[8];         /* in 8K pages of 4000-BFFF: [0..3]; as written */
    uint8_t sramon;          /* bit per 8K page of 4000-BFFF: the SRAM is there */
    uint8_t sccmode, sccen; /* BFFE of the Sound Cartridge */
    uint8_t fmbank, pacon, pacmark[2]; /* the FM-PAC's */
    /* SCC */
    int8_t wave[5][32];
    uint16_t sper[5];
    uint8_t svol[5], sen;
    uint32_t sph[5];
    int32_t dac;
    /* time, in T states */
    uint32_t now, end;       /* `end` of the stretch being run */
    uint32_t aydone;
    int row;                 /* of the frame */
    uint8_t hr;
} msx_t;

static msx_t c;
#define FASTSEGS 2 /* what the programs run in: 8000-FFFF */
static uint8_t ram[FASTSEGS * 0x4000] __attribute__((aligned(4)));
static uint8_t *ramx; /* the others, in PSRAM */
#define SEGS 32
static uint8_t sram[0x2000];
static hc_host_t host;
static const uint8_t *cart;
static uint32_t cartsize;
static int mapper, cartpage; /* first 16K page of a plain cartridge */
static uint8_t *bios[3], *sub[3], *diskrom, *fmpac;
static uint8_t blank[256];
static int machine; /* 0 MSX1, 1 MSX2, 2 MSX2+ */
static uint8_t keyrow[16], padkeys[16], joy[2];
static uint8_t *disk;
static uint32_t disksize;
static uint8_t diskdirty, diskled, diskchanged;
static int opllused;
static uint8_t oplladdr;
static uint32_t fmpacsize;
static uint8_t *scram; /* the 128 KB of the Sound Cartridge, with a disc */
static uint8_t *pac; /* the FM-PAC's 8 KB with a battery */

/* sound of the frame */
static int16_t *audio;
static int nsamples, sampleleft;
static int32_t acc[3];
static int accn;
static uint32_t ratefrac, rateden = 44100;

int hc_optval[8];
static const char *const mach_names[] = {"Auto", "MSX1", "MSX2", "MSX2+"};
static const char *const hz_names[] = {"60 Hz", "Game's"};
static const char *const joy_names[] = {"Joystick", "Cursors+Space", "Both"};
static const char *const map_names[] = {"Auto", "Plain", "Konami", "Konami SCC", "ASCII 8K", "ASCII 16K", "ASCII 8K+SRAM", "ASCII 16K+SRAM", "R-Type"};
static const char *const fm_names[] = {"Off", "On"};
enum { O_MACH, O_JOY, O_HZ, O_MAP, O_FM };
const hc_option_t hc_options[] = {
    {"Machine", "Auto: MSX2, MSX1 in a folder MSX1", 4, mach_names, 0, 1},
    {"Pad plays as", "What the d-pad and A, B are", 3, joy_names, 2, 0},
    {"Speed", "European games ask for 50 Hz", 2, hz_names, 0, 0},
    {"Cartridge type", "If a game does not start", 9, map_names, 0, 1},
    {"FM music", "The FM-PAC cartridge in slot 2", 2, fm_names, 1, 1},
};
const int hc_noptions = 5;

/* ------------------------------------------------------------------ memory */
static inline uint8_t *segment(int s)
{
    s &= SEGS - 1;
    return s < FASTSEGS ? ram + s * 0x4000 : ramx ? ramx + (s - FASTSEGS) * 0x4000 : ram + (s & 1) * 0x4000;
}

static void GR_HOT(pages)(int first, int n, const uint8_t *r, uint8_t *w)
{ /* n pages of 256 bytes */
    for (int i = 0; i < n; i++)
    {
        c.cpu.rd_page[first + i] = r ? r + i * 256 : blank;
        c.cpu.wr_page[first + i] = w ? w + i * 256 : 0;
    }
}

static uint32_t cartoff(int b8)
{ /* an 8K bank of the cartridge, wrapped */
    const uint32_t n = cartsize / 0x2000;
    if (!n)
        return 0;
    return (uint32_t)b8 % n * 0x2000;
}

/* an 8K page of the cartridge's slot (page 0-7 of the 64K) */
static void GR_HOT(cart8)(int p)
{
    const uint8_t *r = 0;
    uint8_t *w = 0;
    if (cart)
        switch (mapper)
        {
        case M_PLAIN:
        case M_SYNTH:
        {
            const uint32_t o = (p - cartpage * 2) * 0x2000;
            if (p >= cartpage * 2 && o < cartsize)
                r = cart + o;
            else if (!cartpage && cartsize <= 0x8000)
                r = cart + o % cartsize; /* seen everywhere */
            else if (cartsize <= 0x4000 && cartpage == 1 && p >= 2 && p < 6)
                r = cart + o % (cartsize < 0x2000 ? 0x2000 : cartsize);
            break;
        }
        case M_ASCII16:
        case M_ASCII16S:
        case M_RTYPE:
            if (p >= 2 && p < 6)
            {
                const int k = (p - 2) >> 1;
                if (c.sramon >> k & 1)
                    r = sram + (p & 1) * 0; /* 2K, repeated: below */
                else
                    r = cart + cartoff(c.bank[k] * 2 + (p & 1));
            }
            break;
        case M_SOUND:
            if (p >= 2 && p < 6)
            {
                const int k = p - 2;
                uint8_t *m = scram + (c.bank[k] & 15) * 0x2000;
                r = m;
                if (c.sccmode & 0x10 || (k < 3 && c.sccmode >> k & 1))
                    w = m;
            }
            break;
        case M_BLAIM:
            if (p >= 2 && p < 6)
                r = cart + cartoff((p < 4 ? 0 : (c.bank[0] & 3) * 2) + (p & 1));
            break;
        case M_SLR:
            if (p >= 4 && p < 6)
                r = cart + cartoff(c.bank[0] * 2 + (p & 1));
            break;
        case M_GM2:
            if (p >= 2 && p < 6)
            {
                const int k = p - 2;
                if (k && c.bank[k] & 0x10)
                    r = sram + (c.bank[k] >> 5 & 1) * 0x1000; /* 4K, twice */
                else
                    r = cart + cartoff(k ? c.bank[k] & 15 : 0);
            }
            break;
        default: /* 8K banks */
            if (p >= 2 && p < 6)
            {
                const int k = p - 2;
                if (c.sramon >> k & 1)
                    r = w = sram;
                else
                    r = cart + cartoff(c.bank[k]);
            }
            else if (mapper == M_KONAMI || mapper == M_SCC || mapper == M_MAJU)
            { /* the banks show again in the other pages */
                r = cart + cartoff(c.bank[(p + 6) & 3]);
            }
        }
    if (w && p < 4 && mapper != M_SOUND)
        w = 0;
    pages(p * 32, 32, r, w);
    if (r == sram && (mapper == M_ASCII16S || mapper == M_GM2))
        for (int i = 0; i < 32; i++)
        { /* smaller than the page */
            const int o = mapper == M_GM2 ? ((c.bank[p - 2] >> 5 & 1) * 0x1000 + (i & 15) * 256) : (i & 7) * 256;
            c.cpu.rd_page[p * 32 + i] = sram + o;
            c.cpu.wr_page[p * 32 + i] = mapper == M_GM2 ? (p == 5 && i >= 16 ? sram + o : 0) : p >= 4 ? sram + o : 0;
        }
    if ((mapper == M_SCC || mapper == M_SOUND) && p == 4 + (c.sccmode >> 5 & 1) && c.sccen)
        for (int i = 24; i < 32; i++)
            c.cpu.rd_page[p * 32 + i] = c.cpu.wr_page[p * 32 + i] = 0;
    if (mapper == M_SOUND && p == 5)
        c.cpu.wr_page[0xbf] = 0; /* BFFE */
}

static int GR_HOT(slotof)(int page) { return c.slots >> (page * 2) & 3; }

static void GR_HOT(mappage)(int p)
{ /* a 16K page of the 64K, from the slot that is selected for it */
    const int s = slotof(p);
    const uint8_t *r = 0;
    uint8_t *w = 0;
    if (s == 1)
    {
        cart8(p * 2);
        cart8(p * 2 + 1);
        return;
    }
    if (s == 0 && p < 2)
        r = bios[machine] + p * 0x4000;
    else if (s == 0 && p == 2 && machine == 0)
        r = 0;
    else if (s == 2)
    {
        if (p == 1)
            r = machine == 0 && disk ? diskrom : hc_optval[O_FM] && fmpac ? fmpac + c.fmbank * 0x4000 % fmpacsize : 0;
    }
    else if (s == 3)
    {
        const int ss = machine ? c.sub >> (p * 2) & 3 : 2;
        if (ss == 0 && p == 0)
            r = sub[machine];
        else if (ss == 1 && p == 1)
            r = diskrom;
        else if (ss == 2)
            r = w = segment(c.seg[p]);
    }
    pages(p * 64, 64, r, w);
    if (s == 2 && p == 1 && c.pacon && pac)
        pages(64, 32, pac, pac);
    if (s == 2 && p == 1)
        c.cpu.wr_page[0x5f] = 0; /* the register that shows it */
    if (s == 3 && p == 3 && machine)
    { /* FFFF is the slot register */
        c.cpu.rd_page[255] = 0;
        c.cpu.wr_page[255] = 0;
    }
}

static void mapall(void)
{
    for (int p = 0; p < 4; p++)
        mappage(p);
}

/* ------------------------------------------------------------------- sound */
static void GR_HOT(sound)(uint32_t now)
{
    uint32_t steps = (now >> 4) - c.aydone; /* the PSG has half the clock: 8 of its are 16 */
    c.aydone += steps;
    while (steps)
    {
        const int k = steps < (uint32_t)sampleleft ? (int)steps : sampleleft;
        ay_run(&c.ay, k, acc);
        accn += k;
        steps -= k;
        if (sampleleft -= k)
            continue;
        if (audio && nsamples < HC_MAX_SAMPLES)
        {
            int v = (acc[0] + acc[1] + acc[2]) / accn;
            if (c.sccen || c.sen)
            {
                int m = 0;
                for (int i = 0; i < 5; i++)
                {
                    if (c.sper[i] < 9)
                        continue;
                    c.sph[i] += 5319426u / (c.sper[i] + 1); /* 3579545 * 65536 / 44100, in 16.16 of a step */
                    if (c.sen >> i & 1)
                        m += c.wave[i][c.sph[i] >> 16 & 31] * c.svol[i];
                }
                v += m;
            }
            if (opllused)
                v += opll_sample();
            v = v * 2 + c.dac;
            c.ay.dc[0] += (v << 8) - c.ay.dc[0] >> 9;
            v -= c.ay.dc[0] >> 8;
            v = v > 32767 ? 32767 : v < -32768 ? -32768 : v;
            audio[2 * nsamples] = audio[2 * nsamples + 1] = v;
            nsamples++;
        }
        acc[0] = acc[1] = acc[2] = accn = 0;
        ratefrac += 3579545 / 16;
        sampleleft = ratefrac / rateden;
        ratefrac %= rateden;
    }
}

static inline __attribute__((always_inline)) uint32_t now(void) { return c.end - c.cpu.icount; }

/* ------------------------------------------------------------- cartridges */
static void out(z80_t *z, uint16_t port, uint8_t v);
static uint8_t GR_HOT(rd)(z80_t *z, uint16_t a)
{
    (void)z;
    if (a == 0xffff)
        return ~c.sub;
    if (a >= 0xff00)
        return (c.sub >> 6) == 2 ? segment(c.seg[3])[a & 0x3fff] : 0xff;
    if (a >= 0xb800 && a < 0xc000)
    { /* SCC+: five waves */
        const int r = a & 0xff;
        if (r < 0xa0)
            return c.wave[r >> 5][r & 31];
    }
    if (a >= 0x9800 && a < 0xa000)
    {
        const int r = a & 0xff;
        if (r < 0x80)
            return c.wave[r >> 5][r & 31];
        if (r >= 0xa0 && r < 0xc0)
            return c.wave[4][r & 31];
    }
    return 0xff;
}

static void sccwrite(int r, uint8_t v)
{
    sound(now());
    if (r < 0x80)
    {
        c.wave[r >> 5][r & 31] = v;
        if (r >= 0x60)
            c.wave[4][r & 31] = v;
    }
    else if (r < 0xa0)
    {
        r &= 15;
        if (r < 10)
        {
            const int ch = r >> 1;
            c.sper[ch] = r & 1 ? (c.sper[ch] & 0xff) | (v & 15) << 8 : (c.sper[ch] & 0xf00) | v;
            c.sph[ch] &= ~0xffffu;
        }
        else if (r < 15)
            c.svol[r - 10] = v & 15;
        else
            c.sen = v;
    }
}

static void GR_HOT(setbank)(int k, uint8_t v)
{ /* the 8K bank at 4000 + k * 2000 */
    if (c.bank[k] == v)
        return;
    c.bank[k] = v;
    if (slotof((k + 2) >> 1) == 1)
        cart8(k + 2);
}

static void GR_HOT(cartwrite)(uint16_t a, uint8_t v)
{
    const uint32_t banks = cartsize / 0x2000;
    switch (mapper)
    {
    case M_KONAMI:
        if (a >= 0x6000 && a < 0xc000)
            setbank((a >> 13) - 2, v);
        break;
    case M_GEN8:
        if (a >= 0x4000 && a < 0xc000)
            setbank((a >> 13) - 2, v);
        break;
    case M_MAJU:
        if (a >= 0x6000 && a < 0xc000)
            setbank((a >> 13) - 2, v);
        else if (a >= 0x5000 && a < 0x6000)
        {
            sound(now());
            c.dac = (v - 128) * 64;
        }
        break;
    case M_SCC:
        if (a < 0x5000 || a >= 0xc000)
            break;
        if (c.sccen && a >= 0x9800 && a < 0xa000)
        {
            sccwrite(a & 0xff, v);
            break;
        }
        if ((a & 0x1800) == 0x1000)
        {
            const int k = (a >> 13) - 2;
            if (k == 2)
            {
                const int on = (v & 0x3f) == 0x3f;
                if (on != c.sccen)
                {
                    c.sccen = on;
                    c.bank[k] = ~v;
                }
            }
            setbank(k, v);
        }
        break;
    case M_SOUND:
        if (a < 0x4000 || a >= 0xc000)
            break;
        if (a >= 0xbffe)
        {
            c.sccmode = v;
            c.sccen = v & 0x20 ? c.bank[3] >> 7 : (c.bank[2] & 0x3f) == 0x3f;
            if (slotof(1) == 1)
                mappage(1);
            if (slotof(2) == 1)
                mappage(2);
            break;
        }
        if (c.sccen && !(c.sccmode & 0x20) && a >= 0x9800 && a < 0xa000)
        {
            sccwrite(a & 0xff, v);
            break;
        }
        if (c.sccen && c.sccmode & 0x20 && a >= 0xb800)
        {
            const int r = a & 0xff;
            if (r < 0xa0)
            {
                sound(now());
                c.wave[r >> 5][r & 31] = v;
            }
            else if (r < 0xc0)
                sccwrite(r - 0x20, v);
            break;
        }
        {
            const int k = (a >> 13) - 2;
            if (c.sccmode & 0x10 || (k < 3 && c.sccmode >> k & 1))
            { /* RAM: here when its page is not mapped for writing */
                scram[(c.bank[k] & 15) * 0x2000 + (a & 0x1fff)] = v;
                break;
            }
            if ((a & 0x1800) != 0x1000)
                break;
            c.bank[k] = v;
            c.sccen = c.sccmode & 0x20 ? c.bank[3] >> 7 : (c.bank[2] & 0x3f) == 0x3f;
            if (slotof((k + 2) >> 1) == 1)
                mappage((k + 2) >> 1);
        }
        break;
    case M_ASCII8:
    case M_ASCII8S:
        if (a >= 0x6000 && a < 0x8000)
        {
            const int k = a >> 11 & 3, s = mapper == M_ASCII8S && v >= banks;
            if (s != (c.sramon >> k & 1))
            {
                c.sramon ^= 1 << k;
                c.bank[k] = ~v;
            }
            setbank(k, v);
        }
        break;
    case M_ASCII16:
    case M_ASCII16S:
        if (a >= 0x6000 && a < 0x8000 && !(a & 0x0800))
        {
            const int k = a >> 12 & 1;
            const int s = mapper == M_ASCII16S && v >= banks / 2 && v >= 0x10;
            c.sramon = (c.sramon & ~(1 << k)) | s << k;
            c.bank[k] = v;
            if (slotof(k + 1) == 1)
                mappage(k + 1);
        }
        break;
    case M_RTYPE:
        if (a >= 0x7000 && a < 0x8000)
        {
            c.bank[1] = v & (v & 0x10 ? 0x17 : 0x1f);
            if (slotof(2) == 1)
                mappage(2);
        }
        break;
    case M_BLAIM:
        if (a >= 0x4000 && a < 0xc000)
        {
            c.bank[0] = v;
            if (slotof(2) == 1)
                mappage(2);
        }
        break;
    case M_GM2:
        if (a >= 0x6000 && a < 0xb000 && !(a & 0x1000))
            setbank((a >> 13) - 2, v);
        break;
    case M_SYNTH:
        if ((a & 0xc010) == 0x4000)
        {
            sound(now());
            c.dac = (v - 128) * 64;
        }
        break;
    }
}

static void GR_HOT(wr)(z80_t *z, uint16_t a, uint8_t v)
{
    (void)z;
    const int s = slotof(a >> 14);
    if (s == 1)
    {
        cartwrite(a, v);
        return;
    }
    if (s == 2 && a >= 0x4000 && a < 0x8000 && fmpac && hc_optval[O_FM])
    {
        if (c.pacon && a < 0x5ffe && pac)
            pac[a - 0x4000] = v;
        else if (a == 0x5ffe || a == 0x5fff)
        {
            c.pacmark[a & 1] = v;
            c.pacon = c.pacmark[0] == 0x4d && c.pacmark[1] == 0x69;
            mappage(1);
        }
        else if (a == 0x7ff7)
        {
            c.fmbank = v & 3;
            mappage(1);
        }
        else if (a == 0x7ff4 || a == 0x7ff5)
            out(z, a & 1 ? 0x7d : 0x7c, v);
        return;
    }
    if (s == 3 && a >= 0xff00 && machine)
    {
        if (a == 0xffff)
        {
            const uint8_t was = c.sub;
            c.sub = v;
            for (int p = 0; p < 4; p++)
                if (slotof(p) == 3 && (was ^ v) >> (p * 2) & 3)
                    mappage(p);
        }
        else if ((c.sub >> 6) == 2)
            segment(c.seg[3])[a & 0x3fff] = v;
    }
    /* Super Lode Runner's register is seen in every slot */
    if (mapper == M_SLR && a == 0 && cart)
    {
        c.bank[0] = v;
        if (slotof(2) == 1)
            mappage(2);
    }
}

/* -------------------------------------------------------------------- disc */
/* The ROM's entry points PHYDIO, DSKCHG, GETDPB, CHOICE, DSKFMT and MTOFF each hold
 * OUT (2Fh),A; RET, and the work is done here. Data goes to the RAM, whatever
 * slot is selected, as the BDOS has it there. */
static uint8_t *rampos(uint16_t a) { return segment(c.seg[a >> 14]) + (a & 0x3fff); }

static void dpb(uint16_t hl)
{
    const uint8_t *b = disk;
    uint8_t d[18];
    int ss = b[11] | b[12] << 8, spc = b[13], res = b[14] | b[15] << 8, nf = b[16], de = b[17] | b[18] << 8;
    int tot = b[19] | b[20] << 8, spf = b[22] | b[23] << 8, media = b[21];
    if (ss != 512 || !spc || !nf || media < 0xf8)
    { /* no boot sector of DOS: by the first byte of the FAT */
        const int two = disksize > 400 * 1024;
        ss = 512, spc = 2, res = 1, nf = 2, de = 112, tot = two ? 1440 : 720, spf = two ? 3 : 2, media = two ? 0xf9 : 0xf8;
    }
    const int dir = res + nf * spf, data = dir + (de * 32 + 511) / 512;
    int cs = 0;
    while ((1 << cs) < spc)
        cs++;
    const int maxc = (tot - data) / spc + 1;
    d[0] = media, d[1] = 0, d[2] = 2, d[3] = 15, d[4] = 4, d[5] = spc - 1, d[6] = cs + 1;
    d[7] = res, d[8] = res >> 8, d[9] = nf, d[10] = de > 254 ? 254 : de, d[11] = data, d[12] = data >> 8;
    d[13] = maxc, d[14] = maxc >> 8, d[15] = spf, d[16] = dir, d[17] = dir >> 8;
    for (int i = 0; i < 18; i++)
        *rampos(hl + 1 + i) = d[i];
}

static void diskcall(uint16_t entry)
{
    z80_t *z = &c.cpu;
#define A z->af.b.h
    const int drive = A;
    int err = 0;
    diskled = 25;
    switch (entry)
    {
    case 0x4010: /* PHYDIO: B sectors from DE, at HL; carry: write */
    {
        const int write = z->f.c;
        int n = z->bc.b.h;
        uint32_t s = z->de.w;
        uint16_t a = z->hl.w;
        if (drive || !disk)
        {
            A = 2; /* not ready */
            z->f.c = 1;
            return;
        }
        for (; n; n--, s++)
        {
            if ((s + 1) * 512 > disksize)
            {
                err = 8; /* record not found */
                break;
            }
            for (int i = 0; i < 512; i++, a++)
                if (write)
                    disk[s * 512 + i] = *rampos(a);
                else
                    *rampos(a) = disk[s * 512 + i];
            if (write)
                diskdirty = 1;
        }
        z->bc.b.h = n;
        z->f.c = err != 0;
        if (err)
            A = err;
        break;
    }
    case 0x4013: /* DSKCHG */
        if (drive || !disk)
        {
            A = 2;
            z->f.c = 1;
            return;
        }
        z->bc.b.h = diskchanged ? 0xff : 1;
        if (diskchanged)
            dpb(z->hl.w);
        diskchanged = 0;
        z->f.c = 0;
        break;
    case 0x4016: /* GETDPB */
        if (drive || !disk)
        {
            A = 2;
            z->f.c = 1;
            return;
        }
        dpb(z->hl.w);
        z->f.c = 0;
        break;
    case 0x4019: /* CHOICE: no text */
        z->hl.w = 0;
        break;
    case 0x401c: /* DSKFMT */
        A = 16;
        z->f.c = 1;
        break;
    }
#undef A
}

/* ------------------------------------------------------------------- ports */
static uint8_t GR_HOT(in)(z80_t *z, uint16_t port)
{
    (void)z;
    const int p = port & 0xff;
    switch (p)
    {
    case 0x98: case 0x99:
    {
        const uint8_t v = vdp_read(p & 1, now(), c.hr);
        z80_set_irq_line(&c.cpu, vdp_irq());
        return v;
    }
    case 0xa2:
        if (c.ay.sel == 14)
            return 0x40 | (~joy[c.ay.reg[15] >> 6 & 1] & 0x3f);
        return c.ay.reg[c.ay.sel & 15];
    case 0xa8:
        return c.slots;
    case 0xa9:
    {
        const int r = c.ppic & 15;
        return ~(keyrow[r] | padkeys[r]);
    }
    case 0xaa:
        return c.ppic;
    case 0xb5:
        if (machine)
        {
            const int r = c.rtcreg & 15;
            if (r == 13)
                return 0xf0 | c.rtcmode;
            return r < 13 ? 0xf0 | c.rtc[c.rtcmode & 3][r] : 0xff;
        }
        break;
    case 0xfc: case 0xfd: case 0xfe: case 0xff:
        if (machine)
            return c.seg[p & 3] | (uint8_t)~(SEGS - 1);
    }
    return 0xff;
}

static void GR_HOT(out)(z80_t *z, uint16_t port, uint8_t v)
{
    const int p = port & 0xff;
    switch (p)
    {
    case 0x98: case 0x99: case 0x9a: case 0x9b:
        vdp_write(p & 3, v, now(), c.hr);
        if (p != 0x98)
            z80_set_irq_line(&c.cpu, vdp_irq());
        break;
    case 0xa0:
        c.ay.sel = v & 15;
        break;
    case 0xa1:
        sound(now());
        ay_write(&c.ay, c.ay.sel, v);
        break;
    case 0xa8:
    {
        const uint8_t was = c.slots;
        c.slots = v;
        for (int q = 0; q < 4; q++)
            if ((was ^ v) >> (q * 2) & 3)
                mappage(q);
        break;
    }
    case 0xaa:
    case 0xab:
    {
        const uint8_t was = c.ppic;
        if (p == 0xaa)
            c.ppic = v;
        else if (!(v & 0x80))
        {
            const uint8_t b = 1 << (v >> 1 & 7);
            c.ppic = v & 1 ? c.ppic | b : c.ppic & ~b;
        }
        if ((was ^ c.ppic) & 0x80)
        { /* the key click, which some games play with */
            sound(now());
            c.dac = c.ppic & 0x80 ? 1600 : 0;
        }
        break;
    }
    case 0xb4:
        c.rtcreg = v & 15;
        break;
    case 0xb5:
        if (c.rtcreg == 13)
            c.rtcmode = v & 15;
        else if (c.rtcreg < 13)
            c.rtc[c.rtcmode & 3][c.rtcreg] = v & 15;
        break;
    case 0xfc: case 0xfd: case 0xfe: case 0xff:
        if (c.seg[p & 3] != v)
        {
            c.seg[p & 3] = v;
            if (slotof(p & 3) == 3)
                mappage(p & 3);
        }
        break;
    case 0x7c:
        oplladdr = v;
        break;
    case 0x7d:
        if (hc_optval[O_FM])
        {
            sound(now());
            opllused = 1;
            opll_write(oplladdr, v);
        }
        break;
    case 0x2f:
        if (diskrom && z->rd_page[z->prvpc.b.h] == diskrom + (z->prvpc.w & 0x3f00))
            diskcall(z->prvpc.w);
        break;
    }
}

/* ------------------------------------------------------------------- frame */
/* The rows of a frame: `top` of border, the picture, the border below and the
 * blanking, from the first row that is shown. */
static int rows(void)
{
    return vdp.reg[9] & 2 && hc_optval[O_HZ] && vdp.type ? 313 : 262;
}

static void GR_HOT(stretch)(int t)
{
    c.end += t;
    z80_run(&c.cpu, t);
    c.now += t;
}

static int hz = 60;
int hc_fps(void) { return hz; }
void hc_canvas(int *w, int *h)
{
    *w = 320;
    *h = 240;
}

int GR_HOT(hc_frame)(int draw, int16_t *a)
{
    audio = a;
    nsamples = 0;
    const int total = rows();
    hz = total == 313 ? 50 : 60;
    /* 735 (882) samples to a frame, whatever its length */
    rateden = (uint32_t)((uint64_t)(hz == 50 ? 882 : 735) * 3579545 / (total * LINE_T));
    if (diskled)
        diskled--;
    int top = 0, n = 192;
    for (int row = 0; row < total; row++)
    {
        if (row == 0)
        {
            n = vdp_lines();
            int adj = vdp.type ? vdp.reg[18] >> 4 : 0; /* R18: up and down */
            adj = adj > 7 ? 16 - adj : -adj;
            top = (240 - n) / 2 + adj;
            if (top < 0)
                top = 0;
        }
        vdp.line = row - top;
        c.hr = 0;
        if (draw && row < 240)
            vdp_draw(host.line(row), vdp.line);
        stretch(LINE_T - HBL_T);
        c.hr = 1;
        if (vdp.line == n - 1)
            vdp_vblank();
        vdp_hblank();
        z80_set_irq_line(&c.cpu, vdp_irq());
        stretch(HBL_T);
    }
    sound(c.now);
    audio = 0;
    return nsamples;
}

/* ------------------------------------------------------------------- start */
void hc_init(const hc_host_t *h)
{
    host = *h;
    memset(blank, 0xff, sizeof(blank));
    vdp_rgb = h->rgb;
    for (int i = 0; i < hc_noptions; i++)
        hc_optval[i] = hc_options[i].def;
}

static uint32_t crc32(const uint8_t *d, uint32_t n)
{
    uint32_t t[16], r = ~0u;
    for (uint32_t i = 0; i < 16; i++)
    {
        uint32_t v = i;
        for (int k = 0; k < 4; k++)
            v = v & 1 ? v >> 1 ^ 0xedb88320u : v >> 1;
        t[i] = v;
    }
    while (n--)
    {
        r ^= *d++;
        r = r >> 4 ^ t[r & 15];
        r = r >> 4 ^ t[r & 15];
    }
    return ~r;
}

/* The mapper, from what the program writes: LD (nnnn),A to each mapper's
 * registers, counted. 6000 and 7000 belong to several, so they only count for a
 * mapper that has some of its own. */
static int guess(const uint8_t *d, uint32_t n)
{
    int k4 = 0, k5 = 0, a8 = 0, a16 = 0, at6 = 0, at7 = 0, at4 = 0, own4 = 0, own5 = 0;
    if (n >= 0x60000 && !(d[0] == 'A' && d[1] == 'B') &&
        ((d[0x5c000] == 'A' && d[0x5c001] == 'B') || (d[0x3c000] == 'A' && d[0x3c001] == 'B')))
        return M_RTYPE;
    for (uint32_t i = 0; i + 3 < n; i++)
        if (d[i] == 0x32)
            switch (d[i + 1] | d[i + 2] << 8)
            {
            case 0x5000: case 0x9000: case 0xb000: k5++, own5 |= 1 << (d[i + 2] >> 5); break;
            case 0x8000: case 0xa000: k4++, own4 |= 1 << (d[i + 2] >> 5); break;
            case 0x6800: case 0x7800: a8++; break;
            case 0x77ff: a16 += 2; break;
            case 0x4000: at4++; break;
            case 0x6000: at6++; break;
            case 0x7000: at7++; break;
            }
    a16 += at6 + at7;
    /* a single one may be data */
    k4 = k4 > 2 || own4 & (own4 - 1) ? k4 + at6 : 0;
    k5 = k5 > 2 || own5 & (own5 - 1) ? k5 + at7 : 0;
    if (a8)
        a8 += at6 + at7;
    int best = M_ASCII16, m = a16;
    if (k4 > m || (k4 == m && k4))
        best = at4 ? M_GEN8 : M_KONAMI, m = k4;
    if (k5 > m || (k5 == m && k5))
        best = M_SCC, m = k5;
    if (a8 > m)
        best = M_ASCII8, m = a8;
    return m ? best : M_ASCII8;
}

static void sccwrite(int r, uint8_t v);
static void insert(const uint8_t *d, uint32_t n)
{
    cart = d;
    cartsize = n;
    mapper = M_PLAIN;
    cartpage = 1;
    if (!d)
        return;
    const uint32_t crc = crc32(d, n);
    int found = 0;
    cartpage = -1;
    for (unsigned i = 0; i < sizeof(romdb) / sizeof(romdb[0]); i++)
        if (romdb[i].crc == crc)
        {
            mapper = romdb[i].type;
            cartpage = romdb[i].page;
            found = 1;
        }
    if (!found && n > 0x10000)
        mapper = guess(d, n);
    if (!found && n > 0x8000 && n <= 0x10000 && d[0] == 'A' && d[1] == 'B' && !(d[0x4000] == 'A' && d[0x4001] == 'B'))
        mapper = guess(d, n); /* the 64K ones with a mapper start with their header */
    if (hc_optval[O_MAP])
    {
        static const uint8_t t[] = {0, M_PLAIN, M_KONAMI, M_SCC, M_ASCII8, M_ASCII16, M_ASCII8S, M_ASCII16S, M_RTYPE};
        mapper = t[hc_optval[O_MAP]];
    }
    if (cartpage < 0)
    {
        cartpage = 1;
        if ((n > 0x8000 && mapper == M_PLAIN) || (n <= 0x8000 && d[0] == 'A' && d[1] == 'B' && (d[2] | d[3]) && d[3] < 0x40))
            cartpage = 0; /* 48K and 64K: from 0000 */
        else if (n <= 0x4000 && d[0] == 'A' && d[1] == 'B' && !(d[2] | d[3]) && (d[8] | d[9]) && d[9] >= 0x80)
            cartpage = 2; /* a BASIC program: at 8000 */
        else if (n <= 0x4000 && d[0] == 'A' && d[1] == 'B' && d[3] >= 0x80 && d[3] < 0xc0)
            cartpage = 2;
    }
    printf("Cartridge %08lx: %lu KB, mapper %d%s, page %d\n", (unsigned long)crc, (unsigned long)n / 1024, mapper, found ? "" : " (guessed)", cartpage);
}

void hc_reset(void)
{
    memset(&c, 0, sizeof(c));
    z80_init(&c.cpu);
    z80_reset(&c.cpu);
    c.cpu.m1_wait = 5;
    c.cpu.read = rd;
    c.cpu.write = wr;
    c.cpu.in = in;
    c.cpu.out = out;
    ay_reset(&c.ay);
    vdp_reset(machine);
    opll_reset();
    opllused = 0;
    memset(ram, 0, sizeof(ram));
    if (ramx)
        memset(ramx, 0, (SEGS - FASTSEGS) * 0x4000);
    for (int i = 0; i < 4; i++)
        c.seg[i] = 3 - i;
    switch (mapper)
    {
    case M_KONAMI: case M_SCC: case M_GM2: case M_MAJU: case M_GEN8: case M_SOUND:
        for (int i = 0; i < 4; i++)
            c.bank[i] = i;
        break;
    case M_RTYPE: /* the last 16K of the program stays at 4000 */
        c.bank[0] = cartsize > 0x5c001 && cart[0x5c000] == 'A' ? 0x17 : 0x0f;
        break;
    case M_ASCII16: case M_ASCII16S:
        break;
    }
    /* the clock chip: the setup of the screen, valid */
    static const uint8_t setup[13] = {10, 0, 0, 0, 1, 9, 2, 15, 4, 4, 0, 0, 0};
    memcpy(c.rtc[2], setup, sizeof(setup));
    c.rtc[0][6] = 1, c.rtc[0][7] = 1, c.rtc[0][9] = 1;
    c.rtc[1][10] = 1;
    sampleleft = 5;
    acc[0] = acc[1] = acc[2] = accn = 0;
    diskchanged = 1;
    mapall();
}

static uint32_t filelen;
static uint8_t *romfile(const char *const *names, uint32_t want)
{
    char path[64];
    for (; *names; names++)
        for (int k = 0; k < 2; k++)
        {
            uint32_t n = 0;
            snprintf(path, sizeof(path), k ? "/BIOS/%s" : "/BIOS/MSX/%s", *names);
            uint8_t *d = host.load(path, &n);
            if (d && n >= want)
            {
                filelen = n;
                return d;
            }
            if (d)
                host.free(d);
        }
    return 0;
}

static char cartname[8];

const char *hc_start(const char *path, uint8_t *data, uint32_t size)
{
    static const char *const names[3][4] = {{"MSX.ROM", "msx1.rom", 0}, {"MSX2.ROM", 0}, {"MSX2P.ROM", 0}};
    static const char *const subs[3][4] = {{0}, {"MSX2EXT.ROM", 0}, {"MSX2PEXT.ROM", 0}};
    static const char *const disks[] = {"DISK.ROM", "PANASONICDISK.rom", "MSXDISK.ROM", 0};
    static const char *const fms[] = {"FMPAC.ROM", "FMPAC16.ROM", 0}; /* 64 KB, or the first 16 */
    const char *dot = strrchr(path, '.');
    const int isdisk = dot && !strcasecmp(dot, ".dsk");
    (void)cartname;
    machine = hc_optval[O_MACH] - 1;
    if (machine < 0)
    {
        machine = 1;
        for (const char *p = path; *p; p++)
            if (!strncasecmp(p, "msx1/", 5) || !strcasecmp(p, ".mx1"))
                machine = 0;
    }
    if (!bios[machine])
        bios[machine] = romfile(names[machine], 0x8000);
    if (machine && !sub[machine])
        sub[machine] = romfile(subs[machine], 0x4000);
    if (!bios[machine] || (machine && !sub[machine]))
        return machine == 0 ? "No /BIOS/MSX/MSX.ROM" : machine == 1 ? "No /BIOS/MSX/MSX2.ROM and MSX2EXT.ROM" : "No /BIOS/MSX/MSX2P.ROM and MSX2PEXT.ROM";
    if (!ramx)
        ramx = host.alloc((SEGS - FASTSEGS) * 0x4000);
    if (hc_optval[O_FM] && !fmpac)
    {
        fmpac = romfile(fms, 0x4000);
        fmpacsize = filelen & ~0x3fffu;
        if (fmpac)
            pac = host.alloc(0x2000);
    }
    if (pac)
        memset(pac, 0, 0x2000);
    disk = 0;
    diskdirty = 0;
    memset(sram, 0, sizeof(sram));
    if (isdisk)
    {
        if (!diskrom)
        {
            diskrom = romfile(disks, 0x4000);
            if (!diskrom)
                return "No /BIOS/MSX/DISK.ROM";
            static const uint16_t at[] = {0x4010, 0x4013, 0x4016, 0x4019, 0x401c, 0x401f};
            for (int i = 0; i < 6; i++)
            { /* OUT (2F),A; RET */
                uint8_t *p = diskrom + (at[i] - 0x4000);
                p[0] = 0xd3, p[1] = 0x2f, p[2] = 0xc9;
            }
            /* The kernel's calls to the controller while it starts (INIHRD,
             * DRIVES, INIENV): nothing to do, and there is one drive. */
            uint8_t *k = diskrom + ((diskrom[2] | diskrom[3] << 8) & 0x3fff);
            if (k[0] == 0xcd)
                k[0] = k[1] = k[2] = 0;
            k = diskrom + 0x1850;
            if (k[0] == 0xcd)
                k[0] = 0x2e, k[1] = 1, k[2] = 0;
            k = diskrom + 0x188f;
            if (k[0] == 0xcd)
                k[0] = k[1] = k[2] = 0;
        }
        disk = data;
        disksize = size;
        insert(0, 0);
        if (!scram)
            scram = host.alloc(0x20000);
        if (scram)
        { /* the Sound Cartridge of Snatcher and SD Snatcher */
            memset(scram, 0, 0x20000);
            cart = scram;
            cartsize = 0x20000;
            mapper = M_SOUND;
        }
    }
    else
        insert(data, size);
    hc_reset();
    return 0;
}

void hc_stop(void)
{
    cart = 0;
    disk = 0;
}

const char *hc_insert(uint8_t *data, uint32_t size)
{
    disk = data;
    disksize = size;
    diskchanged = 1;
    diskdirty = 0;
    return 0;
}
int hc_disk_dirty(void) { return diskdirty; }
void hc_disk_clean(void) { diskdirty = 0; }
const uint8_t *hc_disk(uint32_t *size)
{
    *size = disksize;
    return disk;
}
int hc_disk_led(void) { return diskled; }
int hc_typing(void) { return 0; }

/* The cartridge's battery, for the front end to keep */
uint8_t *hc_battery(uint32_t *size)
{
    *size = 0x2000;
    if (!cart || (mapper != M_ASCII8S && mapper != M_ASCII16S && mapper != M_GM2))
        return hc_optval[O_FM] ? pac : 0;
    return sram;
}

void hc_keys(const uint8_t r[16]) { memcpy(keyrow, r, 16); }

void hc_pads(uint32_t p1, uint32_t p2)
{
    const int as = hc_optval[O_JOY];
    joy[0] = as == 1 ? 0 : p1 & 0x3f;
    joy[1] = p2 & 0x3f;
    memset(padkeys, 0, sizeof(padkeys));
    if (as)
    { /* up, down, left, right, A, B (GRAPH, M) */
        static const uint8_t k[6] = {0x85, 0x86, 0x84, 0x87, 0x80, 0x62};
        for (int i = 0; i < 6; i++)
            if (p1 >> i & 1)
                padkeys[k[i] >> 4] |= 1 << (k[i] & 7);
    }
}

int hc_state(hc_state_fn fn, void *ctx, int loading)
{
    z80_t keep = c.cpu;
    int ok = fn(ctx, &c, sizeof(c)) && fn(ctx, &vdp, sizeof(vdp)) && fn(ctx, vram, sizeof(vram)) &&
             fn(ctx, ram, sizeof(ram)) && fn(ctx, sram, sizeof(sram));
    uint32_t on;
    void *op = opll_state(&on);
    ok = ok && fn(ctx, op, on) && fn(ctx, &opllused, sizeof(opllused));
    if (ok && mapper == M_SOUND)
        ok = fn(ctx, scram, 0x20000);
    if (ok && ramx)
        ok = fn(ctx, ramx, (SEGS - FASTSEGS) * 0x4000);
    if (loading)
    {
        c.cpu.read = keep.read, c.cpu.write = keep.write, c.cpu.in = keep.in, c.cpu.out = keep.out;
        c.cpu.irq_ack = keep.irq_ack, c.cpu.irq_ack_ctx = keep.irq_ack_ctx, c.cpu.reti = keep.reti;
        c.cpu.user = keep.user, c.cpu.op_page = keep.op_page;
        vdp_colours();
        mapall();
    }
    return ok;
}

/* -------------------------------------------------------------------- keys */
enum { K_ESC, K_1, K_2, K_3, K_4, K_5, K_6, K_7, K_8, K_9, K_0, K_MIN, K_EQ, K_BSL, K_BS,
       K_TAB, K_Q, K_W, K_E, K_R, K_T, K_Y, K_U, K_I, K_O, K_P, K_LB, K_RB, K_RET,
       K_A, K_S, K_D, K_F, K_G, K_H, K_J, K_K, K_L, K_SEM, K_QUO, K_GRV,
       K_SHIFT, K_Z, K_X, K_C, K_V, K_B, K_N, K_M, K_COM, K_DOT, K_SLA, K_DEAD,
       K_CTRL, K_GRAPH, K_CAPS, K_CODE, K_SPC, K_UP, K_DOWN, K_LEFT, K_RIGHT,
       K_F1, K_F2, K_F3, K_F4, K_F5, K_SEL, K_STOP, K_HOME, K_INS, K_DEL, K_COUNT };
const hc_key_t hc_keylist[] = {
    {"Esc", 7, 2, 0x29}, {"1", 0, 1, 0x1e}, {"2", 0, 2, 0x1f}, {"3", 0, 3, 0x20}, {"4", 0, 4, 0x21}, {"5", 0, 5, 0x22},
    {"6", 0, 6, 0x23}, {"7", 0, 7, 0x24}, {"8", 1, 0, 0x25}, {"9", 1, 1, 0x26}, {"0", 0, 0, 0x27}, {"-", 1, 2, 0x2d},
    {"=", 1, 3, 0x2e}, {"\\", 1, 4, 0x31}, {"BS", 7, 5, 0x2a},
    {"Tab", 7, 3, 0x2b}, {"Q", 4, 6, 0x14}, {"W", 5, 4, 0x1a}, {"E", 3, 2, 0x08}, {"R", 4, 7, 0x15}, {"T", 5, 1, 0x17},
    {"Y", 5, 6, 0x1c}, {"U", 5, 2, 0x18}, {"I", 3, 6, 0x0c}, {"O", 4, 4, 0x12}, {"P", 4, 5, 0x13}, {"[", 1, 5, 0x2f},
    {"]", 1, 6, 0x30}, {"Return", 7, 7, 0x28},
    {"A", 2, 6, 0x04}, {"S", 5, 0, 0x16}, {"D", 3, 1, 0x07}, {"F", 3, 3, 0x09}, {"G", 3, 4, 0x0a}, {"H", 3, 5, 0x0b},
    {"J", 3, 7, 0x0d}, {"K", 4, 0, 0x0e}, {"L", 4, 1, 0x0f}, {";", 1, 7, 0x33}, {"'", 2, 0, 0x34}, {"`", 2, 1, 0x35},
    {"Shift", 6, 0, 0}, {"Z", 5, 7, 0x1d}, {"X", 5, 5, 0x1b}, {"C", 3, 0, 0x06}, {"V", 5, 3, 0x19}, {"B", 2, 7, 0x05},
    {"N", 4, 3, 0x11}, {"M", 4, 2, 0x10}, {",", 2, 2, 0x36}, {".", 2, 3, 0x37}, {"/", 2, 4, 0x38}, {"Dead", 2, 5, 0x64},
    {"Ctrl", 6, 1, 0}, {"Graph", 6, 2, 0}, {"Caps", 6, 3, 0x39}, {"Code", 6, 4, 0x45}, {"Space", 8, 0, 0x2c},
    {"Up", 8, 5, 0x52}, {"Down", 8, 6, 0x51}, {"Left", 8, 4, 0x50}, {"Right", 8, 7, 0x4f},
    {"F1", 6, 5, 0x3a}, {"F2", 6, 6, 0x3b}, {"F3", 6, 7, 0x3c}, {"F4", 7, 0, 0x3d}, {"F5", 7, 1, 0x3e},
    {"Select", 7, 6, 0x40}, {"Stop", 7, 4, 0x41}, {"Home", 8, 1, 0x4a}, {"Ins", 8, 2, 0x49}, {"Del", 8, 3, 0x4c},
};
const int hc_nkeys = K_COUNT;
const uint8_t hc_hid_shift = 0x60, hc_hid_ctrl = 0x61, hc_hid_graph = 0x62;
const uint8_t hc_osk_shift = K_SHIFT;
const uint8_t hc_osk[] = {
    K_F1, K_F2, K_F3, K_F4, K_F5, K_SEL, K_STOP, K_HOME, K_INS, K_DEL, 0xff,
    K_ESC, K_1, K_2, K_3, K_4, K_5, K_6, K_7, K_8, K_9, K_0, K_MIN, K_EQ, K_BS, 0xff,
    K_TAB, K_Q, K_W, K_E, K_R, K_T, K_Y, K_U, K_I, K_O, K_P, K_LB, K_RB, K_RET, 0xff,
    K_CTRL, K_A, K_S, K_D, K_F, K_G, K_H, K_J, K_K, K_L, K_SEM, K_QUO, K_BSL, 0xff,
    K_SHIFT, K_Z, K_X, K_C, K_V, K_B, K_N, K_M, K_COM, K_DOT, K_SLA, K_GRAPH, 0xff,
    K_CAPS, K_CODE, K_SPC, K_UP, K_DOWN, K_LEFT, K_RIGHT, 0xff, 0xfe};
