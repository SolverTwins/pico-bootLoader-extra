#include "m6805.h"
#include <string.h>
#if defined(PICO_ON_DEVICE) && PICO_ON_DEVICE
#include "pico.h"
#define HOT __not_in_flash("m6805")
#else
#define HOT
#endif
enum { C = 1, Z = 2, N = 4, I = 8, H = 16 };
static const uint8_t cyc[256] = {
	10,10,10,10,10,10,10,10,10,10,10,10,10,10,10,10, 7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,7, 4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,
	6,0,0,6,6,0,6,6,6,6,6,0,6,6,0,6, 4,0,0,4,4,0,4,4,4,4,4,0,4,4,0,4, 4,0,0,4,4,0,4,4,4,4,4,0,4,4,0,4, 7,0,0,7,7,0,7,7,7,7,7,0,7,7,0,7, 6,0,0,6,6,0,6,6,6,6,6,0,6,6,0,6,
	9,6,0,11,0,0,0,0,0,0,0,0,0,0,0,0, 0,0,0,0,0,0,0,2,2,2,2,2,2,2,0,2, 2,2,2,2,2,2,2,0,2,2,2,2,0,8,2,0, 4,4,4,4,4,4,4,5,4,4,4,4,3,7,4,5,
	5,5,5,5,5,5,5,6,5,5,5,5,4,8,5,6, 6,6,6,6,6,6,6,7,6,6,6,6,5,9,6,7, 5,5,5,5,5,5,5,6,5,5,5,5,4,8,5,6, 4,4,4,4,4,4,4,5,4,4,4,4,3,7,4,5};
void m6805_cpu::init(const uint8_t *r, int bytes, bool psize, bool eprom, uint8_t mor)
{
	rom = r; mask = psize ? 0x7ff : 0xfff; (void)bytes; for (int i = 0; i < 4; i++) { latch[i] = in[i] = 0xff; ddr[i] = 0; pmask[i] = 0; } od = eprom ? 1 : 0; if (psize) { pmask[2] = 0xf0; pmask[3] = 0xff; }
	memset(ram, 0, sizeof ram); irq = pend = 0; pin = 1; edges = 0; icount = 0; mux = 0;
	if (mor & 0x40) { topt = 2; div = mor & 7; src = (mor >> 4) & 3; } else { topt = 1; div = 7; src = 0; }
}
void m6805_cpu::reset()
{
	a = x = 0; cc = I; s = 0x7f; pend = 0; edges = 0; presc = 0x7f; tdr = 0xff; tcr = 0x7f; for (int i = 0; i < 4; i++) { const uint8_t o = ddr[i]; ddr[i] = 0; if (o) out(i); }
	pc = uint16_t((rd(mask - 1) << 8) | rd(mask));
}
void HOT m6805_cpu::out(int p) { const bool o = od >> p & 1; port_w(ctx, p, o ? uint8_t(latch[p] | ~ddr[p]) : latch[p], o ? uint8_t(~latch[p] & ddr[p]) : ddr[p]); }
uint8_t HOT m6805_cpu::inp(int p) { if (pmask[p] != 0xff) in[p] = port_r(ctx, p, uint8_t(~ddr[p] & ~pmask[p])) & ~pmask[p]; return uint8_t(pmask[p] | (latch[p] & ddr[p]) | (in[p] & ~ddr[p])); }
uint8_t HOT m6805_cpu::rd(uint16_t ad)
{
	ad &= mask; if (ad >= 0x80) return rom[ad]; if (ad >= 0x10) return ram[ad];
	switch (ad)
	{
	case 0: case 1: case 2: return inp(ad); case 3: return pmask[3] == 0xff ? 0xff : inp(3);
	case 8: return tdr; case 9: return topt == 2 ? uint8_t(tcr | 8) : uint8_t(tcr & ~8);
	case 14: return analog ? uint8_t(mux | 0xf8) : 0xff; case 15: return analog && mux < 4 ? an_r(ctx, mux) : 0xff; default: return 0xff;
	}
}
void HOT m6805_cpu::wr(uint16_t ad, uint8_t d)
{
	ad &= mask; if (ad >= 0x80) return; if (ad >= 0x10) { ram[ad] = d; return; }
	switch (ad)
	{
	case 0: case 1: case 2: { d &= ~pmask[ad]; const uint8_t f = latch[ad] ^ d; latch[ad] = d; if (f & ddr[ad]) out(ad); break; }
	case 4: case 5: case 6: { const int p = ad - 4; d &= ~pmask[p]; if (d != ddr[p]) { ddr[p] = d; out(p); } break; }
	case 8: tdr = d; break;
	case 9: if (topt == 2) d |= 0x10; else { div = d & 7; src = (d >> 4) & 3; } if (d & 8) presc = 0; tcr = uint8_t((tcr & (d & 0x80)) | (d & ~0x88)); set_line(1, (tcr & 0x80) && !(tcr & 0x40)); break;
	case 14: mux = d & 7; break;
	}
}
void HOT m6805_cpu::set_line(int l, bool st) { const uint8_t b = uint8_t(1 << l); if (((irq & b) != 0) == st) return; if (st) { irq |= b; pend |= b; } else { irq &= ~b; if (l == 1) pend &= ~b; } }
void m6805_cpu::timer_pin(int st) { if (pin && !st) edges++; pin = st != 0; }
inline void m6805_cpu::burn(unsigned n)
{
	if (src == 2 || (src == 1 && !pin)) return; const unsigned p = (presc & ((1u << div) - 1)) + (src == 3 ? edges : n), dec = p >> div; const bool hit = (tdr ? tdr : 256u) <= dec;
	presc = p & 0x7f; tdr = uint8_t(tdr - dec); edges = 0; if (hit) { tcr |= 0x80; if (!(tcr & 0x40)) set_line(1, true); }
}
inline void m6805_cpu::push(uint8_t v) { ram[s] = v; if (--s < 0x60) s = 0x7f; }
inline uint8_t m6805_cpu::pull() { if (++s > 0x7f) s = 0x60; return ram[s]; }
void HOT m6805_cpu::take()
{
	push(uint8_t(pc)); push(uint8_t(pc >> 8)); push(x); push(a); push(cc); cc |= I; const uint16_t v = uint16_t(mask - ((pend & 1) ? 5 : 7)); if (pend & 1) pend &= ~1; pc = uint16_t((rd(v) << 8) | rd(v + 1)); icount -= 11; burn(11);
}
#define NZ(v) (cc = uint8_t((cc & ~(N | Z)) | (((v) & 0x80) ? N : 0) | (uint8_t(v) ? 0 : Z)))
#define F8 rd(pc++)
void HOT m6805_cpu::run(int cycles)
{
	icount += cycles;
	while (icount > 0)
	{
		if (pend && !(cc & I)) take();
		const uint8_t op = F8; const int lo = op & 15; uint16_t ea = 0;
		switch (op >> 4)
		{
		case 0: { const uint8_t v = rd(F8), r = F8; const bool b = v >> (lo >> 1) & 1; cc = uint8_t((cc & ~C) | (b ? C : 0)); if (b == !(lo & 1)) pc = uint16_t(pc + int8_t(r)); break; }
		case 1: { const uint8_t ad = F8, v = rd(ad), b = uint8_t(1 << (lo >> 1)); wr(ad, (lo & 1) ? uint8_t(v & ~b) : uint8_t(v | b)); break; }
		case 2: { const uint8_t r = F8; bool t; switch (lo >> 1) { case 0: t = true; break; case 1: t = !(cc & (C | Z)); break; case 2: t = !(cc & C); break; case 3: t = !(cc & Z); break; case 4: t = !(cc & H); break; case 5: t = !(cc & N); break; case 6: t = !(cc & I); break; default: t = (irq & 1) != 0; break; } if (t != ((lo & 1) != 0)) pc = uint16_t(pc + int8_t(r)); break; }
		case 3: case 4: case 5: case 6: case 7:
		{
			uint8_t v; const int m = op >> 4; if (m == 4) v = a; else if (m == 5) v = x; else { ea = m == 3 ? F8 : m == 6 ? uint16_t(F8 + x) : x; v = lo == 15 ? 0 : rd(ea); }
			unsigned r = v; bool w = true; const uint8_t oc = cc & C;
			switch (lo)
			{
			case 0: r = uint8_t(-v); cc = uint8_t((cc & ~C) | (r ? C : 0)); break; case 3: r = uint8_t(~v); cc |= C; break; case 4: r = v >> 1; cc = uint8_t((cc & ~C) | (v & 1)); break;
			case 6: r = (v >> 1) | (oc << 7); cc = uint8_t((cc & ~C) | (v & 1)); break; case 7: r = (v >> 1) | (v & 0x80); cc = uint8_t((cc & ~C) | (v & 1)); break; case 8: r = uint8_t(v << 1); cc = uint8_t((cc & ~C) | (v >> 7)); break;
			case 9: r = uint8_t((v << 1) | oc); cc = uint8_t((cc & ~C) | (v >> 7)); break; case 10: r = uint8_t(v - 1); break; case 12: r = uint8_t(v + 1); break; case 13: w = false; break; case 15: r = 0; break; default: w = false; goto done;
			}
			NZ(r); if (w) { if (m == 4) a = uint8_t(r); else if (m == 5) x = uint8_t(r); else wr(ea, uint8_t(r)); }
			break;
		}
		case 8: if (lo == 0) { cc = pull(); a = pull(); x = pull(); pc = uint16_t(pull() << 8); pc |= pull(); } else if (lo == 1) { pc = uint16_t(pull() << 8); pc |= pull(); }
			else if (lo == 3) { push(uint8_t(pc)); push(uint8_t(pc >> 8)); push(x); push(a); push(cc); cc |= I; pc = uint16_t((rd(mask - 3) << 8) | rd(mask - 2)); } break;
		case 9: switch (lo) { case 7: x = a; break; case 8: cc &= ~C; break; case 9: cc |= C; break; case 10: cc &= ~I; break; case 11: cc |= I; break; case 12: s = 0x7f; break; case 15: a = x; break; } break;
		default:
		{
			switch (op >> 4) { case 10: ea = pc++; break; case 11: ea = F8; break; case 12: ea = uint16_t(F8 << 8); ea |= F8; break; case 13: ea = uint16_t(F8 << 8); ea |= F8; ea = uint16_t(ea + x); break; case 14: ea = uint16_t(F8 + x); break; case 15: ea = x; break; }
			unsigned r; uint8_t v;
			switch (lo)
			{
			case 0: v = rd(ea); r = a - v; cc = uint8_t((cc & ~C) | (r >> 8 & 1)); a = uint8_t(r); NZ(a); break;
			case 1: v = rd(ea); r = a - v; cc = uint8_t((cc & ~C) | (r >> 8 & 1)); NZ(r); break;
			case 2: v = rd(ea); r = a - v - (cc & C); cc = uint8_t((cc & ~C) | (r >> 8 & 1)); a = uint8_t(r); NZ(a); break;
			case 3: v = rd(ea); r = x - v; cc = uint8_t((cc & ~C) | (r >> 8 & 1)); NZ(r); break;
			case 4: a &= rd(ea); NZ(a); break; case 5: r = a & rd(ea); NZ(r); break; case 6: a = rd(ea); NZ(a); break; case 7: NZ(a); wr(ea, a); break; case 8: a ^= rd(ea); NZ(a); break;
			case 9: case 11: v = rd(ea); { const unsigned ci = lo == 9 ? cc & C : 0; r = a + v + ci; cc = uint8_t((cc & ~(C | H)) | (r >> 8 & 1) | (((a & 15) + (v & 15) + ci) & 16)); a = uint8_t(r); NZ(a); } break;
			case 10: a |= rd(ea); NZ(a); break; case 12: pc = ea; break;
			case 13: if (op == 0xad) { ea = uint16_t(pc + int8_t(rd(ea))); } push(uint8_t(pc)); push(uint8_t(pc >> 8)); pc = ea; break;
			case 14: x = rd(ea); NZ(x); break; case 15: NZ(x); wr(ea, x); break;
			}
		}
		}
	done:
		{ const int k = cyc[op] ? cyc[op] : 2; icount -= k; burn(unsigned(k)); }
	}
}
