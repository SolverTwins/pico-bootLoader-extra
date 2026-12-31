/* see m6800.h */
#include "m6800.h"
#if defined(PICO_ON_DEVICE) && PICO_ON_DEVICE
#include "pico.h"
#define HOT(f) __not_in_flash_func(f)
#else
#define HOT(f) f
#endif
#define XX 4
static const uint8_t cyc[256] = {
	XX, 2,XX,XX,XX,XX, 2, 2, 4, 4, 2, 2, 2, 2, 2, 2,   2, 2,XX,XX,XX,XX, 2, 2,XX, 2,XX, 2,XX,XX,XX,XX,
	 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4,   4, 4, 4, 4, 4, 4, 4, 4,XX, 5,XX,10,XX,XX, 9,12,
	 2,XX,XX, 2, 2,XX, 2, 2, 2, 2, 2,XX, 2, 2,XX, 2,   2,XX,XX, 2, 2,XX, 2, 2, 2, 2, 2,XX, 2, 2,XX, 2,
	 7,XX,XX, 7, 7,XX, 7, 7, 7, 7, 7,XX, 7, 7, 4, 7,   6,XX,XX, 6, 6,XX, 6, 6, 6, 6, 6,XX, 6, 6, 3, 6,
	 2, 2, 2,XX, 2, 2, 2, 3, 2, 2, 2, 2, 3, 8, 3, 4,   3, 3, 3,XX, 3, 3, 3, 4, 3, 3, 3, 3, 4, 6, 4, 5,
	 5, 5, 5,XX, 5, 5, 5, 6, 5, 5, 5, 5, 6, 8, 6, 7,   4, 4, 4,XX, 4, 4, 4, 5, 4, 4, 4, 4, 5, 9, 5, 6,
	 2, 2, 2,XX, 2, 2, 2, 3, 2, 2, 2, 2,XX,XX, 3, 4,   3, 3, 3,XX, 3, 3, 3, 4, 3, 3, 3, 3,XX,XX, 4, 5,
	 5, 5, 5,XX, 5, 5, 5, 6, 5, 5, 5, 5,XX,XX, 6, 7,   4, 4, 4,XX, 4, 4, 4, 5, 4, 4, 4, 4,XX,XX, 5, 6 };
enum { C = 1, V = 2, Z = 4, N = 8, I = 0x10, H = 0x20 };
void m6800_cpu::reset() { cc = 0xc0 | I; s = x = 0; a = b = wai = irq = nmi = nmip = 0; pc = r2(0xfffe); }
void HOT(m6800_cpu::enter)(uint16_t v) { if (wai) { wai = 0; icount -= 4; } else { all(); icount -= 12; } cc |= I; pc = r2(v); }
void HOT(m6800_cpu::lines)() { if (nmip) { nmip = 0; enter(0xfffc); } else if (irq && !(cc & I)) { if (ack) ack(ctx); enter(0xfff8); } }
#define NZ(v) (cc = uint8_t((cc & ~(N | Z | V)) | (((v) & 0x80) >> 4) | (uint8_t(v) ? 0 : Z)))
#define NZ16(v) (cc = uint8_t((cc & ~(N | Z | V)) | (((v) & 0x8000) >> 12) | (uint16_t(v) ? 0 : Z)))
void HOT(m6800_cpu::run)(int n)
{
	icount += n; int hold = 0; /* the instruction after CLI and TAP comes before an interrupt */
	while (icount > 0)
	{
		if (hold) hold--; if (!hold && (nmip || (irq && !(cc & I)))) lines();
		if (wai) { icount = 0; break; }
		uint8_t op = r(pc++);
		if (ns && (op == 0xec || op == 0xfc || op == 0xbb || op == 0xb2)) /* what it has that the 6800 has not */
		{
			if (op == 0xec) { const unsigned t = r(pc++), q = x + t; cc = uint8_t((cc & ~(H | N | Z | V | C)) | (((x ^ t ^ q) & 0x10) << 1) | ((q & 0x80) >> 4) | (uint8_t(q) ? 0 : Z) | (((x ^ t ^ q ^ (q >> 1)) & 0x80) >> 6) | ((q & 0x100) >> 8)); x = uint16_t(q); icount -= 5; }
			else if (op == 0xfc) { const unsigned t = r2(r2(pc)), q = unsigned(x) + t; pc = uint16_t(pc + 2); cc = uint8_t((cc & ~(N | Z | V | C)) | ((q & 0x8000) >> 12) | (uint16_t(q) ? 0 : Z) | (((x ^ t ^ q ^ (q >> 1)) & 0x8000) >> 14) | ((q & 0x10000) >> 16)); x = uint16_t(q); icount -= 5; }
			else if (op == 0xbb) { const uint8_t m = r(pc), v = r(uint16_t(x + r(uint16_t(pc + 1)))) & m; pc = uint16_t(pc + 2); NZ(v); cc &= ~C; icount -= 5; }
			else { const uint8_t v = r(pc++); w(uint16_t(x + r(pc++)), v); NZ(v); icount -= 5; }
			continue;
		}
		if (ns) op = uint8_t((op & 0x3c) | ((op & 0x80) >> 1) | ((op & 0x40) << 1) | ((op & 2) >> 1) | ((op & 1) << 1)); icount -= cyc[op];
		if (op >= 0x80)
		{
			uint16_t ea; const bool two = (op & 0xf) >= 0xc && (op & 0xf) != 0xd;
			switch (op & 0x30) { case 0: ea = pc; pc = uint16_t(pc + (two ? 2 : 1)); break; case 0x10: ea = r(pc++); break; case 0x20: ea = uint16_t(x + r(pc++)); break; default: ea = r2(pc); pc = uint16_t(pc + 2); }
			uint8_t &q = op & 0x40 ? b : a;
			switch (op & 0xf)
			{
			case 0: case 1: case 2: { const uint8_t m = r(ea); const unsigned t = unsigned(q) - m - ((op & 0xf) == 2 ? cc & C : 0); cc = uint8_t((cc & ~(N | Z | V | C)) | ((t & 0x80) >> 4) | (uint8_t(t) ? 0 : Z) | ((((q ^ m) & (q ^ t)) & 0x80) >> 6) | ((t >> 8) & 1)); if ((op & 0xf) != 1) q = uint8_t(t); break; }
			case 4: q &= r(ea); NZ(q); break;
			case 5: { const uint8_t t = q & r(ea); NZ(t); break; }
			case 6: q = r(ea); NZ(q); break;
			case 7: NZ(q); w(ea, q); break;
			case 8: q ^= r(ea); NZ(q); break;
			case 9: case 0xb: { const uint8_t m = r(ea); const unsigned t = unsigned(q) + m + ((op & 0xf) == 9 ? cc & C : 0); cc = uint8_t((cc & ~(H | N | Z | V | C)) | (((q ^ m ^ t) & 0x10) << 1) | ((t & 0x80) >> 4) | (uint8_t(t) ? 0 : Z) | (((~(q ^ m) & (q ^ t)) & 0x80) >> 6) | ((t >> 8) & 1)); q = uint8_t(t); break; }
			case 0xa: q |= r(ea); NZ(q); break;
			case 0xc: if (op & 0x40) break; { const uint16_t m = r2(ea); const uint8_t xh = uint8_t(x >> 8), mh = uint8_t(m >> 8); const unsigned t = unsigned(xh) - mh; cc = uint8_t((cc & ~(N | Z | V)) | ((t & 0x80) >> 4) | ((((xh ^ mh) & (xh ^ t)) & 0x80) >> 6) | (x == m ? Z : 0)); } break;
			case 0xd: if (op & 0x40) break; if (op == 0x8d) { const int8_t d = int8_t(r(ea)); push2(pc); pc = uint16_t(pc + d); } else { push2(pc); pc = ea; } break;
			case 0xe: { const uint16_t m = r2(ea); NZ16(m); if (op & 0x40) x = m; else s = m; break; }
			case 0xf: { const uint16_t m = op & 0x40 ? x : s; NZ16(m); w(ea, uint8_t(m >> 8)); w(uint16_t(ea + 1), uint8_t(m)); break; }
			default: break;
			}
			continue;
		}
		if (op >= 0x40)
		{
			uint16_t ea = 0; uint8_t m; const int k = op & 0xf;
			switch (op & 0x30) { case 0: m = a; break; case 0x10: m = b; break; case 0x20: ea = uint16_t(x + r(pc++)); m = 0; break; default: ea = r2(pc); pc = uint16_t(pc + 2); m = 0; }
			if (k == 0xe) { if (op & 0x20) pc = ea; continue; }
			const bool mem = (op & 0x20) != 0; if (mem && k != 0xf) m = r(ea);
			uint8_t t = m; int c;
			switch (k)
			{
			case 0: t = uint8_t(-m); cc = uint8_t((cc & ~(N | Z | V | C)) | ((t & 0x80) >> 4) | (t ? 0 : Z) | (t == 0x80 ? V : 0) | (t ? C : 0)); break;
			case 3: t = uint8_t(~m); NZ(t); cc |= C; break;
			case 4: c = m & 1; t = m >> 1; goto shift;
			case 6: c = m & 1; t = uint8_t((m >> 1) | ((cc & C) << 7)); goto shift;
			case 7: c = m & 1; t = uint8_t((m >> 1) | (m & 0x80)); goto shift;
			case 8: c = m >> 7; t = uint8_t(m << 1); goto shift;
			case 9: c = m >> 7; t = uint8_t((m << 1) | (cc & C));
			shift: NZ(t); cc = uint8_t((cc & ~C) | c); if (((cc >> 3) ^ cc) & 1) cc |= V; break;
			case 0xa: t = uint8_t(m - 1); NZ(t); if (m == 0x80) cc |= V; break;
			case 0xc: t = uint8_t(m + 1); NZ(t); if (m == 0x7f) cc |= V; break;
			case 0xd: NZ(m); cc &= ~C; continue;
			case 0xf: t = 0; cc = uint8_t((cc & ~(N | V | C)) | Z); break;
			default: continue;
			}
			if (mem) w(ea, t); else if (op & 0x10) b = t; else a = t;
			continue;
		}
		if ((op & 0xf0) == 0x20)
		{
			const int8_t d = int8_t(r(pc++)); const int nv = ((cc >> 3) ^ (cc >> 1)) & 1; bool t;
			switch ((op >> 1) & 7) { case 0: t = true; break; case 1: t = !(cc & (C | Z)); break; case 2: t = !(cc & C); break; case 3: t = !(cc & Z); break; case 4: t = !(cc & V); break; case 5: t = !(cc & N); break; case 6: t = !nv; break; default: t = !nv && !(cc & Z); }
			if (t != bool(op & 1)) { pc = uint16_t(pc + d); if (d == -2 && !(nmip || (irq && !(cc & I)))) { if (icount > 0) icount = 0; } }
			continue;
		}
		switch (op)
		{
		case 0x06: cc = a | 0xc0; hold = 2; break;
		case 0x07: a = cc | 0xc0; break;
		case 0x08: x++; cc = uint8_t((cc & ~Z) | (x ? 0 : Z)); break;
		case 0x09: x--; cc = uint8_t((cc & ~Z) | (x ? 0 : Z)); break;
		case 0x0a: cc &= ~V; break; case 0x0b: cc |= V; break; case 0x0c: cc &= ~C; break; case 0x0d: cc |= C; break;
		case 0x0e: if (cc & I) hold = 2; cc &= ~I; break; case 0x0f: cc |= I; break;
		case 0x10: case 0x11: { const unsigned t = unsigned(a) - b; cc = uint8_t((cc & ~(N | Z | V | C)) | ((t & 0x80) >> 4) | (uint8_t(t) ? 0 : Z) | ((((a ^ b) & (a ^ t)) & 0x80) >> 6) | ((t >> 8) & 1)); if (op == 0x10) a = uint8_t(t); break; }
		case 0x16: b = a; NZ(b); break; case 0x17: a = b; NZ(a); break;
		case 0x19: { const uint8_t h = a & 0xf0, l = a & 0x0f; unsigned f = 0; if (l > 9 || (cc & H)) f |= 6; if (h > 0x80 && l > 9) f |= 0x60; if (h > 0x90 || (cc & C)) f |= 0x60; const unsigned t = f + a; NZ(uint8_t(t)); cc |= (t >> 8) & 1; a = uint8_t(t); break; }
		case 0x1b: { const unsigned t = unsigned(a) + b; cc = uint8_t((cc & ~(H | N | Z | V | C)) | (((a ^ b ^ t) & 0x10) << 1) | ((t & 0x80) >> 4) | (uint8_t(t) ? 0 : Z) | (((~(a ^ b) & (a ^ t)) & 0x80) >> 6) | ((t >> 8) & 1)); a = uint8_t(t); break; }
		case 0x30: x = uint16_t(s + 1); break; case 0x31: s++; break; case 0x32: a = pull(); break; case 0x33: b = pull(); break;
		case 0x34: s--; break; case 0x35: s = uint16_t(x - 1); break; case 0x36: push(a); break; case 0x37: push(b); break;
		case 0x39: pc = pull2(); break;
		case 0x3b: cc = pull() | 0xc0; b = pull(); a = pull(); x = pull2(); pc = pull2(); break;
		case 0x3e: all(); wai = 1; break;
		case 0x3f: all(); cc |= I; pc = r2(0xfffa); break;
		default: break;
		}
	}
}
