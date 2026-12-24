#include "upi41.h"
#include <string.h>
#if defined(PICO_ON_DEVICE) && PICO_ON_DEVICE
#include "pico.h"
#define HOT __not_in_flash("upi41")
#else
#define HOT
#endif
void upi41_cpu::init(const uint8_t *r, int bytes, int rb) { rom = r; rommask = uint16_t(bytes - 1); rammask = uint8_t(rb - 1); memset(ram, 0, sizeof ram); a = psw = 0; icount = 0; p1 = p2 = 0xff; reset(); }
void upi41_cpu::reset() { pc = 0; psw &= 0x80 | 0x40; psw = 0; ibf = obf = f1 = ien = tien = tov = tirq = irqip = cnt = run_t = flags = false; sts = 0; timer = presc = 0; t1last = true; p1 = p2 = 0xff; port_w(ctx, 1, p1); port_w(ctx, 2, p2); dbbi = dbbo = 0; }
uint8_t HOT upi41_cpu::master_r(int a0) { if (a0 & 1) return uint8_t((sts & 0xf0) | (f1 ? 8 : 0) | ((psw & 0x20) ? 4 : 0) | (ibf ? 2 : 0) | (obf ? 1 : 0)); if (obf) { obf = false; if (flags) out2(p2 & ~0x10); } return dbbo; }
void HOT upi41_cpu::master_w(int a0, uint8_t d) { dbbi = d; if (!ibf) { ibf = true; if (flags) out2(p2 & ~0x20); } f1 = a0 & 1; }
void HOT upi41_cpu::out2(uint8_t d) { p2 = d; port_w(ctx, 2, p2); }
inline void upi41_cpu::push() { const int s = 8 + 2 * (psw & 7); ram[s] = uint8_t(pc); ram[s + 1] = uint8_t(((pc >> 8) & 15) | (psw & 0xf0)); psw = uint8_t((psw & 0xf8) | ((psw + 1) & 7)); }
inline void upi41_cpu::pull(bool st) { psw = uint8_t((psw & 0xf8) | ((psw - 1) & 7)); const int s = 8 + 2 * (psw & 7); pc = uint16_t(ram[s] | ((ram[s + 1] & 15) << 8)); if (st) { psw = uint8_t((psw & 7) | (ram[s + 1] & 0xf0)); irqip = false; } }
inline void upi41_cpu::add(uint8_t v, int c) { const unsigned r = a + v + c; psw = uint8_t((psw & ~0xc0) | (r > 255 ? 0x80 : 0) | (((a & 15) + (v & 15) + c) > 15 ? 0x40 : 0)); a = uint8_t(r); }
inline void upi41_cpu::burn(int n)
{
	icount -= n; if (!run_t) return;
	if (cnt) { while (n--) { const bool t = test(ctx, 1); if (t1last && !t) { if (++timer == 0) { tov = true; if (tien) tirq = true; } } t1last = t; } }
	else { presc = uint8_t(presc + n); if (presc >= 32) { presc -= 32; if (++timer == 0) { tov = true; if (tien) tirq = true; } } }
}
#define ARG rom[pc & rommask]; pc = uint16_t((pc & 0x800) | ((pc + 1) & 0x7ff))
#define JCC(c) { const uint8_t t = rom[pc & rommask]; if (c) pc = uint16_t((pc & 0xf00) | t); else pc = uint16_t((pc + 1) & 0xfff); k = 2; break; }
void HOT upi41_cpu::run(int n)
{
	icount += n;
	while (icount > 0)
	{
		if (!irqip) { if (ien && ibf) { push(); pc = 3; irqip = true; burn(2); } else if (tirq && tien) { push(); pc = 7; irqip = true; tirq = false; burn(2); } }
		const uint8_t op = rom[pc & rommask]; pc = uint16_t((pc + 1) & 0xfff); int k = 1; const int x = op & 1, r = op & 7;
		switch (op)
		{
		case 0x00: break;
		case 0x02: dbbo = a; obf = true; if (flags) out2(p2 | 0x10); break; case 0x22: a = dbbi; if (ibf) { ibf = false; if (flags) out2(p2 | 0x20); } break; case 0x90: sts = a & 0xf0; break;
		case 0x86: JCC(obf) case 0xd6: JCC(!ibf) case 0x26: JCC(!test(ctx, 0)) case 0x36: JCC(test(ctx, 0)) case 0x46: JCC(!test(ctx, 1)) case 0x56: JCC(test(ctx, 1)) case 0x76: JCC(f1) case 0xb6: JCC(psw & 0x20)
		case 0x16: { const bool t = tov; tov = false; JCC(t) } case 0x96: JCC(a) case 0xc6: JCC(!a) case 0xe6: JCC(!(psw & 0x80)) case 0xf6: JCC(psw & 0x80)
		case 0x12: JCC(a & 1) case 0x32: JCC(a & 2) case 0x52: JCC(a & 4) case 0x72: JCC(a & 8) case 0x92: JCC(a & 16) case 0xb2: JCC(a & 32) case 0xd2: JCC(a & 64) case 0xf2: JCC(a & 128)
		case 0x03: { const uint8_t v = ARG; add(v, 0); k = 2; break; } case 0x13: { const uint8_t v = ARG; add(v, psw >> 7); k = 2; break; } case 0x23: a = ARG; k = 2; break;
		case 0x43: { const uint8_t v = ARG; a |= v; k = 2; break; } case 0x53: { const uint8_t v = ARG; a &= v; k = 2; break; } case 0xd3: { const uint8_t v = ARG; a ^= v; k = 2; break; }
		case 0x04: case 0x24: case 0x44: case 0x64: case 0x84: case 0xa4: case 0xc4: case 0xe4: { const uint8_t v = rom[pc & rommask]; pc = uint16_t(((op & 0xe0) << 3) | v); k = 2; break; }
		case 0x14: case 0x34: case 0x54: case 0x74: case 0x94: case 0xb4: case 0xd4: case 0xf4: { const uint8_t v = ARG; push(); pc = uint16_t(((op & 0xe0) << 3) | v); k = 2; break; }
		case 0x05: ien = true; break; case 0x15: ien = false; break; case 0x25: tien = true; break; case 0x35: tien = false; tirq = false; break; case 0xe5: break; case 0xf5: flags = true; out2(uint8_t((p2 & ~0x30) | (obf ? 0x10 : 0) | (ibf ? 0 : 0x20))); break;
		case 0x07: a--; break; case 0x17: a++; break; case 0x27: a = 0; break; case 0x37: a = uint8_t(~a); break; case 0x47: a = uint8_t((a << 4) | (a >> 4)); break;
		case 0x57: if ((a & 15) > 9 || (psw & 0x40)) { if (a > 0xf9) psw |= 0x80; a = uint8_t(a + 6); } if (a > 0x9f || (psw & 0x80)) { a = uint8_t(a + 0x60); psw |= 0x80; } else psw &= ~0x80; break;
		case 0x67: { const uint8_t c = psw & 0x80; psw = uint8_t((psw & ~0x80) | (a << 7)); a = uint8_t((a >> 1) | c); break; } case 0x77: a = uint8_t((a >> 1) | (a << 7)); break; case 0xe7: a = uint8_t((a << 1) | (a >> 7)); break; case 0xf7: { const uint8_t c = psw >> 7; psw = uint8_t((psw & ~0x80) | (a & 0x80)); a = uint8_t((a << 1) | c); break; }
		case 0x09: a = port_r(ctx, 1) & p1; k = 2; break; case 0x0a: a = port_r(ctx, 2) & p2; k = 2; break; case 0x39: p1 = a; port_w(ctx, 1, p1); k = 2; break; case 0x3a: out2(a); k = 2; break;
		case 0x89: { const uint8_t v = ARG; p1 |= v; port_w(ctx, 1, p1); k = 2; break; } case 0x8a: { const uint8_t v = ARG; out2(p2 | v); k = 2; break; } case 0x99: { const uint8_t v = ARG; p1 &= v; port_w(ctx, 1, p1); k = 2; break; } case 0x9a: { const uint8_t v = ARG; out2(p2 & v); k = 2; break; }
		case 0x10: case 0x11: ram[R(x) & rammask]++; break; case 0x18: case 0x19: case 0x1a: case 0x1b: case 0x1c: case 0x1d: case 0x1e: case 0x1f: R(r)++; break; case 0xc8: case 0xc9: case 0xca: case 0xcb: case 0xcc: case 0xcd: case 0xce: case 0xcf: R(r)--; break;
		case 0x20: case 0x21: { uint8_t &m = ram[R(x) & rammask]; const uint8_t t = m; m = a; a = t; break; } case 0x28: case 0x29: case 0x2a: case 0x2b: case 0x2c: case 0x2d: case 0x2e: case 0x2f: { const uint8_t t = R(r); R(r) = a; a = t; break; }
		case 0x30: case 0x31: { uint8_t &m = ram[R(x) & rammask]; const uint8_t t = m; m = uint8_t((m & 0xf0) | (a & 15)); a = uint8_t((a & 0xf0) | (t & 15)); break; }
		case 0x40: case 0x41: a |= ram[R(x) & rammask]; break; case 0x48: case 0x49: case 0x4a: case 0x4b: case 0x4c: case 0x4d: case 0x4e: case 0x4f: a |= R(r); break;
		case 0x50: case 0x51: a &= ram[R(x) & rammask]; break; case 0x58: case 0x59: case 0x5a: case 0x5b: case 0x5c: case 0x5d: case 0x5e: case 0x5f: a &= R(r); break;
		case 0xd0: case 0xd1: a ^= ram[R(x) & rammask]; break; case 0xd8: case 0xd9: case 0xda: case 0xdb: case 0xdc: case 0xdd: case 0xde: case 0xdf: a ^= R(r); break;
		case 0x60: case 0x61: add(ram[R(x) & rammask], 0); break; case 0x68: case 0x69: case 0x6a: case 0x6b: case 0x6c: case 0x6d: case 0x6e: case 0x6f: add(R(r), 0); break;
		case 0x70: case 0x71: add(ram[R(x) & rammask], psw >> 7); break; case 0x78: case 0x79: case 0x7a: case 0x7b: case 0x7c: case 0x7d: case 0x7e: case 0x7f: add(R(r), psw >> 7); break;
		case 0x42: a = timer; break; case 0x62: timer = a; break; case 0x45: run_t = cnt = true; t1last = test(ctx, 1); break; case 0x55: run_t = true; cnt = false; presc = 0; break; case 0x65: run_t = false; break;
		case 0x83: pull(false); k = 2; break; case 0x93: pull(true); k = 2; break;
		case 0x85: psw &= ~0x20; break; case 0x95: psw ^= 0x20; break; case 0x97: psw &= ~0x80; break; case 0xa7: psw ^= 0x80; break; case 0xa5: f1 = false; break; case 0xb5: f1 = !f1; break; case 0xc5: psw &= ~0x10; break; case 0xd5: psw |= 0x10; break;
		case 0xa0: case 0xa1: ram[R(x) & rammask] = a; break; case 0xa8: case 0xa9: case 0xaa: case 0xab: case 0xac: case 0xad: case 0xae: case 0xaf: R(r) = a; break;
		case 0xb0: case 0xb1: { const uint8_t v = ARG; ram[R(x) & rammask] = v; k = 2; break; } case 0xb8: case 0xb9: case 0xba: case 0xbb: case 0xbc: case 0xbd: case 0xbe: case 0xbf: { const uint8_t v = ARG; R(r) = v; k = 2; break; }
		case 0xf0: case 0xf1: a = ram[R(x) & rammask]; break; case 0xf8: case 0xf9: case 0xfa: case 0xfb: case 0xfc: case 0xfd: case 0xfe: case 0xff: a = R(r); break;
		case 0xc7: a = uint8_t(psw | 8); break; case 0xd7: psw = a & ~8; break;
		case 0xa3: a = rom[((pc & 0xf00) | a) & rommask]; k = 2; break; case 0xe3: a = rom[(0x300 | a) & rommask]; k = 2; break; case 0xb3: pc = uint16_t((pc & 0xf00) | rom[((pc & 0xf00) | a) & rommask]); k = 2; break;
		case 0xe8: case 0xe9: case 0xea: case 0xeb: case 0xec: case 0xed: case 0xee: case 0xef: { const uint8_t t = rom[pc & rommask]; if (--R(r)) pc = uint16_t((pc & 0xf00) | t); else pc = uint16_t((pc + 1) & 0xfff); k = 2; break; }
		default: break;
		}
		burn(k);
	}
}
