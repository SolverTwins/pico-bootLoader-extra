// license:BSD-3-Clause
// copyright-holders:Aaron Giles
#include "t11.h"
#include "mm_internal.h"
#include "m68k/rc_bus.h"
DEFINE_DEVICE_TYPE(T11, t11_device, "t11", "DEC T11")
t11_device::t11_device(const machine_config &mc, const char *tag, device_t *o, u32 clk) : cpu_device(mc, T11, tag, o, clk) {}
void t11_device::bind_spaces() { c = static_cast<state *>(mm_alloc(sizeof(state), MM_HOT)); memset(c, 0, sizeof *c); m_space[AS_PROGRAM]->widen(static_cast<mm_block_s **>(mm_alloc(256 * sizeof(void *), MM_HOT)), true, true); }
void t11_device::space_changed(address_space *s) { const mm_block_t *k = s->m_blk[0]; for (int p = 0; p < 32; p++) { c->rd[p] = k->rd[p]; c->wr[p] = k->wr[p]; } }
void t11_device::device_reset() { c->r[6] = 0376; c->r[7] = m_first; c->psw = 0340; c->wait = c->chk = false; }
void t11_device::input(int l, int st) { if (st == CLEAR_LINE) c->cp &= ~(1 << l); else c->cp |= 1 << l; }

#define TAP(a) if (m_tap && (u32((a) - m_tapb) < 0x200 || *m_tapall)) m_tap(m_tapx, a)
inline u16 t11_device::rw(u32 a) { a &= 0xfffe; TAP(a); const u8 *p = c->rd[a >> 11]; return p ? *reinterpret_cast<const u16 *>(p + (a & 0x7ff)) : u16(m_space[AS_PROGRAM]->wide_r16(a, 0xffff)); }
inline u8 t11_device::rb(u32 a) { TAP(a); const u8 *p = c->rd[a >> 11]; return p ? p[a & 0x7ff] : m_space[AS_PROGRAM]->wide_r8(a); }
inline void t11_device::ww(u32 a, u16 d) { a &= 0xfffe; u8 *p = c->wr[a >> 11]; if (p) *reinterpret_cast<u16 *>(p + (a & 0x7ff)) = d; else m_space[AS_PROGRAM]->wide_w16(a, d, 0xffff); }
inline void t11_device::wb(u32 a, u8 d) { u8 *p = c->wr[a >> 11]; if (p) p[a & 0x7ff] = d; else m_space[AS_PROGRAM]->wide_w8(a, d); }
#define PUSH(v) do { r[6] -= 2; ww(r[6], v); } while (0)
void t11_device::trap(u32 v) { u16 *r = c->r; const u16 pc = rw(v), ps = rw(v + 2); PUSH(c->psw); PUSH(r[7]); r[7] = pc; c->psw = u8(ps); }
void t11_device::irqs()
{
	static const u8 pri[16] = {0, 4, 4, 4, 5, 5, 5, 5, 6, 6, 6, 6, 7, 7, 7, 7}, vec[16] = {0, 0070, 0064, 0060, 0134, 0130, 0124, 0120, 0114, 0110, 0104, 0100, 0154, 0150, 0144, 0140};
	const int l = c->cp & 15; if (pri[l] > (c->psw >> 5)) { trap(vec[l]); c->icount -= 114; c->wait = false; }
}
/* the address of an operand, not in a register; n: the bytes that (Rn)+ and -(Rn) move */
inline u32 t11_device::ea(int m, int g, int n)
{
	u16 *r = c->r; u32 a; if (g >= 6) n = 2;
	switch (m)
	{
	case 1: return r[g];
	case 2: a = r[g]; r[g] += n; return a;
	case 3: a = r[g]; r[g] += 2; return rw(a);
	case 4: return r[g] -= n;
	case 5: r[g] -= 2; return rw(r[g]);
	case 6: a = rw(r[7]); r[7] += 2; return u16(a + r[g]);
	default: a = rw(r[7]); r[7] += 2; return rw(u16(a + r[g]));
	}
}
void MM_HOTF(t11_device::run)(int n)
{
	static const u8 src[8] = {9, 15, 15, 21, 18, 24, 24, 30}, dst[8] = {3, 12, 12, 18, 15, 21, 21, 27}, dsr[8] = {3, 9, 9, 15, 12, 18, 18, 24}, jmp[8] = {0, 15, 18, 18, 18, 21, 21, 27};
	enum { C = 1, V = 2, Z = 4, N = 8 }; u16 *r = c->r; c->icount = n; irqs(); if (c->wait) { c->icount = 0; return; }
#define F c->psw
#define NZ(v, sg) F |= u8((v) & (sg) ? N : 0) | u8(!((v) & (sg * 2 - 1)) ? Z : 0)
#define NZVC(s, d, x, sg) F = u8((F & 0xf0) | ((x) & (sg) ? N : 0) | (!((x) & (sg * 2 - 1)) ? Z : 0) | (((s) ^ (d) ^ (x) ^ ((x) >> 1)) & (sg) ? V : 0) | ((x) & (sg * 2) ? C : 0))
#define SHIFT(x, cy, sg) do { F &= 0xf0; NZ(x, sg); if (cy) F |= C; F |= ((F << 1) ^ (F >> 2)) & 2; } while (0)
	while (c->icount > 0)
	{
		const u32 op = rw(r[7]); r[7] += 2; const u32 dm = op >> 3 & 7, dg = op & 7, sm = op >> 9 & 7, sg = op >> 6 & 7; const bool by = op & 0x8000; bool done = true;
		switch (op >> 12 & 7)
		{
		case 1: case 2: case 3: case 4: case 5: case 6: /* two operands */
		{
			const int k = op >> 12 & 7; const bool b = by && k != 6; const u32 top = b ? 0x80 : 0x8000; u32 s, d, a = 0, x;
			c->icount -= src[sm] + (k == 2 || k == 3 ? dsr : dst)[dm];
			if (b) s = sm ? rb(ea(sm, sg, 1)) : r[sg] & 0xff; else s = sm ? rw(ea(sm, sg, 2)) : r[sg];
			if (dm) a = ea(dm, dg, b ? 1 : 2);
			if (k == 1) { F &= 0xf1; NZ(s, top); if (b) { if (dm) wb(a, u8(s)); else r[dg] = u16(s8(s)); } else if (dm) ww(a, u16(s)); else r[dg] = u16(s); break; }
			d = dm ? b ? rb(a) : rw(a) : b ? r[dg] & 0xff : r[dg];
			switch (k)
			{
			case 2: x = s - d; NZVC(s, d, x, top); goto next;
			case 3: x = s & d; F &= 0xf1; NZ(x, top); goto next;
			case 4: x = d & ~s; F &= 0xf1; NZ(x, top); break;
			case 5: x = d | s; F &= 0xf1; NZ(x, top); break;
			default: x = by ? d - s : d + s; NZVC(s, d, x, top); break;
			}
			if (b) { if (dm) wb(a, u8(x)); else r[dg] = u16((r[dg] & 0xff00) | (x & 0xff)); } else if (dm) ww(a, u16(x)); else r[dg] = u16(x);
			break;
		}
		case 7:
			if (!by && sm == 4) { c->icount -= 9 + dst[dm]; const u32 a = dm ? ea(dm, dg, 2) : 0, x = (dm ? rw(a) : r[dg]) ^ r[sg]; F &= 0xf1; NZ(x, 0x8000); if (dm) ww(a, u16(x)); else r[dg] = u16(x); }
			else if (!by && sm == 7) { c->icount -= 18; if (--r[sg]) r[7] -= u16(2 * (op & 0x3f)); }
			else done = false;
			break;
		default:
		{
			const u32 g = op >> 6 & 0x3f; /* what is left: branches, one operand, control */
			if (by ? g < 32 : g >= 4 && g < 32)
			{
				bool t; const int v = F & V ? 1 : 0, nn = F & N ? 1 : 0;
				switch ((by ? 8 : 0) | (op >> 8 & 7))
				{
				case 1: t = true; break; case 2: t = !(F & Z); break; case 3: t = F & Z; break; case 4: t = nn == v; break; case 5: t = nn != v; break; case 6: t = !(F & Z) && nn == v; break; case 7: t = (F & Z) || nn != v; break;
				case 8: t = !(F & N); break; case 9: t = F & N; break; case 10: t = !(F & (C | Z)); break; case 11: t = F & (C | Z); break; case 12: t = !(F & V); break; case 13: t = F & V; break; case 14: t = !(F & C); break; default: t = F & C; break;
				}
				c->icount -= 12; if (t) r[7] += u16(2 * s8(op)); break;
			}
			if (g >= 32 && g < 40) { if (by) { c->icount -= 48; trap(op & 0x100 ? 0x1c : 0x18); break; } if (!dm) { done = false; break; } c->icount -= 12 + jmp[dm]; const u32 a = ea(dm, dg, 2); PUSH(r[sg]); r[sg] = r[7]; r[7] = u16(a); break; }
			if (g >= 40 && g < 52)
			{
				const u32 top = by ? 0x80 : 0x8000, all = top * 2 - 1; const int k = g - 40; c->icount -= 9 + (k == 7 ? dsr : dst)[dm]; const u32 a = dm ? ea(dm, dg, by ? 1 : 2) : 0; u32 d = 0, x; if (k) d = dm ? by ? rb(a) : rw(a) : r[dg] & all;
				switch (k)
				{
				case 0: F = (F & 0xf0) | Z; x = 0; break;
				case 1: x = ~d & all; F &= 0xf0; NZ(x, top); F |= C; break;
				case 2: x = d + 1; F &= 0xf1; NZ(x, top); if (d == top - 1) F |= V; break;
				case 3: x = d - 1; F &= 0xf1; NZ(x, top); if (d == top) F |= V; break;
				case 4: x = 0 - d; F &= 0xf0; NZ(x, top); if (d == top) F |= V; if (x) F |= C; break;
				case 5: { const u32 s = F & C; x = d + s; NZVC(s, d, x, top); break; }
				case 6: { const u32 s = F & C; x = d - s; NZVC(s, d, x, top); break; }
				case 7: F &= 0xf0; NZ(d, top); goto next;
				case 8: x = (d >> 1) | (F & C ? top : 0); SHIFT(x, d & 1, top); break;
				case 9: x = (d << 1) | (F & C); SHIFT(x, d & top, top); break;
				case 10: x = (d >> 1) | (d & top); SHIFT(x, d & 1, top); break;
				default: x = d << 1; SHIFT(x, d & top, top); break;
				}
				if (by) { if (dm) wb(a, u8(x)); else r[dg] = u16((r[dg] & 0xff00) | (x & 0xff)); } else if (dm) ww(a, u16(x)); else r[dg] = u16(x);
				break;
			}
			if (by && g == 52) { c->icount -= dm ? 21 + dsr[dm] : 24; const u8 d = dm ? rb(ea(dm, dg, 1)) : u8(r[dg]); F = u8((F & 0x10) | (d & 0xef)); c->chk = true; break; }
			if (g == 55) { c->icount -= 9 + dst[dm]; const u32 a = dm ? ea(dm, dg, by ? 1 : 2) : 0; if (by) { const u8 x = F; F &= 0xf1; NZ(x, 0x80); if (dm) wb(a, x); else r[dg] = u16(s8(x)); } else { F &= ~(Z | V); const u16 x = F & N ? 0xffff : 0; if (!x) F |= Z; if (dm) ww(a, x); else r[dg] = x; } break; }
			if (by || g > 3) { done = false; break; }
			if (g == 1) { if (!dm) { done = false; break; } c->icount -= jmp[dm]; r[7] = u16(ea(dm, dg, 2)); break; }
			if (g == 3) { c->icount -= 9 + dst[dm]; const u32 a = dm ? ea(dm, dg, 2) : 0, d = dm ? rw(a) : r[dg], x = (d >> 8 & 0xff) | (d << 8 & 0xff00); F &= 0xf0; NZ(x, 0x80); if (dm) ww(a, u16(x)); else r[dg] = u16(x); break; }
			if (g == 2) { if (dm == 0) { c->icount -= 21; r[7] = r[dg]; r[dg] = rw(r[6]); r[6] += 2; } else if (dm >= 4) { c->icount -= 18; if (op & 16) F |= op & 15; else F &= ~(op & 15); } else done = false; break; }
			switch (op)
			{
			case 0: c->icount -= 48; PUSH(F); PUSH(r[7]); r[7] = m_first + 4; F = 0340; c->chk = true; break;
			case 1: c->icount -= 24; c->wait = true; irqs(); if (c->wait) { if (c->icount > 0) c->icount = 0; } break;
			case 2: case 6: c->icount -= op == 2 ? 24 : 33; r[7] = rw(r[6]); r[6] += 2; F = u8(rw(r[6])); r[6] += 2; c->chk = true; break;
			case 3: c->icount -= 48; trap(0x0c); break; case 4: c->icount -= 48; trap(0x10); break;
			case 5: c->icount -= 110; break; case 7: c->icount -= 12; r[0] = 4; break;
			default: done = false; break;
			}
			break;
		}
		}
		if (!done) { c->icount -= 48; trap(0x08); }
	next:
		if (c->chk) { c->chk = false; irqs(); }
	}
}
