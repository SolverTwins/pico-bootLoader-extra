/*
 * Atari 7800: the 6502, Maria's display lists line by line with the cycles
 * they take, the TIA's sound, RIOT, and the cartridges' banks and POKEY.
 * Works without the console's BIOS.
 */
#include <string.h>
#include <stdlib.h>
#include "../core/machine.h"
#include "../core/gr_port.h"
#include "../core/tiasnd.h"
#include "../core/pokey.h"
const char hc_name[] = "pico-Atari7800"; const char hc_extensions[] = ".a78 .zip";
extern const unsigned char atari_ntsc[768];
static const hc_host_t *H; static uint8_t *rom; static uint32_t romsize; static uint16_t pal[256];
static struct
{
    uint32_t clk, l0; /* 7.16 MHz */ int line; uint8_t wsync, wm;
    uint8_t ram[4096], xram[16384], reg[32]; /* xram: a cartridge's */
    uint8_t swa, swacnt, swb, swbcnt, tval, tshift, rram[128]; uint32_t t0;
    uint16_t dll, dl; uint8_t off, h16, h8, vb, twob, inpt; uint8_t bank, bank4;
    pokey_t pk;
} S;
static uint16_t type; static uint8_t is_pal; static uint32_t pads[2]; static uint8_t rows[1]; static int16_t *au; static int nau; static int s_draw;
static uint8_t lr[160 + 8]; static const uint8_t *map[16]; /* 4 KB each */ static uint8_t blank[4096];

/* --- memory as Maria and the 6502 see it ------------------------------------------------- */
static inline uint8_t GR_HOT(mrd)(uint16_t a)
{
    if (a >= 0x4000) { if ((type & 4) && a < 0x8000) return S.xram[a & 0x3fff]; return map[a >> 12][a & 0xfff]; }
    if (a >= 0x1800 && a < 0x2800) return S.ram[a - 0x1800]; if (a >= 0x2800 && a < 0x3000) return S.ram[0x800 + (a & 0x7ff)];
    if (a < 0x800) { if ((a & 0x80) ) { if (a < 0x100) return S.ram[0x800 + a]; if (a < 0x200) return S.ram[0x900 + (a & 0xff)]; if ((a & 0x480) == 0x480) return S.rram[a & 0x7f]; } else if (a < 0x200 && (a & 0x7f) >= 0x40) return S.ram[0x800 + a]; }
    return 0;
}
static void banks(void)
{
    const uint32_t n = romsize; for (int i = 0; i < 16; i++) map[i] = blank;
    if (type & 0x100) /* Activision */
    {
        const int b = S.bank & 7; for (int i = 0; i < 2; i++) { map[4 + i] = rom + 0x1a000 % n + i * 4096; map[6 + i] = rom + 0x18000 % n + i * 4096; map[8 + i] = rom + 0x1e000 % n + i * 4096; map[14 + i] = rom + 0x1c000 % n + i * 4096; }
        for (int i = 0; i < 4; i++) map[10 + i] = rom + ((uint32_t)b * 16384 + i * 4096) % n; return;
    }
    if (type & 0x200) { for (int i = 0; i < 4; i++) map[4 + i] = rom + ((S.bank == 2 ? 0x4000u : 0) + i * 4096) % n; for (int i = 0; i < 8; i++) map[8 + i] = rom + (n - 0x8000 + i * 4096); return; } /* Absolute */
    if (type & 2) /* SuperGame */
    {
        const uint32_t base = (type & 8) ? 16384 : 0, bn = (n - base) / 16384;
        for (int i = 0; i < 4; i++) { map[8 + i] = rom + base + (S.bank % bn) * 16384 + i * 4096; map[12 + i] = rom + n - 16384 + i * 4096; if (type & 8) map[4 + i] = rom + i * 4096; else if (!(type & 5)) map[4 + i] = rom + base + (bn - 2) * 16384 + i * 4096; }
        return;
    }
    for (int i = 0; i < 12; i++) { const int32_t o = (int32_t)n - (int32_t)(12 - i) * 4096; if (o >= 0) map[4 + i] = rom + o; }
}

/* --- Maria ----------------------------------------------------------------------------------- */
static inline int holey(uint16_t a) { return (S.h16 && (a & 0x9000) == 0x9000) || (S.h8 && (a & 0x8800) == 0x8800); }
static void next_zone(void)
{
    const uint8_t b = mrd(S.dll); S.dl = (uint16_t)(mrd((uint16_t)(S.dll + 1)) << 8 | mrd((uint16_t)(S.dll + 2))); S.dll += 3; S.off = b & 15; S.h8 = (b >> 5) & 1; S.h16 = (b >> 6) & 1; S.inpt = b >> 7;
}
static int GR_HOT(maria_line)(void) /* fills lr[]; returns the clocks it took */
{
    int cyc = 0; uint16_t dp = S.dl; const uint8_t ctrl = S.reg[0x1c]; const int kang = ctrl & 4; memset(lr, 0, 160);
    for (int guard = 0; guard < 200 && cyc < 420; guard++)
    {
        uint8_t m = mrd((uint16_t)(dp + 1)); if (!(m & 0x5f)) break; uint8_t lo = mrd(dp), hi, w5, pl, x; int wm, ind = 0;
        if (!(m & 0x1f)) { wm = m & 0x80; ind = m & 0x20; hi = mrd((uint16_t)(dp + 2)); w5 = mrd((uint16_t)(dp + 3)); x = mrd((uint16_t)(dp + 4)); dp += 5; cyc += 10; S.wm = (uint8_t)wm; }
        else { hi = mrd((uint16_t)(dp + 2)); w5 = m; x = mrd((uint16_t)(dp + 3)); dp += 4; cyc += 8; }
        wm = S.wm; pl = (uint8_t)((w5 >> 5) << 2); int n = 32 - (w5 & 31); const int two = ind && (ctrl & 0x10); uint16_t a = (uint16_t)(hi << 8 | lo);
        for (int i = 0; i < n; i++)
        {
            uint16_t g; if (ind) { g = (uint16_t)(((S.reg[0x14] + S.off) & 0xff) << 8 | mrd((uint16_t)(a + i))); cyc += 3; } else g = (uint16_t)(a + (S.off << 8) + i);
            for (int k = 0; k <= two; k++, g++)
            {
                const int hole = holey(g); if (!hole) cyc += 3; const uint8_t d = hole ? 0 : mrd(g);
#define CELL(on, v) { if (x < 160) { if (on) lr[x] = (uint8_t)(v); else if (kang) lr[x] = 0; } x++; }
                if (wm) { const uint8_t p1 = (uint8_t)((d & 12) | d >> 6), p2 = (uint8_t)((d & 3) << 2 | (d >> 4 & 3)); CELL(p1, (pl & 16) | p1) CELL(p2, (pl & 16) | p2) }
                else { CELL(d >> 6, pl | d >> 6) CELL(d >> 4 & 3, pl | (d >> 4 & 3)) CELL(d >> 2 & 3, pl | (d >> 2 & 3)) CELL(d & 3, pl | (d & 3)) }
            }
        }
    }
    return cyc;
}
static void GR_HOT(show)(int y)
{
    uint16_t *d = H->line(y); const uint8_t *r = S.reg; const uint16_t bk = pal[r[0]];
#define COL(c) ((c) & 3 ? pal[r[(c) & 31]] : bk)
    switch (S.reg[0x1c] & 3)
    {
    case 2: for (int x = 0; x < 160; x++) { const int c = lr[x], a = (c & 16) | (c & 8) >> 3 | (c & 2), b = (c & 16) | (c & 4) >> 2 | (c & 1) << 1; d[2 * x] = COL(a); d[2 * x + 1] = COL(b); } break;
    case 3: for (int x = 0; x < 160; x++) { const int c = lr[x], a = (c & 28) | (c & 2), b = (c & 28) | (c & 1) << 1; d[2 * x] = COL(a); d[2 * x + 1] = COL(b); } break;
    default: for (int x = 0; x < 160; x++) d[2 * x] = d[2 * x + 1] = COL(lr[x]);
    }
}

/* --- the bus ------------------------------------------------------------------------------------ */
static uint8_t io_r(uint16_t a)
{
    if (a < 0x200 && (a & 0x7f) >= 0x40) return S.ram[0x800 + a];
    if ((a & 0x80) == 0 && a < 0x400) /* TIA and Maria */
    {
        a &= 0x3f; if (a >= 0x20) return a == 0x28 ? S.vb : 0;
        S.clk += 2; const int r = a & 15; const uint32_t p = pads[r >= 12 ? r - 12 : r >= 10 ? 1 : 0];
        if (r >= 8 && r <= 11) return (r & 1 ? p & HC_A : p & HC_B) ? 0x80 : 0; /* right and left button of a 7800 pad */
        if (r == 12 || r == 13) return (S.twob >> (r - 12) & 1) || !(p & (HC_A | HC_B)) ? 0x80 : 0; return 0;
    }
    if (a >= 0x280 && a < 0x300)
    {
        S.clk += 2;
        if (a & 4) { const uint32_t e = (S.clk - S.t0) / 6; if (a & 1) return e > ((uint32_t)S.tval + 1) << S.tshift ? 0x80 : 0; const int32_t v = (int32_t)S.tval - (int32_t)(e >> S.tshift) - 1; return v >= 0 ? (uint8_t)v : (uint8_t)(0xff - (e - ((uint32_t)S.tval << S.tshift))); }
        if ((a & 3) == 0) { uint8_t in = 0xff; for (int k = 0; k < 2; k++) { const uint32_t p = pads[k]; const int s = k ? 0 : 4; if (p & HC_UP) in &= ~(1 << s); if (p & HC_DOWN) in &= ~(2 << s); if (p & HC_LEFT) in &= ~(4 << s); if (p & HC_RIGHT) in &= ~(8 << s); } return (uint8_t)((in & ~S.swacnt) | (S.swa & S.swacnt)); }
        if ((a & 3) == 1) return S.swacnt; if ((a & 3) == 3) return S.swbcnt;
        uint8_t in = 0x3f; if (rows[0] & 1) in &= ~1; if (rows[0] & 2) in &= ~2; if (rows[0] & 4) in &= ~8; if (hc_optval[0]) in |= 0x40; if (hc_optval[1]) in |= 0x80; return in;
    }
    if ((type & 0x40) && a >= 0x450 && a < 0x460) { return pokey_r(&S.pk, a); }
    return mrd(a);
}
static void GR_HOT(mem_w)(uint16_t a, uint8_t d)
{
    if (a >= 0x1800 && a < 0x2800) { S.ram[a - 0x1800] = d; return; } if (a >= 0x2800 && a < 0x3000) { S.ram[0x800 + (a & 0x7ff)] = d; return; }
    if (a >= 0x4000)
    {
        if ((type & 1) && a < 0x4010) { pokey_w(&S.pk, a, d); return; } if ((type & 4) && a < 0x8000) { S.xram[a & 0x3fff] = d; return; }
        if (type & 0x100) { if (a >= 0xff80) { S.bank = a & 7; banks(); } } else if (type & 0x200) { if (a == 0x8000 && (d == 1 || d == 2)) { S.bank = d; banks(); } } else if ((type & 2) && a >= 0x8000 && a < 0xc000) { S.bank = d; banks(); } return;
    }
    if (a >= 0x800) return;
    if (a < 0x200) { if (a & 0x80) { S.ram[(a < 0x100 ? 0x800 : 0x900) + (a & 0xff)] = d; return; } if ((a & 0x7f) >= 0x40) { S.ram[0x800 + a] = d; return; } }
    if ((a & 0x80) == 0 && a < 0x400)
    {
        a &= 0x3f; if (a >= 0x20) { if (a == 0x24) S.wsync |= 1; else S.reg[a - 0x20] = d; return; }
        S.clk += 2; if (a == 0x15 || a == 0x16) ts.c[a - 0x15] = d & 15; else if (a == 0x17 || a == 0x18) ts.f[a - 0x17] = d & 31; else if (a == 0x19 || a == 0x1a) ts.v[a - 0x19] = d & 15; return;
    }
    if (a >= 0x280 && a < 0x300)
    {
        static const uint8_t sh[4] = {0, 3, 6, 10}; S.clk += 2; if (a & 4) { if (a & 0x10) { S.tval = d; S.tshift = sh[a & 3]; S.t0 = S.clk; } return; }
        switch (a & 3) { case 0: S.swa = d; break; case 1: S.swacnt = d; break; case 2: S.swb = d; break; default: S.swbcnt = d; } S.twob = (uint8_t)(((S.swbcnt & 4) && !(S.swb & 4)) | (((S.swbcnt & 16) && !(S.swb & 16)) << 1)); return;
    }
    if ((type & 0x40) && a >= 0x450 && a < 0x460) { pokey_w(&S.pk, a, d); return; } if ((a & 0x480) == 0x480) S.rram[a & 0x7f] = d;
}
#define A6502_HOT(f) GR_HOT(f)
static inline uint8_t RD(uint16_t a) { S.clk += 4; if (a >= 0x4000) { if (!(type & 5) || a >= 0x8000) return map[a >> 12][a & 0xfff]; if ((type & 1) && a < 0x4010) return pokey_r(&S.pk, a); return mrd(a); } if (a < 0x800) return io_r(a); return mrd(a); }
static inline void WR(uint16_t a, uint8_t d) { S.clk += 4; mem_w(a, d); }
#include "../core/a6502.h"

/* --- what main.cpp calls ---------------------------------------------------------------------------- */
static const char *const n_dif[] = {"B, easy", "A, hard"};
const hc_option_t hc_options[] = {{"Left difficulty", "", 2, n_dif, 0, 0}, {"Right difficulty", "", 2, n_dif, 0, 0}}; const int hc_noptions = 2; int hc_optval[2];
const hc_key_t hc_keylist[] = {{"Reset", 0, 0, 0x3a}, {"Select", 0, 1, 0x3b}, {"Pause", 0, 2, 0x3c}}; const int hc_nkeys = 3; const uint8_t hc_hid_shift = 0xff, hc_hid_ctrl = 0xff, hc_hid_graph = 0xff;
const uint8_t hc_osk[] = {1, 0, 2, 0xff, 0xfe}; const uint8_t hc_osk_shift = 0xfd;
void hc_init(const hc_host_t *h) { static hc_host_t c; c = *h; H = &c; ts_init(); pokey_init(); memset(blank, 0, sizeof blank); for (int i = 0; i < 256; i++) pal[i] = h->rgb(atari_ntsc[i * 3], atari_ntsc[i * 3 + 1], atari_ntsc[i * 3 + 2]); }
void hc_reset(void) { memset(&S, 0, sizeof S); memset(&ts, 0, sizeof ts); pokey_reset(&S.pk); S.tshift = 10; S.tval = 0x40; S.vb = 0x80; S.bank = type & 0x200 ? 1 : 0; S.reg[0x1c] = 0x60; banks(); r6_reset(); }
const char *hc_start(const char *path, uint8_t *data, uint32_t size)
{
    type = 0; is_pal = 0; rom = data; romsize = size; uint32_t h = 0;
    if (size > 128 && !memcmp(data + 1, "ATARI7800", 9)) { h = 128; type = (uint16_t)(data[53] << 8 | data[54]) & 0x37f; is_pal = data[57] & 1; }
    else if ((size & 0xfff) == 128) h = 128;
    rom += h; romsize -= h; if (romsize < 4096) return "Not an Atari 7800 cartridge";
    if (!h && size > 0xc000) type = 2 | (size == 0x24000 ? 8 : 0); if (romsize > 0xc000 && !(type & 0x302)) type |= 2;
    hc_reset(); return NULL;
}
void hc_stop(void) {}
int hc_fps(void) { return is_pal ? 50 : 60; }
int GR_HOT(hc_frame)(int draw, int16_t *audio)
{
    au = audio; nau = 0; const int total = is_pal ? 313 : 263, first = is_pal ? 16 : 16, last = first + (is_pal ? 292 : 242), top = is_pal ? first + 26 : first + 2; int shown = 0;
    static int32_t psum; static int pcyc;
    for (S.line = 0; S.line < total; S.line++)
    {
        const uint32_t end = S.l0 + 454; int dma = 0, dli = 0;
#define RUN(to) while ((int32_t)((to) - S.clk) > 0 && !(S.wsync & 1)) { r6_step(); if (r6.jam) S.clk = (to); } if ((S.wsync & 1) && (int32_t)((to) - S.clk) > 0) S.clk = (to)
        if (S.line == first) S.vb = 0; else if (S.line == last) S.vb = 0x80;
        RUN(S.l0 + 28);
        if (S.line >= first && S.line < last && (S.reg[0x1c] & 0x60) == 0x40)
        {
            if (S.line == first) { S.dll = (uint16_t)(S.reg[0x0c] << 8 | S.reg[0x10]); next_zone(); if (S.inpt) { r6.nmi = 1; } S.clk += 24; }
            dma = 16 + maria_line(); const int y = S.line - top;
            if (draw && y >= 0 && y < 240) { while (shown < y) memset(H->line(shown++), 0, 640); show(y); shown = y + 1; }
            if (S.off == 0) { next_zone(); dma += 10; if (S.inpt) dli = 1; } else S.off--;
            S.clk += (uint32_t)dma;
        }
        else if (S.line >= first && S.line < last && draw) { const int y = S.line - top; if (y >= 0 && y < 240) { memset(lr, 0, 160); while (shown < y) memset(H->line(shown++), 0, 640); show(y); shown = y + 1; } }
        if (dli) r6.nmi = 1;
        RUN(end); S.wsync &= ~1; S.l0 = end;
        if (type & 0x41) { pokey_run(&S.pk, 114, &psum); pcyc += 114; } else S.pk.cyc += 114;
        for (int i = 0; i < 2; i++)
        {
            const int v = ts_sample(); ts_acc += (uint32_t)v; ts_n++; ts_ph += 44100;
            if (ts_ph >= 31440) { int32_t o = (int32_t)(ts_acc * 800 / ts_n); if (pcyc) { o += psum * 400 / pcyc; psum = pcyc = 0; } while (ts_ph >= 31440) { ts_ph -= 31440; if (nau < HC_MAX_SAMPLES) { au[2 * nau] = au[2 * nau + 1] = (int16_t)(o > 32767 ? 32767 : o); nau++; } } ts_acc = ts_n = 0; }
        }
    }
    if (draw) while (shown < 240) memset(H->line(shown++), 0, 640);
    return nau;
}
void hc_canvas(int *w, int *h) { *w = 320; *h = 240; }
void hc_keys(const uint8_t r[16]) { rows[0] = r[0]; }
void hc_pads(uint32_t a, uint32_t b) { pads[0] = a; pads[1] = b; }
int hc_typing(void) { return 0; } int hc_disk_dirty(void) { return 0; } void hc_disk_clean(void) {} const uint8_t *hc_disk(uint32_t *n) { *n = 0; return NULL; } const char *hc_insert(uint8_t *d, uint32_t n) { return "No drive"; } int hc_disk_led(void) { return 0; } uint8_t *hc_battery(uint32_t *n) { *n = 0; return NULL; }
int hc_state(hc_state_fn fn, void *ctx, int loading) { if (!fn(ctx, &S, sizeof S) || !fn(ctx, &r6, sizeof r6) || !fn(ctx, &ts, sizeof ts)) return 0; if (loading) banks(); return 1; }
