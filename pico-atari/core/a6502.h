/*
 * The 6502 of the Atari consoles, every access to the bus in its cycle (the
 * ones that throw away what they read too). Included by each console after it
 * has defined, for its own bus:
 *   static inline uint8_t RD(uint16_t a);          one cycle
 *   static inline void WR(uint16_t a, uint8_t d);  one cycle
 */
#include <stdint.h>
#ifndef R6_DECLARED
static struct { uint16_t pc; uint8_t a, x, y, s, c, v, d, i; uint8_t nz_n, nz_z; uint8_t nmi, irq, jam; } r6;
#endif
#define SETNZ(q) (r6.nz_n = r6.nz_z = (uint8_t)(q))
static inline uint8_t r6_p(void) { return (uint8_t)((r6.nz_n & 0x80) | (r6.v ? 0x40 : 0) | 0x20 | (r6.d ? 8 : 0) | (r6.i ? 4 : 0) | (r6.nz_z ? 0 : 2) | (r6.c ? 1 : 0)); }
static inline void r6_setp(uint8_t p) { r6.nz_n = p & 0x80; r6.nz_z = !(p & 2); r6.v = (p >> 6) & 1; r6.d = (p >> 3) & 1; r6.i = (p >> 2) & 1; r6.c = p & 1; }
static void r6_reset(void) { r6.s = 0xfd; r6.i = 1; r6.d = 0; r6.nmi = r6.irq = r6.jam = 0; uint16_t v = RD(0xfffc); r6.pc = (uint16_t)(v | RD(0xfffd) << 8); }
#define PUSH(q) WR((uint16_t)(0x100 | r6.s--), (uint8_t)(q))
#define PULL() RD((uint16_t)(0x100 | ++r6.s))
#define FE() RD(r6.pc++)
static inline uint16_t am_zpi(uint8_t k) { uint8_t t = FE(); RD(t); return (uint8_t)(t + k); }
static inline uint16_t am_abs(void) { uint16_t l = FE(); return (uint16_t)(l | FE() << 8); }
static inline uint16_t am_absi(uint8_t k, int always) { uint16_t b = am_abs(), e = (uint16_t)(b + k); if (always || ((b ^ e) & 0xff00)) RD((uint16_t)((b & 0xff00) | (e & 0xff))); return e; }
static inline uint16_t am_inx(void) { uint8_t t = FE(); RD(t); t = (uint8_t)(t + r6.x); uint16_t l = RD(t); return (uint16_t)(l | RD((uint8_t)(t + 1)) << 8); }
static inline uint16_t am_iny(int always) { uint8_t t = FE(); uint16_t b = RD(t); b |= (uint16_t)(RD((uint8_t)(t + 1)) << 8); uint16_t e = (uint16_t)(b + r6.y); if (always || ((b ^ e) & 0xff00)) RD((uint16_t)((b & 0xff00) | (e & 0xff))); return e; }
static inline void o_adc(uint8_t m)
{
    if (!r6.d) { unsigned t = r6.a + m + r6.c; r6.v = (~(r6.a ^ m) & (r6.a ^ t) & 0x80) != 0; r6.c = t > 0xff; r6.a = (uint8_t)t; SETNZ(r6.a); return; }
    unsigned lo = (r6.a & 15) + (m & 15) + r6.c, hi = (r6.a & 0xf0) + (m & 0xf0); r6.nz_z = (uint8_t)(r6.a + m + r6.c);
    if (lo > 9) { hi += 0x10; lo += 6; }
    r6.nz_n = hi & 0x80; r6.v = (~(r6.a ^ m) & (r6.a ^ hi) & 0x80) != 0; if (hi > 0x90) hi += 0x60; r6.c = hi > 0xff; r6.a = (uint8_t)((lo & 15) | (hi & 0xf0));
}
static inline void o_sbc(uint8_t m)
{
    unsigned t = r6.a - m - !r6.c; uint8_t a0 = r6.a, c0 = r6.c; r6.v = ((a0 ^ m) & (a0 ^ t) & 0x80) != 0; SETNZ(t); r6.c = t < 0x100;
    if (!r6.d) { r6.a = (uint8_t)t; return; }
    int lo = (a0 & 15) - (m & 15) - !c0, hi = (a0 & 0xf0) - (m & 0xf0); if (lo & 0x10) { lo -= 6; hi -= 0x10; } if (hi & 0x100) hi -= 0x60; r6.a = (uint8_t)((lo & 15) | (hi & 0xf0));
}
static inline void o_cmp(uint8_t q, uint8_t m) { r6.c = q >= m; SETNZ(q - m); }
static inline void o_bit(uint8_t m) { r6.nz_n = m & 0x80; r6.v = (m >> 6) & 1; r6.nz_z = r6.a & m; }
static inline uint8_t o_asl(uint8_t m) { r6.c = m >> 7; m = (uint8_t)(m << 1); SETNZ(m); return m; }
static inline uint8_t o_lsr(uint8_t m) { r6.c = m & 1; m >>= 1; SETNZ(m); return m; }
static inline uint8_t o_rol(uint8_t m) { uint8_t c = r6.c; r6.c = m >> 7; m = (uint8_t)(m << 1 | c); SETNZ(m); return m; }
static inline uint8_t o_ror(uint8_t m) { uint8_t c = r6.c; r6.c = m & 1; m = (uint8_t)(m >> 1 | c << 7); SETNZ(m); return m; }
static inline uint8_t o_inc(uint8_t m) { m++; SETNZ(m); return m; }
static inline uint8_t o_dec(uint8_t m) { m--; SETNZ(m); return m; }
static inline uint8_t o_slo(uint8_t m) { m = o_asl(m); r6.a |= m; SETNZ(r6.a); return m; }
static inline uint8_t o_rla(uint8_t m) { m = o_rol(m); r6.a &= m; SETNZ(r6.a); return m; }
static inline uint8_t o_sre(uint8_t m) { m = o_lsr(m); r6.a ^= m; SETNZ(r6.a); return m; }
static inline uint8_t o_rra(uint8_t m) { m = o_ror(m); o_adc(m); return m; }
static inline uint8_t o_dcp(uint8_t m) { m--; o_cmp(r6.a, m); return m; }
static inline uint8_t o_isc(uint8_t m) { m++; o_sbc(m); return m; }
static void r6_int(uint16_t vec, int brk) { PUSH(r6.pc >> 8); PUSH(r6.pc); PUSH(brk ? r6_p() | 0x10 : r6_p() & ~0x10); r6.i = 1; uint16_t v = RD(vec); r6.pc = (uint16_t)(v | RD((uint16_t)(vec + 1)) << 8); }
#define RMW(ea, fn) { uint16_t e = ea; uint8_t m = RD(e); WR(e, m); WR(e, fn(m)); } break
#define BR(cond) { int8_t t = (int8_t)FE(); if (cond) { RD(r6.pc); uint16_t n = (uint16_t)(r6.pc + t); if ((n ^ r6.pc) & 0xff00) RD((uint16_t)((r6.pc & 0xff00) | (n & 0xff))); r6.pc = n; } } break
#define ALU(base, fn) \
    case base + 0x09: fn(FE()); break; case base + 0x05: fn(RD(FE())); break; case base + 0x15: fn(RD(am_zpi(r6.x))); break; \
    case base + 0x0d: fn(RD(am_abs())); break; case base + 0x1d: fn(RD(am_absi(r6.x, 0))); break; case base + 0x19: fn(RD(am_absi(r6.y, 0))); break; \
    case base + 0x01: fn(RD(am_inx())); break; case base + 0x11: fn(RD(am_iny(0))); break;
#define ILL(base, fn) \
    case base + 0x07: RMW(FE(), fn); case base + 0x17: RMW(am_zpi(r6.x), fn); case base + 0x0f: RMW(am_abs(), fn); case base + 0x1f: RMW(am_absi(r6.x, 1), fn); \
    case base + 0x1b: RMW(am_absi(r6.y, 1), fn); case base + 0x03: RMW(am_inx(), fn); case base + 0x13: RMW(am_iny(1), fn);
#define SHF(base, fn) \
    case base + 0x0a: RD(r6.pc); r6.a = fn(r6.a); break; case base + 0x06: RMW(FE(), fn); case base + 0x16: RMW(am_zpi(r6.x), fn); case base + 0x0e: RMW(am_abs(), fn); case base + 0x1e: RMW(am_absi(r6.x, 1), fn);
#define A_ORA(q) (r6.a |= (q), SETNZ(r6.a))
#define A_AND(q) (r6.a &= (q), SETNZ(r6.a))
#define A_EOR(q) (r6.a ^= (q), SETNZ(r6.a))
#define A_CMP(q) o_cmp(r6.a, q)
#define A_LDA(q) (r6.a = (q), SETNZ(r6.a))
#define A_LAX(q) (r6.a = r6.x = (q), SETNZ(r6.a))
static void A6502_HOT(r6_step)(void)
{
    if (r6.nmi) { r6.nmi = 0; RD(r6.pc); RD(r6.pc); r6_int(0xfffa, 0); return; }
    if (r6.irq && !r6.i) { RD(r6.pc); RD(r6.pc); r6_int(0xfffe, 0); return; }
    switch (FE())
    {
    ALU(0x00, A_ORA) ALU(0x20, A_AND) ALU(0x40, A_EOR) ALU(0x60, o_adc) ALU(0xa0, A_LDA) ALU(0xc0, A_CMP) ALU(0xe0, o_sbc)
    SHF(0x00, o_asl) SHF(0x20, o_rol) SHF(0x40, o_lsr) SHF(0x60, o_ror)
    ILL(0x00, o_slo) ILL(0x20, o_rla) ILL(0x40, o_sre) ILL(0x60, o_rra) ILL(0xc0, o_dcp) ILL(0xe0, o_isc)
    case 0xe6: RMW(FE(), o_inc); case 0xf6: RMW(am_zpi(r6.x), o_inc); case 0xee: RMW(am_abs(), o_inc); case 0xfe: RMW(am_absi(r6.x, 1), o_inc);
    case 0xc6: RMW(FE(), o_dec); case 0xd6: RMW(am_zpi(r6.x), o_dec); case 0xce: RMW(am_abs(), o_dec); case 0xde: RMW(am_absi(r6.x, 1), o_dec);
    case 0x85: WR(FE(), r6.a); break; case 0x95: WR(am_zpi(r6.x), r6.a); break; case 0x8d: WR(am_abs(), r6.a); break; case 0x9d: WR(am_absi(r6.x, 1), r6.a); break;
    case 0x99: WR(am_absi(r6.y, 1), r6.a); break; case 0x81: WR(am_inx(), r6.a); break; case 0x91: WR(am_iny(1), r6.a); break;
    case 0x86: WR(FE(), r6.x); break; case 0x96: WR(am_zpi(r6.y), r6.x); break; case 0x8e: WR(am_abs(), r6.x); break;
    case 0x84: WR(FE(), r6.y); break; case 0x94: WR(am_zpi(r6.x), r6.y); break; case 0x8c: WR(am_abs(), r6.y); break;
    case 0x87: WR(FE(), r6.a & r6.x); break; case 0x97: WR(am_zpi(r6.y), r6.a & r6.x); break; case 0x8f: WR(am_abs(), r6.a & r6.x); break; case 0x83: WR(am_inx(), r6.a & r6.x); break;
    case 0xa2: SETNZ(r6.x = FE()); break; case 0xa6: SETNZ(r6.x = RD(FE())); break; case 0xb6: SETNZ(r6.x = RD(am_zpi(r6.y))); break; case 0xae: SETNZ(r6.x = RD(am_abs())); break; case 0xbe: SETNZ(r6.x = RD(am_absi(r6.y, 0))); break;
    case 0xa0: SETNZ(r6.y = FE()); break; case 0xa4: SETNZ(r6.y = RD(FE())); break; case 0xb4: SETNZ(r6.y = RD(am_zpi(r6.x))); break; case 0xac: SETNZ(r6.y = RD(am_abs())); break; case 0xbc: SETNZ(r6.y = RD(am_absi(r6.x, 0))); break;
    case 0xa7: A_LAX(RD(FE())); break; case 0xb7: A_LAX(RD(am_zpi(r6.y))); break; case 0xaf: A_LAX(RD(am_abs())); break; case 0xbf: A_LAX(RD(am_absi(r6.y, 0))); break; case 0xa3: A_LAX(RD(am_inx())); break; case 0xb3: A_LAX(RD(am_iny(0))); break; case 0xab: A_LAX(FE()); break;
    case 0xe0: o_cmp(r6.x, FE()); break; case 0xe4: o_cmp(r6.x, RD(FE())); break; case 0xec: o_cmp(r6.x, RD(am_abs())); break;
    case 0xc0: o_cmp(r6.y, FE()); break; case 0xc4: o_cmp(r6.y, RD(FE())); break; case 0xcc: o_cmp(r6.y, RD(am_abs())); break;
    case 0x24: o_bit(RD(FE())); break; case 0x2c: o_bit(RD(am_abs())); break;
    case 0x10: BR(!(r6.nz_n & 0x80)); case 0x30: BR(r6.nz_n & 0x80); case 0x50: BR(!r6.v); case 0x70: BR(r6.v); case 0x90: BR(!r6.c); case 0xb0: BR(r6.c); case 0xd0: BR(r6.nz_z); case 0xf0: BR(!r6.nz_z);
    case 0x18: RD(r6.pc); r6.c = 0; break; case 0x38: RD(r6.pc); r6.c = 1; break; case 0x58: RD(r6.pc); r6.i = 0; break; case 0x78: RD(r6.pc); r6.i = 1; break;
    case 0xb8: RD(r6.pc); r6.v = 0; break; case 0xd8: RD(r6.pc); r6.d = 0; break; case 0xf8: RD(r6.pc); r6.d = 1; break;
    case 0xaa: RD(r6.pc); SETNZ(r6.x = r6.a); break; case 0x8a: RD(r6.pc); SETNZ(r6.a = r6.x); break; case 0xa8: RD(r6.pc); SETNZ(r6.y = r6.a); break; case 0x98: RD(r6.pc); SETNZ(r6.a = r6.y); break;
    case 0xba: RD(r6.pc); SETNZ(r6.x = r6.s); break; case 0x9a: RD(r6.pc); r6.s = r6.x; break;
    case 0xe8: RD(r6.pc); r6.x++; SETNZ(r6.x); break; case 0xc8: RD(r6.pc); r6.y++; SETNZ(r6.y); break; case 0xca: RD(r6.pc); r6.x--; SETNZ(r6.x); break; case 0x88: RD(r6.pc); r6.y--; SETNZ(r6.y); break;
    case 0x48: RD(r6.pc); PUSH(r6.a); break; case 0x08: RD(r6.pc); PUSH(r6_p() | 0x10); break;
    case 0x68: RD(r6.pc); RD((uint16_t)(0x100 | r6.s)); r6.a = PULL(); SETNZ(r6.a); break; case 0x28: RD(r6.pc); RD((uint16_t)(0x100 | r6.s)); r6_setp(PULL()); break;
    case 0x4c: r6.pc = am_abs(); break; case 0x6c: { uint16_t p = am_abs(), l = RD(p); r6.pc = (uint16_t)(l | RD((uint16_t)((p & 0xff00) | ((p + 1) & 0xff))) << 8); break; }
    case 0x20: { uint8_t l = FE(); RD((uint16_t)(0x100 | r6.s)); PUSH(r6.pc >> 8); PUSH(r6.pc); r6.pc = (uint16_t)(l | RD(r6.pc) << 8); break; }
    case 0x60: { RD(r6.pc); RD((uint16_t)(0x100 | r6.s)); uint16_t l = PULL(); r6.pc = (uint16_t)(l | PULL() << 8); RD(r6.pc); r6.pc++; break; }
    case 0x40: { RD(r6.pc); RD((uint16_t)(0x100 | r6.s)); r6_setp(PULL()); uint16_t l = PULL(); r6.pc = (uint16_t)(l | PULL() << 8); break; }
    case 0x00: FE(); r6_int(0xfffe, 1); break;
    case 0xea: case 0x1a: case 0x3a: case 0x5a: case 0x7a: case 0xda: case 0xfa: RD(r6.pc); break;
    case 0x80: case 0x82: case 0x89: case 0xc2: case 0xe2: FE(); break;
    case 0x04: case 0x44: case 0x64: RD(FE()); break; case 0x14: case 0x34: case 0x54: case 0x74: case 0xd4: case 0xf4: RD(am_zpi(r6.x)); break;
    case 0x0c: RD(am_abs()); break; case 0x1c: case 0x3c: case 0x5c: case 0x7c: case 0xdc: case 0xfc: RD(am_absi(r6.x, 0)); break;
    case 0x0b: case 0x2b: A_AND(FE()); r6.c = r6.a >> 7; break; case 0x4b: r6.a &= FE(); r6.a = o_lsr(r6.a); break;
    case 0x6b: r6.a &= FE(); r6.a = (uint8_t)(r6.a >> 1 | r6.c << 7); SETNZ(r6.a); r6.c = (r6.a >> 6) & 1; r6.v = ((r6.a >> 6) ^ (r6.a >> 5)) & 1; break;
    case 0xcb: { uint8_t m = FE(), t = r6.a & r6.x; r6.c = t >= m; r6.x = (uint8_t)(t - m); SETNZ(r6.x); break; } case 0xeb: o_sbc(FE()); break; case 0x8b: r6.a = r6.x & FE(); SETNZ(r6.a); break;
    case 0xbb: r6.a = r6.x = r6.s = RD(am_absi(r6.y, 0)) & r6.s; SETNZ(r6.a); break;
    case 0x9c: { uint16_t e = am_absi(r6.x, 1); WR(e, r6.y & ((e >> 8) + 1)); break; } case 0x9e: { uint16_t e = am_absi(r6.y, 1); WR(e, r6.x & ((e >> 8) + 1)); break; }
    case 0x9f: { uint16_t e = am_absi(r6.y, 1); WR(e, r6.a & r6.x & ((e >> 8) + 1)); break; } case 0x93: { uint16_t e = am_iny(1); WR(e, r6.a & r6.x & ((e >> 8) + 1)); break; } case 0x9b: { uint16_t e = am_absi(r6.y, 1); r6.s = r6.a & r6.x; WR(e, r6.s & ((e >> 8) + 1)); break; }
    default: r6.jam = 1; r6.pc--; break;
    }
}
