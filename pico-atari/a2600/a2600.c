/*
 * Atari 2600: TIA drawn up to each write to it, RIOT, and the cartridges'
 * ways of having more than 4 KB.
 */
#include <string.h>
#include <stdlib.h>
#include "../core/machine.h"
#include "../core/gr_port.h"
#include "../core/tiasnd.h"
const char hc_name[] = "pico-Atari2600"; const char hc_extensions[] = ".a26 .bin .zip";
extern const unsigned char atari_ntsc[768];
static const hc_host_t *H; static uint8_t *rom; static uint32_t romsize; static uint16_t pal[128];

/* --- the state ------------------------------------------------------------------------- */
enum { T_4K, T_F8, T_F6, T_F4, T_FA, T_E0, T_3F, T_FE, T_E7, T_DPC, T_CV, T_UA, T_EF, T_F0 };
static struct
{
    uint32_t cyc, l0; /* cycles; where the line started */
    int line, drawn;  /* pixels of the line that are done */
    uint8_t ram[128], xram[2048], sc;
    /* RIOT */
    uint8_t swa, swacnt, swb, swbcnt, tval, tshift, bus; uint32_t t0; uint8_t tinst;
    /* TIA */
    uint8_t vsync, vblank, nusiz[2], colup[2], colupf, colubk, ctrlpf, refp[2], hm[5], vdel[3], grpn[2], grpo[2], enam[2], enbn, enbo, resmp[2], comb, combn, hck;
    uint32_t pf; int16_t pos[5]; uint8_t sup[5]; uint16_t cx; uint32_t dump0;
    /* cartridge */
    uint8_t type, bank, fe, seg[4], e7ram;
    uint8_t top[8], bot[8], flag[8], music[3], rnd; uint16_t cnt[8]; uint32_t mt;
} S;
static const uint8_t *page[16]; /* 256 bytes each, what the CPU sees of the ROM */
static uint8_t lb[160]; static uint16_t cxt[64]; static uint8_t ended; static int y0, lines, vis; static uint32_t pads[2]; static uint8_t rows[2]; static int16_t *au; static int nau; static uint8_t padpos[4];
static int s_first, s_last, s_top = 18, s_pal;

/* --- the picture ------------------------------------------------------------------------- */
#define M_P0 1
#define M_M0 2
#define M_P1 4
#define M_M1 8
#define M_BL 16
#define M_PF 32
static uint8_t ob[160 + 40]; static uint8_t pri[2][64]; /* which colour: 0 bk 1 pf 2 p0 3 p1 */
static const uint8_t cp[8][3] = {{0}, {16}, {32}, {16, 32}, {64}, {0}, {32, 64}, {0}}; static const uint8_t ncp[8] = {0, 1, 1, 2, 1, 0, 2, 0};
static inline uint8_t rev8(uint8_t b) { b = (uint8_t)((b & 0xf0) >> 4 | (b & 15) << 4); b = (uint8_t)((b & 0xcc) >> 2 | (b & 0x33) << 2); return (uint8_t)((b & 0xaa) >> 1 | (b & 0x55) << 1); }
static inline void GR_HOT(span)(int x, int w, int a, int b, uint8_t m)
{
    if (x >= 160) x -= 160;
    for (int i = 0; i < w; i++) { int p = x + i; if (p >= 160) p -= 160; if (p >= a && p < b) ob[p] |= m; }
}
static void GR_HOT(player)(int k, int a, int b)
{
    uint8_t g = S.vdel[k] ? S.grpo[k] : S.grpn[k]; if (!g) return; if (S.refp[k]) g = rev8(g);
    const int n = S.nusiz[k] & 7, sz = n == 5 ? 2 : n == 7 ? 4 : 1; const uint8_t m = k ? M_P1 : M_P0;
    for (int c = S.sup[k] ? 1 : 0; c <= ncp[n]; c++)
    {
        int x = S.pos[k] + (c ? cp[n][c - 1] : 0) + (sz > 1); if (x >= 160) x -= 160;
        if (x + 8 * sz <= 160 && (x >= b || x + 8 * sz <= a)) continue;
        for (int i = 0; i < 8; i++) if (g & (0x80 >> i)) for (int q = 0; q < sz; q++) { int p = x + i * sz + q; if (p >= 160) p -= 160; if (p >= a && p < b) ob[p] |= m; }
    }
}
static void GR_HOT(missile)(int k, int a, int b)
{
    if (!S.enam[k] || S.resmp[k]) return; const int n = S.nusiz[k] & 7, w = 1 << ((S.nusiz[k] >> 4) & 3);
    for (int c = S.sup[2 + k] ? 1 : 0; c <= ncp[n]; c++) span(S.pos[2 + k] + (c ? cp[n][c - 1] : 0), w, a, b, k ? M_M1 : M_M0);
}
static void GR_HOT(draw_to)(int clock) /* colour clocks from the start of the line */
{
    int a = S.drawn, b = clock - 68; if (b > 160) b = 160; if (b <= a) return; S.drawn = b;
    if (S.vblank & 2) { memset(lb + a, 0, (size_t)(b - a)); return; }
    memset(ob + a, 0, (size_t)(b - a));
    if (S.pf) for (int c = a >> 2; c < 40 && c * 4 < b; c++)
    {
        const int i = c < 20 ? c : (S.ctrlpf & 1) ? 39 - c : c - 20;
        if (S.pf >> i & 1) for (int p = c * 4; p < c * 4 + 4; p++) if (p >= a && p < b) ob[p] |= M_PF;
    }
    if (S.vdel[2] ? S.enbo : S.enbn) span(S.pos[4], 1 << ((S.ctrlpf >> 4) & 3), a, b, M_BL);
    missile(0, a, b); missile(1, a, b); player(0, a, b); player(1, a, b);
    const uint8_t *pr = pri[(S.ctrlpf >> 2) & 1]; const int score = (S.ctrlpf & 6) == 2; uint8_t col[4] = {S.colubk, S.colupf, S.colup[0], S.colup[1]}; uint16_t cx = 0;
    for (int x = a; x < b; x++)
    {
        const uint8_t m = ob[x]; if (!m) { lb[x] = col[0]; continue; }
        cx |= cxt[m]; uint8_t q = pr[m]; if (score && q == 1 && (m & M_PF)) q = x < 80 ? 2 : 3; lb[x] = col[q];
    }
    if (a < 8 && S.comb) for (int x = a; x < 8 && x < b; x++) lb[x] = 0;
    S.cx |= cx;
}
static void tables(void)
{
    for (int m = 0; m < 64; m++)
    {
        const int p0 = m & 3, p1 = m & 12, pf = m & 48;
        pri[0][m] = p0 ? 2 : p1 ? 3 : pf ? 1 : 0; pri[1][m] = pf ? 1 : p0 ? 2 : p1 ? 3 : 0;
        uint16_t c = 0;
#define CX(A, B, bit) if ((m & (A)) && (m & (B))) c |= 1 << bit
        CX(M_M0, M_P1, 0); CX(M_M0, M_P0, 1); CX(M_M1, M_P0, 2); CX(M_M1, M_P1, 3); CX(M_P0, M_PF, 4); CX(M_P0, M_BL, 5); CX(M_P1, M_PF, 6); CX(M_P1, M_BL, 7);
        CX(M_M0, M_PF, 8); CX(M_M0, M_BL, 9); CX(M_M1, M_PF, 10); CX(M_M1, M_BL, 11); CX(M_BL, M_PF, 12); CX(M_P0, M_P1, 13); CX(M_M0, M_M1, 14); cxt[m] = c;
    }
}
static void sound(void)
{
    for (int i = 0; i < 2; i++)
    {
        const int v = ts_sample(); ts_acc += (uint32_t)v; ts_n++; ts_ph += 44100;
        while (ts_ph >= 31440) { ts_ph -= 31440; if (nau < HC_MAX_SAMPLES) { const int16_t o = (int16_t)((int)(ts_n ? ts_acc / ts_n : (uint32_t)v) * 800); au[2 * nau] = au[2 * nau + 1] = o; nau++; } if (ts_ph < 31440) ts_acc = ts_n = 0; }
    }
}
static int s_draw;
static void GR_HOT(endline)(void)
{
    draw_to(228); S.l0 += 76; S.drawn = 0; if (S.combn) S.hck = 0; S.comb = S.combn; S.combn = 0; memset(S.sup, 0, sizeof S.sup); sound();
    const int y = S.line - s_top;
    if (y >= 0 && y < 240 && s_draw) { uint16_t *d = H->line(y); for (int x = 0; x < 160; x++) { const uint16_t c = pal[lb[x] >> 1]; d[2 * x] = d[2 * x + 1] = c; } vis = y + 1; }
    if (!(S.vblank & 2)) { if (s_first < 0) s_first = S.line; s_last = S.line; }
    if (++S.line >= 330) ended = 1;
}
static inline void lines_up(void) { while (S.cyc - S.l0 >= 76) endline(); }

/* --- writes to the TIA --------------------------------------------------------------------- */
static void moved(int k, int pulses, int late) { int p = S.pos[k] + (late ? 0 : 8) - pulses; p %= 160; if (p < 0) p += 160; S.pos[k] = (int16_t)p; }
static void hmove(int clock)
{
    if (clock >= 225) { S.combn = 1; clock = 0; } /* in the last cycle: the next line's */
    const int late = clock >= 68;
    for (int k = 0; k < 5; k++)
    {
        const int n = (S.hm[k] >> 4) ^ 8; int c = 0;
        for (int i = 0; i < n; i++) { const int t = clock + 6 + 4 * i; if (late ? t >= 228 && t < 296 : t < 76) c++; }
        if (late && clock + 6 < 228 && c == 0) continue; moved(k, c, late);
    }
    if (!late && !S.combn) { S.comb = 1; S.hck = (uint8_t)clock; }
}
/* where an object goes when it is reset before the picture starts: with an
 * HMOVE on this line its counter starts 8 clocks later, less the pulses still to come */
static int early(int k, int ck, int x) { if (!S.comb) return x; const int n = (S.hm[k] >> 4) ^ 8; int c = 0; for (int i = 0; i < n; i++) { const int t = S.hck + 6 + 4 * i; if (t > ck && t < 76) c++; } x += 8 - c; return x < 0 ? x + 160 : x; }
static void GR_HOT(tia_w)(int r, uint8_t d)
{
    lines_up(); const int ck = (int)(S.cyc - S.l0) * 3; static const uint8_t pfd[4] = {4, 5, 2, 3}; int x;
    switch (r)
    {
    case 0x00: if (S.vsync && !(d & 2)) { S.line = 0; } if (!S.vsync && (d & 2) && S.line > 200) ended = 1; S.vsync = d & 2; break;
    case 0x01: draw_to(ck + 1); if ((S.vblank & 0x80) && !(d & 0x80)) S.dump0 = S.cyc; S.vblank = d; break;
    case 0x02: if (S.cyc != S.l0) S.cyc = S.l0 + 76; break;
    case 0x04: case 0x05: draw_to(ck + 8); S.nusiz[r & 1] = d; break;
    case 0x06: case 0x07: draw_to(ck); S.colup[r & 1] = d; break; case 0x08: draw_to(ck); S.colupf = d; break; case 0x09: draw_to(ck); S.colubk = d; break;
    case 0x0a: draw_to(ck + 1); S.ctrlpf = d; break; case 0x0b: case 0x0c: draw_to(ck + 1); S.refp[r - 0x0b] = d & 8; break;
    case 0x0d: draw_to(ck + pfd[(ck / 3) & 3]); S.pf = (S.pf & ~0xfu) | d >> 4; break;
    case 0x0e: draw_to(ck + pfd[(ck / 3) & 3]); S.pf = (S.pf & ~0xff0u) | (uint32_t)rev8(d) << 4; break;
    case 0x0f: draw_to(ck + pfd[(ck / 3) & 3]); S.pf = (S.pf & ~0xff000u) | (uint32_t)d << 12; break;
    case 0x10: case 0x11: draw_to(ck); x = ck < (S.comb ? 76 : 68) ? early(r - 0x10, ck, 3) : (ck - 68 + 5) % 160; if (S.pos[r - 0x10] != x) S.sup[r - 0x10] = ck >= 68; S.pos[r - 0x10] = (int16_t)x; break;
    case 0x12: case 0x13: case 0x14: draw_to(ck); x = ck < (S.comb ? 76 : 68) ? early(r - 0x10, ck, 2) : (ck - 68 + 4) % 160; S.pos[r - 0x10] = (int16_t)x; if (r != 0x14) S.sup[r - 0x10] = ck >= 68; break;
    case 0x15: case 0x16: ts.c[r - 0x15] = d & 15; break; case 0x17: case 0x18: ts.f[r - 0x17] = d & 31; break; case 0x19: case 0x1a: ts.v[r - 0x19] = d & 15; break;
    case 0x1b: draw_to(ck + 1); S.grpn[0] = d; S.grpo[1] = S.grpn[1]; break;
    case 0x1c: draw_to(ck + 1); S.grpn[1] = d; S.grpo[0] = S.grpn[0]; S.enbo = S.enbn; break;
    case 0x1d: case 0x1e: draw_to(ck + 1); S.enam[r - 0x1d] = d & 2; break; case 0x1f: draw_to(ck + 1); S.enbn = d & 2; break;
    case 0x20: case 0x21: case 0x22: case 0x23: case 0x24: S.hm[r - 0x20] = d & 0xf0; break;
    case 0x25: case 0x26: case 0x27: draw_to(ck); S.vdel[r - 0x25] = d & 1; break;
    case 0x28: case 0x29: draw_to(ck); { const int k = r - 0x28, n = S.nusiz[k] & 7; if (S.resmp[k] && !(d & 2)) S.pos[2 + k] = (int16_t)((S.pos[k] + (n == 5 ? 8 : n == 7 ? 16 : 4)) % 160); S.resmp[k] = d & 2; } break;
    case 0x2a: draw_to(ck); hmove(ck); break; case 0x2b: memset(S.hm, 0, 5); break; case 0x2c: draw_to(ck); S.cx = 0; break;
    }
}
static int paddle(int k) { if (S.vblank & 0x80) return 0; return S.cyc - S.dump0 > (uint32_t)(300 + (255 - padpos[k]) * 100); }
static uint8_t tia_r(int r)
{
    static const uint8_t cb[8] = {0, 2, 4, 6, 8, 10, 12, 13}; uint8_t v = 0;
    lines_up(); draw_to((int)(S.cyc - S.l0) * 3); r &= 15;
    if (r == 6) v = (uint8_t)((S.cx >> 12 & 1) << 7); else if (r == 7) v = (uint8_t)((S.cx >> 13 & 1) << 7 | (S.cx >> 14 & 1) << 6);
    else if (r < 6) v = (uint8_t)((S.cx >> cb[r] & 1) << 7 | (S.cx >> (cb[r] + 1) & 1) << 6);
    else if (r < 12) { if (hc_optval[0]) v = paddle(r - 8) ? 0x80 : 0; else v = 0x80; }
    else if (r < 14) v = !hc_optval[0] && (pads[r - 12] & HC_A) ? 0 : 0x80;
    return (uint8_t)(v | (S.bus & 0x3f));
}

/* --- RIOT ------------------------------------------------------------------------------------ */
static uint8_t riot_r(int a)
{
    if (a & 4)
    {
        if (a & 1) { const uint32_t e = S.cyc - S.t0; return e > ((uint32_t)S.tval + 1) << S.tshift ? 0x80 : 0; }
        const uint32_t e = S.cyc - S.t0 - 1; const int32_t v = (int32_t)S.tval - (int32_t)(e >> S.tshift) - 1; if (v >= 0) return (uint8_t)v;
        return (uint8_t)(0xff - (e - ((uint32_t)S.tval << S.tshift)));
    }
    uint8_t in = 0xff;
    if ((a & 3) == 0)
    {
        if (hc_optval[0]) { if (pads[0] & HC_A) in &= 0x7f; if (pads[1] & HC_A) in &= 0xbf; }
        else for (int k = 0; k < 2; k++) { const uint32_t p = pads[k]; const int s = k ? 0 : 4; if (p & HC_UP) in &= ~(1 << s); if (p & HC_DOWN) in &= ~(2 << s); if (p & HC_LEFT) in &= ~(4 << s); if (p & HC_RIGHT) in &= ~(8 << s); }
        return (uint8_t)((in & ~S.swacnt) | (S.swa & S.swacnt));
    }
    if ((a & 3) == 1) return S.swacnt; if ((a & 3) == 3) return S.swbcnt;
    in = 0x3f; if (rows[0] & 1) in &= ~1; if (rows[0] & 2) in &= ~2; if (!hc_optval[1]) in &= ~8; if (hc_optval[2]) in |= 0x40; if (hc_optval[3]) in |= 0x80; return in;
}
static void riot_w(int a, uint8_t d)
{
    static const uint8_t sh[4] = {0, 3, 6, 10};
    if (a & 4) { if (a & 0x10) { S.tval = d; S.tshift = sh[a & 3]; S.t0 = S.cyc; } return; }
    switch (a & 3) { case 0: S.swa = d; break; case 1: S.swacnt = d; break; case 2: S.swb = d; break; default: S.swbcnt = d; }
}

/* --- cartridges -------------------------------------------------------------------------------- */
static void seg4(int bank) { S.bank = (uint8_t)bank; const uint32_t b = ((uint32_t)bank << 12) % romsize; for (int i = 0; i < 16; i++) page[i] = rom + (b + i * 256) % romsize; }
static void put(int first, int n, uint32_t at) { for (int i = 0; i < n; i++) page[first + i] = rom + (at + i * 256) % romsize; }
static void e7(int b) { S.bank = (uint8_t)b; put(0, 8, (uint32_t)b * 2048); put(8, 8, romsize - 2048); }
static void remap(void)
{
    switch (S.type)
    {
    case T_E0: for (int k = 0; k < 4; k++) put(k * 4, 4, (uint32_t)(k == 3 ? 7 : S.seg[k]) * 1024); break;
    case T_3F: put(0, 8, (uint32_t)S.bank * 2048); put(8, 8, romsize - 2048); break; case T_E7: e7(S.bank); break;
    case T_CV: put(0, 16, 0); put(8, 8, 0); break; default: seg4(S.bank);
    }
}
static void dpc_music(void)
{
    const uint32_t n = (S.cyc - S.mt) / 60; if (!n) return; S.mt += n * 60; /* its own oscillator, near 20 kHz */
    for (int k = 5; k < 8; k++) if (S.music[k - 5])
    {
        const int t = S.top[k] + 1; int lo = S.cnt[k] & 0xff; if (S.top[k]) { lo -= (int)(n % (uint32_t)t); if (lo < 0) lo += t; } else lo = 0;
        if (lo <= S.bot[k]) S.flag[k] = 0; else if (lo <= S.top[k]) S.flag[k] = 0xff; S.cnt[k] = (uint16_t)((S.cnt[k] & 0x700) | lo);
    }
}
static uint8_t dpc_r(int a)
{
    const int i = a & 7, f = (a >> 3) & 7; uint8_t r = 0; const uint8_t *g = rom + 8192;
    if ((S.cnt[i] & 0xff) == S.top[i]) S.flag[i] = 0xff; else if ((S.cnt[i] & 0xff) == S.bot[i]) S.flag[i] = 0;
    const uint8_t d = g[2047 - (S.cnt[i] & 0x7ff)] & S.flag[i];
    switch (f)
    {
    case 0: if (i < 4) { static const uint8_t t[16] = {1, 0, 0, 1, 0, 1, 1, 0, 0, 1, 1, 0, 1, 0, 0, 1}; const uint8_t b = t[(S.rnd >> 3 & 7) | (S.rnd & 0x80 ? 8 : 0)]; S.rnd = (uint8_t)(S.rnd << 1 | b); r = S.rnd; }
        else { static const uint8_t am[8] = {0, 4, 5, 9, 6, 10, 11, 15}; dpc_music(); r = am[(S.music[0] && S.flag[5] ? 1 : 0) | (S.music[1] && S.flag[6] ? 2 : 0) | (S.music[2] && S.flag[7] ? 4 : 0)]; } break;
    case 1: r = g[2047 - (S.cnt[i] & 0x7ff)]; break; case 2: r = d; break; case 3: r = (uint8_t)(d >> 4 | d << 4); break; case 4: r = rev8(d); break;
    case 5: r = (uint8_t)(d >> 1 | d << 7); break; case 6: r = (uint8_t)(d << 1 | d >> 7); break; default: r = S.flag[i]; break;
    }
    if (i < 5 || !S.music[i - 5]) S.cnt[i] = (S.cnt[i] - 1) & 0x7ff; return r;
}
static void dpc_w(int a, uint8_t v)
{
    const int i = a & 7;
    switch ((a >> 3) & 7)
    {
    case 0: S.top[i] = v; S.flag[i] = 0; break; case 1: S.bot[i] = v; break;
    case 2: S.cnt[i] = (uint16_t)((S.cnt[i] & 0x700) | (i >= 5 && S.music[i - 5] ? S.top[i] : v)); break;
    case 3: S.cnt[i] = (uint16_t)((v & 7) << 8 | (S.cnt[i] & 0xff)); if (i >= 5) S.music[i - 5] = v & 0x10; break; case 6: S.rnd = 1; break;
    }
}
static uint8_t GR_HOT(cart)(int a, uint8_t d, int wr) /* a: 12 bits */
{
    if (S.sc && a < 0x100) { if (wr) { if (a < 0x80) S.xram[a] = d; return d; } if (a >= 0x80) return S.xram[a & 0x7f]; S.xram[a] = S.bus; return S.bus; }
    switch (S.type)
    {
    case T_F8: if (a == 0xff8 || a == 0xff9) seg4(a - 0xff8); break; case T_F6: if (a >= 0xff6 && a <= 0xff9) seg4(a - 0xff6); break;
    case T_F4: if (a >= 0xff4 && a <= 0xffb) seg4(a - 0xff4); break; case T_F0: if (a == 0xff0) seg4((S.bank + 1) & 15); break;
    case T_EF: if (a >= 0xfe0 && a <= 0xfef) seg4(a - 0xfe0); break;
    case T_FA: if (a < 0x200) { if (a < 0x100) S.xram[a] = wr ? d : S.bus; return S.xram[a & 0xff]; } if (a >= 0xff8 && a <= 0xffa) seg4(a - 0xff8); break;
    case T_E0: if (a >= 0xfe0 && a < 0xff8) { const int k = (a >> 3) & 3; S.seg[k] = a & 7; put(k * 4, 4, (uint32_t)(a & 7) * 1024); } break;
    case T_E7:
        if (a >= 0xfe0 && a <= 0xfe7) e7(a & 7); else if (a >= 0xfe8 && a <= 0xfeb) S.e7ram = a & 3;
        if (S.bank == 7 && a < 0x800) { if (a < 0x400) S.xram[1024 + a] = wr ? d : S.bus; return S.xram[1024 + (a & 0x3ff)]; }
        if (a >= 0x800 && a < 0xa00) { uint8_t *m = S.xram + S.e7ram * 256 + (a & 0xff); if (a < 0x900) *m = wr ? d : S.bus; return *m; } break;
    case T_DPC: if (a < 0x40) return wr ? d : dpc_r(a); if (a < 0x80) { if (wr) dpc_w(a, d); return d; } if (a == 0xff8 || a == 0xff9) seg4(a - 0xff8); break;
    case T_CV: if (a < 0x400) return S.xram[a]; if (a < 0x800) { S.xram[a & 0x3ff] = wr ? d : S.bus; return S.xram[a & 0x3ff]; } break;
    }
    return page[a >> 8][a & 0xff];
}

/* --- the bus ------------------------------------------------------------------------------------- */
#define A6502_HOT(f) GR_HOT(f)
static inline uint8_t RD(uint16_t a)
{
    S.cyc++; uint8_t v;
    if (a & 0x1000) { v = cart(a & 0xfff, 0, 0); if (S.fe) { S.fe = 0; seg4(v & 0x20 ? 0 : 1); } }
    else
    {
        if (!(a & 0x80)) v = tia_r(a); else if (!(a & 0x200)) v = S.ram[a & 0x7f]; else v = riot_r(a & 0x1f);
        if (S.type == T_FE) { if (S.fe) seg4(v & 0x20 ? 0 : 1); S.fe = (a & 0x1fff) == 0x1fe; } else if (S.type == T_UA) { if ((a & 0x1260) == 0x220) seg4(0); else if ((a & 0x1260) == 0x240) seg4(1); }
    }
    return S.bus = v;
}
static inline void WR(uint16_t a, uint8_t d)
{
    S.cyc++; S.bus = d;
    if (a & 0x1000) { cart(a & 0xfff, d, 1); return; }
    if (S.type == T_FE) { if (S.fe) { S.fe = 0; seg4(d & 0x20 ? 0 : 1); } S.fe = (a & 0x1fff) == 0x1fe; }
    else if (S.type == T_UA) { if ((a & 0x1260) == 0x220) seg4(0); else if ((a & 0x1260) == 0x240) seg4(1); }
    if (!(a & 0x80)) { if (S.type == T_3F && a < 0x40) { S.bank = (uint8_t)(d % (romsize / 2048)); put(0, 8, (uint32_t)S.bank * 2048); } tia_w(a & 0x3f, d); }
    else if (!(a & 0x200)) S.ram[a & 0x7f] = d; else riot_w(a & 0x1f, d);
}
#include "../core/a6502.h"

/* --- what kind of cartridge ------------------------------------------------------------------------ */
static int has(const char *sig, int n, int times) { int k = 0; for (uint32_t i = 0; i + (uint32_t)n <= romsize; i++) if (!memcmp(rom + i, sig, (size_t)n) && ++k >= times) return 1; return 0; }
static int superchip(void) { for (uint32_t b = 0; b < romsize; b += 4096) if (memcmp(rom + b, rom + b + 128, 128)) return 0; return 1; }
static int kind(void)
{
    static const char e0[8][4] = {"\x8d\xe0\x1f", "\x8d\xe0\x5f", "\x8d\xe9\xff", "\x0c\xe0\x1f", "\xad\xe0\x1f", "\xad\xe9\xff", "\xad\xed\xff", "\xad\xf3\xbf"}, e7s[7][4] = {"\xad\xe2\xff", "\xad\xe5\xff", "\xad\xe5\x1f", "\xad\xe7\x1f", "\x0c\xe7\x1f", "\x8d\xe7\xff", "\x8d\xe7\x1f"};
    S.sc = 0;
    if (romsize <= 4096) return has("\x9d\xff\xf3", 3, 1) || has("\x99\x00\xf4", 3, 1) ? T_CV : T_4K;
    if (romsize == 8192)
    {
        if (superchip()) { S.sc = 1; return T_F8; }
        for (int i = 0; i < 8; i++) if (has(e0[i], 3, 1)) return T_E0;
        if (has("\x20\x00\xd0\xc6\xc5", 5, 1) || has("\x20\xc3\xf8\xa5\x82", 5, 1) || has("\xd0\xfb\x20\x73\xfe", 5, 1) || has("\x20\x00\xf0\x84\xd6", 5, 1)) return T_FE;
        if (has("\x8d\x40\x02", 3, 1) || has("\xad\x40\x02", 3, 1) || has("\xbd\x1f\x02", 3, 1)) return T_UA;
        if (has("\x85\x3f", 2, 2) && !has("\xad\xf9\xff", 3, 1) && !has("\x8d\xf9\xff", 3, 1) && !has("\xad\xf9\x1f", 3, 1)) return T_3F; return T_F8;
    }
    if (romsize >= 10240 && romsize <= 10496) return T_DPC; if (romsize == 12288) return T_FA;
    if (romsize == 16384) { if (superchip()) { S.sc = 1; return T_F6; } for (int i = 0; i < 7; i++) if (has(e7s[i], 3, 1)) return T_E7; return has("\x85\x3f", 2, 2) ? T_3F : T_F6; }
    if (romsize == 32768) { if (superchip()) { S.sc = 1; return T_F4; } return has("\x85\x3f", 2, 2) ? T_3F : T_F4; }
    if (romsize == 65536) { if (has("\x0c\xe0\xff", 3, 1) || has("\xad\xe0\xff", 3, 1) || has("\x0c\xe0\x1f", 3, 1) || has("\xad\xe0\x1f", 3, 1)) { S.sc = superchip(); return T_EF; } return has("\x85\x3f", 2, 2) ? T_3F : T_F0; }
    return T_3F;
}

/* --- what main.cpp calls ---------------------------------------------------------------------------- */
static const char *const n_ctl[] = {"Joystick", "Paddles"}, *const n_col[] = {"B/W", "Color"}, *const n_dif[] = {"B, easy", "A, hard"};
const hc_option_t hc_options[] = {{"Controller", "Paddles: left and right turn them", 2, n_ctl, 0, 0}, {"TV type switch", "", 2, n_col, 1, 0}, {"Left difficulty", "", 2, n_dif, 0, 0}, {"Right difficulty", "", 2, n_dif, 0, 0}};
const int hc_noptions = 4; int hc_optval[4] = {0, 1, 0, 0};
const hc_key_t hc_keylist[] = {{"Reset", 0, 0, 0x3a}, {"Select", 0, 1, 0x3b}}; const int hc_nkeys = 2; const uint8_t hc_hid_shift = 0xff, hc_hid_ctrl = 0xff, hc_hid_graph = 0xff;
const uint8_t hc_osk[] = {1, 0, 0xff, 0xfe}; const uint8_t hc_osk_shift = 0xfd;
void hc_init(const hc_host_t *h) { static hc_host_t c; c = *h; H = &c; tables(); ts_init(); for (int i = 0; i < 128; i++) pal[i] = h->rgb(atari_ntsc[i * 6], atari_ntsc[i * 6 + 1], atari_ntsc[i * 6 + 2]); }
void hc_reset(void) { memset(&S, 0, sizeof S); memset(&ts, 0, sizeof ts); S.type = (uint8_t)kind();
#ifdef HOST_DEBUG
    { extern int printf(const char *, ...); printf("cartridge kind %d\n", S.type); }
#endif
    S.rnd = 1; S.tshift = 10; S.tval = 0x40; S.seg[0] = 4; S.seg[1] = 5; S.seg[2] = 6; S.bank = (uint8_t)(S.type == T_F8 || S.type == T_DPC || S.type == T_FE ? (S.type == T_FE ? 0 : 1) : 0); remap(); r6_reset(); }
const char *hc_start(const char *path, uint8_t *data, uint32_t size) { if (size < 1024 || size > 524288) return "Not an Atari 2600 cartridge"; rom = data; romsize = size; if (size > 10496 || size < 10240) romsize = size & ~1023u; memset(padpos, 128, 4); s_top = 18; hc_reset(); return NULL; }
void hc_stop(void) {}
int hc_fps(void) { return s_pal ? 50 : 60; }
int hc_frame(int draw, int16_t *audio)
{
    au = audio; nau = 0; ended = 0; vis = 0; s_draw = draw; s_first = -1; s_last = 0;
    for (int k = 0; k < 2; k++) { int v = padpos[k] + (pads[k] & HC_RIGHT ? 4 : 0) - (pads[k] & HC_LEFT ? 4 : 0); padpos[k] = (uint8_t)(v < 0 ? 0 : v > 255 ? 255 : v); }
    while (!ended) { r6_step(); lines_up(); if (r6.jam) { S.cyc = S.l0 + 76; lines_up(); } }
    const int n = S.line; if (draw) for (int y = vis; y < 240; y++) memset(H->line(y), 0, 640);
    s_pal = n > 290; if (s_first >= 0 && s_last > s_first + 100) { int t = (s_first + s_last - 239) / 2; if (t < 0) t = 0; if (t > s_top + 6 || t < s_top - 6) s_top = t; }
    if (n >= 330) S.line = 0; return nau;
}
void hc_canvas(int *w, int *h) { *w = 320; *h = 240; }
void hc_keys(const uint8_t r[16]) { rows[0] = r[0]; }
void hc_pads(uint32_t a, uint32_t b) { pads[0] = a; pads[1] = b; }
int hc_typing(void) { return 0; } int hc_disk_dirty(void) { return 0; } void hc_disk_clean(void) {} const uint8_t *hc_disk(uint32_t *n) { *n = 0; return NULL; } const char *hc_insert(uint8_t *d, uint32_t n) { return "No drive"; } int hc_disk_led(void) { return 0; } uint8_t *hc_battery(uint32_t *n) { *n = 0; return NULL; }
int hc_state(hc_state_fn fn, void *ctx, int loading) { if (!fn(ctx, &S, sizeof S) || !fn(ctx, &r6, sizeof r6) || !fn(ctx, &ts, sizeof ts)) return 0; if (loading) remap(); return 1; }
