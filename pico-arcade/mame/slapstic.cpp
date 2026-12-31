// license:BSD-3-Clause
// copyright-holders:Aaron Giles, Olivier Galibert
#include "slapstic.h"
DEFINE_DEVICE_TYPE(SLAPSTIC, atari_slapstic_device, "slapstic", "Atari Slapstic")
atari_slapstic_device::atari_slapstic_device(const machine_config &mc, const char *tag, device_t *o, u32 clk) : device_t(mc, SLAPSTIC, tag, o, clk) {}
#define U 0xffff
struct mv { u16 m, v; bool operator()(u32 a) const { return m != U && (a & m) == v; } };
struct table { u8 start; u16 bank[4]; mv alt1, alt2, alt3, alt4; int shift; mv bit1, bit2, c0, s0, c1, s1, bit4; };
static const table s_t[] = {
	{3,{0x0080,0x0090,0x00a0,0x00b0},{0x1f00,0x1e00},{0x1fff,0x1fff},{0x1ffc,0x1b5c},{0x1fcf,0x0080},0,{0x1ff0,0x1540},{0x1fcf,0x0080},{0x1ff3,0x1540},{0x1ff3,0x1541},{0x1ff3,0x1542},{0x1ff3,0x1543},{0x1ff8,0x1550}},
	{},
	{3,{0x0040,0x0050,0x0060,0x0070},{0x007f,0x002d},{0x3fff,0x3d14},{0x3ffc,0x3d24},{0x3fcf,0x0040},0,{0x3ff0,0x34c0},{0x3fcf,0x0040},{0x3ff3,0x34c0},{0x3ff3,0x34c1},{0x3ff3,0x34c2},{0x3ff3,0x34c3},{0x3ff8,0x34d0}},
	{3,{0x0020,0x0028,0x0030,0x0038},{0x007f,0x0069},{0x3fff,0x3735},{0x3ffc,0x3764},{0x3fe7,0x0020},0,{0x3ff0,0x3d90},{0x3fe7,0x0020},{0x3ff3,0x3d90},{0x3ff3,0x3d91},{0x3ff3,0x3d92},{0x3ff3,0x3d93},{0x3ff8,0x3da0}},
	{3,{0x0010,0x0014,0x0018,0x001c},{0x007f,0x003d},{0x3fff,0x0092},{0x3ffc,0x00a4},{0x3ff3,0x0010},0,{0x3ff0,0x35b0},{0x3ff3,0x0010},{0x3ff3,0x35b0},{0x3ff3,0x35b1},{0x3ff3,0x35b2},{0x3ff3,0x35b3},{0x3ff8,0x35c0}},
	{3,{0x0008,0x000a,0x000c,0x000e},{0x007f,0x002b},{0x3fff,0x0052},{0x3ffc,0x0064},{0x3ff9,0x0008},0,{0x3ff0,0x3da0},{0x3ff9,0x0008},{0x3ff3,0x3da0},{0x3ff3,0x3da1},{0x3ff3,0x3da2},{0x3ff3,0x3da3},{0x3ff8,0x3db0}},
	{3,{0x0018,0x001a,0x001c,0x001e},{0x007f,0x006b},{0x3fff,0x3d52},{0x3ffc,0x3d64},{0x3ff9,0x0018},0,{0x3ff0,0x00a0},{0x3ff9,0x0018},{0x3ff3,0x00a0},{0x3ff3,0x00a1},{0x3ff3,0x00a2},{0x3ff3,0x00a3},{0x3ff8,0x00b0}},
	{3,{0x0028,0x002a,0x002c,0x002e},{0x007f,0x001f},{0x3fff,0x3772},{0x3ffc,0x3764},{0x3ff9,0x0028},0,{0x3ff0,0x0060},{0x3ff9,0x0028},{0x3ff3,0x0060},{0x3ff3,0x0061},{0x3ff3,0x0062},{0x3ff3,0x0063},{0x3ff8,0x0070}},
	{3,{0x0008,0x000a,0x000c,0x000e},{0x007f,0x002b},{0x3fff,0x0052},{0x3ffc,0x0064},{0x3ff9,0x0008},0,{0x3ff0,0x3da0},{0x3ff9,0x0008},{0x3ff3,0x3da0},{0x3ff3,0x3da1},{0x3ff3,0x3da2},{0x3ff3,0x3da3},{0x3ff8,0x3db0}},
	{3,{0x0040,0x0050,0x0060,0x0070},{0x007f,0x002d},{0x3fff,0x3d14},{0x3ffc,0x3d24},{0x3fcf,0x0040},0,{0x3ff0,0x34c0},{0x3fcf,0x0040},{0x3ff3,0x34c0},{0x3ff3,0x34c1},{0x3ff3,0x34c2},{0x3ff3,0x34c3},{0x3ff8,0x34d0}}
};
/* the last of them, 118, counts instead of setting bits */
static const table s_t118 = {0,{0x0014,0x0034,0x0054,0x0074},{0x007f,0x0002},{0x3fff,0x1950},{0x0067,0x0020},{0x3f9f,0x0014},3,{U,0},{U,0},{U,0},{U,0},{U,0},{U,0},{U,0}};
static const mv s_add[5] = {{0x3fff,0x1958},{0x3fff,0x1959},{0x3f73,0x3052},{0x3f67,0x3042},{0x3ff8,0x30e0}};
#define T_ (m_chip == 118 ? s_t118 : s_t[m_chip - 101])
enum { ADDL = 8, ADDS, IDLE = 0, ACTIVE, ALT2, ALT3, ALT4, BIT2, ODD, EVEN };
void atari_slapstic_device::device_reset() { m_st = IDLE; m_bank = m_next = T_.start; }
/* the first and the third access of the short sequence may be anywhere, and a 68000 makes
 * all of it with one move.w (An),(An) or cmpm.w (An)+,(An)+: they are read from it */
#if M68K_WITH_010
extern "C" unsigned m68k_get_reg(void *, int); enum { REG_A0_ = 8, REG_PPC_ = 29 };
bool atari_slapstic_device::alt68k(u32 a)
{
	const table &t = T_; if (!m_cpu || !t.alt2(a)) return false;
	const u32 pc = m68k_get_reg(nullptr, REG_PPC_); if (!t.alt1(((pc + 2) >> 1) & 0x3fff)) return false;
	const u16 op = m_cpu->space(AS_PROGRAM).read_word(pc & 0xffffff); if ((op & 0xf1f8) != 0x3090 && (op & 0xf1f8) != 0xb148) return false;
	const u32 r = (m68k_get_reg(nullptr, REG_A0_ + (op >> 9 & 7)) >> 1) & 0x3fff; if (!t.alt3(r)) return false;
	m_next = (r >> t.shift) & 3; m_st = ALT4; return true;
}
#else
bool atari_slapstic_device::alt68k(u32) { return false; }
#endif
void MM_HOTF(atari_slapstic_device::test)(u32 a)
{
	const table &t = T_; if (a == 0) { m_st = ACTIVE; return; }
	switch (m_st)
	{
	case ACTIVE: if (alt68k(a)) return; for (int i = 0; i < 4; i++) if (a == t.bank[i]) { m_bank = i; m_st = IDLE; return; } if (t.alt1(a)) m_st = ALT2; else if (t.bit1(a)) m_st = BIT2; else if (m_chip == 118 && s_add[0](a)) m_st = ADDL; break;
	case ALT2: m_st = t.alt2(a) ? ALT3 : m_chip == 118 && s_add[0](a) ? ADDL : ACTIVE; break;
	case ADDL: if (s_add[1](a)) { m_next = m_bank; m_st = ADDS; } else m_st = ACTIVE; break;
	case ADDS: if (s_add[2](a)) m_next = (m_next + 1) & 3; else if (s_add[3](a)) m_next = (m_next + 2) & 3; else if (s_add[4](a)) m_st = ALT4; break;
	case ALT3: if (t.alt3(a)) { m_next = (a >> t.shift) & 3; m_st = ALT4; } else m_st = ACTIVE; break;
	case ALT4: if (t.alt4(a)) { m_bank = m_next; m_st = IDLE; } break;
	case BIT2: if (t.bit2(a)) { m_next = m_bank; m_st = ODD; } break;
	case ODD: case EVEN:
	{
		const bool o = m_st == ODD; const int n = o ? EVEN : ODD;
		if ((o ? t.c0 : t.s1)(a)) { m_next &= ~1; m_st = n; } else if ((o ? t.s0 : t.c1)(a)) { m_next |= 1; m_st = n; } else if ((o ? t.c1 : t.s0)(a)) { m_next &= ~2; m_st = n; } else if ((o ? t.s1 : t.c0)(a)) { m_next |= 2; m_st = n; } else if (t.bit4(a)) { m_bank = m_next; m_st = IDLE; }
		break;
	}
	default: break;
	}
}
void atari_slapstic_device::test_out(u32 a) { const table &t = T_; if (m_st == ACTIVE) { if (m_chip > 102 && t.alt1(a)) m_st = ALT2; } else if (m_st == ALT2 || m_st == ALT3) m_st = ACTIVE; }
