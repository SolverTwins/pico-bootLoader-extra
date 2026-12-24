#include "v30.h"
#include <string.h>
#if defined(PICO_ON_DEVICE) && PICO_ON_DEVICE
#include "pico.h"
#ifdef LD_V30_FLASH /* one game needs it, and that one waits most of the time */
#define V30_HOT
#else
#define V30_HOT __not_in_flash("v30")
#endif
#else
#define V30_HOT
#endif
typedef uint8_t BOOLEAN; typedef uint8_t BYTE; typedef uint16_t WORD; typedef uint32_t DWORD;
#define NATIVE_ENDIAN_VALUE_LE_BE(a, b) a
#define CLEAR_LINE 0
#define BIT(x, n) (((x) >> (n)) & 1)
#define FI inline __attribute__((always_inline))
#define NI __attribute__((noinline)) V30_HOT
static constexpr int m_chip_type = 8; static bool m_xa;
FI uint8_t v30_cpu::rdop(uint32_t a) { a &= 0xfffff; const uint8_t *p = mem.rd[a >> 11]; return p ? p[a & 2047] : mem.read8(mem.ctx, a); }
NI uint8_t v30_cpu::rd8(uint32_t a) { a &= 0xfffff; const uint8_t *p = mem.rd[a >> 11]; return p ? p[a & 2047] : mem.read8(mem.ctx, a); }
NI uint16_t v30_cpu::rd16(uint32_t a)
{
	a &= 0xfffff; const uint8_t *p = mem.rd[a >> 11]; if (p && (a & 2047) != 2047) { uint16_t v; memcpy(&v, p + (a & 2047), 2); return v; }
	if (a & 1) { const uint16_t v = rd8(a); return uint16_t(v | (rd8(a + 1) << 8)); } return mem.read16(mem.ctx, a);
}
NI void v30_cpu::wr8(uint32_t a, uint8_t d) { a &= 0xfffff; m_writes++; uint8_t *p = mem.wr[a >> 11]; if (p) p[a & 2047] = d; else mem.write8(mem.ctx, a, d); }
NI void v30_cpu::wr16(uint32_t a, uint16_t d)
{
	a &= 0xfffff; m_writes++; uint8_t *p = mem.wr[a >> 11]; if (p && (a & 2047) != 2047) { memcpy(p + (a & 2047), &d, 2); return; }
	if (a & 1) { wr8(a, uint8_t(d)); wr8(a + 1, uint8_t(d >> 8)); } else mem.write16(mem.ctx, a, d);
}
#include "nec/necpriv.ipp"
#undef read_mem_byte
#undef read_mem_word
#undef write_mem_byte
#undef write_mem_word
#undef read_port_byte
#undef read_port_word
#undef write_port_byte
#undef write_port_word
#define read_mem_byte(a) rd8(a)
#define read_mem_word(a) rd16(a)
#define write_mem_byte(a, d) wr8(a, d)
#define write_mem_word(a, d) wr16(a, d)
#define read_port_byte(a) (m_writes++, mem.in8(mem.ctx, a))
#define read_port_word(a) (m_writes++, mem.in16(mem.ctx, a))
#define write_port_byte(a, d) (m_writes++, mem.out8(mem.ctx, a, d))
#define write_port_word(a, d) (m_writes++, mem.out16(mem.ctx, a, d))

FI void v30_cpu::prefetch() { m_prefetch_count--; }
FI void v30_cpu::do_prefetch(int previous)
{
	int diff = previous - m_icount;
	while (m_prefetch_count < 0) { m_prefetch_count++; if (diff > 2) diff -= 2; else m_icount -= 2; }
	if (m_prefetch_reset) { m_prefetch_count = 0; m_prefetch_reset = 0; return; }
	if (diff >= 2 && m_prefetch_count < 6) { m_prefetch_count += diff >> 1; if (m_prefetch_count > 6) m_prefetch_count = 6; }
}
NI uint8_t v30_cpu::fetch() { prefetch(); return rdop((m_sregs[1] << 4) + m_ip++); }
NI uint16_t v30_cpu::fetchword() { m_prefetch_count -= 2; if (m_ip != 0xffff) { const uint16_t v = rd16((m_sregs[1] << 4) + m_ip); m_ip += 2; return v; } uint16_t r = rd8((m_sregs[1] << 4) + m_ip++); r |= rd8((m_sregs[1] << 4) + m_ip++) << 8; return r; }
FI uint8_t v30_cpu::fetchop() { prefetch(); return rdop((m_sregs[1] << 4) + m_ip++); }

#include "nec/necinstr.h"
#include "nec/necmacro.h"
#include "nec/necea.h"
#include "nec/necmodrm.h"
static uint8_t parity_table[256];

void v30_cpu::start()
{
	static const WREGS wn[8] = {AW, CW, DW, BW, SP, BP, IX, IY}; static const BREGS bn[8] = {AL, CL, DL, BL, AH, CH, DH, BH};
	for (int i = 0; i < 256; i++) { int c = 0; for (int j = i; j; j >>= 1) c += j & 1; parity_table[i] = !(c & 1); Mod_RM.reg.b[i] = bn[(i & 0x38) >> 3]; Mod_RM.reg.w[i] = wn[(i & 0x38) >> 3]; }
	for (int i = 0xc0; i < 0x100; i++) { Mod_RM.RM.w[i] = wn[i & 7]; Mod_RM.RM.b[i] = bn[i & 7]; }
	m_no_interrupt = 0; m_prefetch_count = 0; m_prefetch_reset = 0; m_prefix_base = 0; m_seg_prefix = 0; m_EA = 0; m_EO = m_E16 = 0; m_icount = 0; m_writes = 0; memset(&m_spin, 0xff, sizeof m_spin); reset();
}
void v30_cpu::reset()
{
	memset(&m_regs, 0, sizeof m_regs); m_ip = m_prev_ip = 0; m_TF = m_IF = m_DF = 0; m_MF = 1; m_em = 1; m_SignVal = 0; m_AuxVal = m_OverVal = 0; m_ZeroVal = 1; m_CarryVal = 0; m_ParityVal = 1;
	m_pending_irq = m_nmi_state = m_irq_state = 0; m_poll_state = 1; m_halted = 0; Sreg(PS) = 0xffff; Sreg(SS) = Sreg(DS0) = Sreg(DS1) = 0; CHANGE_PC;
}
void V30_HOT v30_cpu::nec_interrupt(unsigned num, int source)
{
	i_pushf(); m_TF = m_IF = 0; m_MF = 1;
	if (source == INT_IRQ) num = unsigned(mem.ack(mem.ctx));
	const uint32_t off = rd16(num * 4), seg = rd16(num * 4 + 2);
	PUSH(Sreg(PS)); PUSH(m_ip); m_prev_ip = m_ip = WORD(off); Sreg(PS) = WORD(seg); CHANGE_PC;
}
void v30_cpu::nec_trap() { (this->*s_nec_instruction[fetchop()])(); nec_interrupt(NEC_TRAP_VECTOR, BRK); }
void v30_cpu::nec_brk(unsigned num) { m_em = 0; m_MF = 0; i_pushf(); PUSH(Sreg(PS)); PUSH(m_ip); m_prev_ip = m_ip = rd16(num * 4); Sreg(PS) = rd16(num * 4 + 2); CHANGE_PC; }
void V30_HOT v30_cpu::external_int()
{
	if (m_pending_irq & NMI_IRQ) { nec_interrupt(NEC_NMI_VECTOR, NMI_IRQ); m_pending_irq &= ~NMI_IRQ; }
	else if (m_pending_irq) { nec_interrupt(unsigned(-1), INT_IRQ); m_irq_state = CLEAR_LINE; m_pending_irq &= ~INT_IRQ; }
}
#include "nec/necinstr.hxx"
void V30_HOT v30_cpu::set_irq(int state) { m_irq_state = state; if (state == CLEAR_LINE) m_pending_irq &= ~INT_IRQ; else { m_pending_irq |= INT_IRQ; m_halted = 0; } }
void V30_HOT v30_cpu::set_nmi(int state) { if (m_nmi_state == uint32_t(state)) return; m_nmi_state = state; if (state != CLEAR_LINE) { m_pending_irq |= NMI_IRQ; m_halted = 0; } }
void V30_HOT v30_cpu::run(int n)
{
	m_icount += n; if (m_halted) { m_icount = 0; return; }
	while (m_icount > 0)
	{
		const uint16_t from = m_ip; m_prev_ip = from;
		if (m_pending_irq && !m_no_interrupt && ((m_pending_irq & NMI_IRQ) || m_IF)) external_int();
		if (m_no_interrupt) m_no_interrupt--;
		const int prev = m_icount; (this->*s_nec_instruction[fetchop()])(); do_prefetch(prev);
		if (m_ip < from && from - m_ip < 32 && !m_pending_irq)
		{
			/* a loop that waits: the same registers and nothing written since the last time round */
			const uint32_t f[7] = {uint32_t(m_SignVal), m_AuxVal, m_OverVal, m_ZeroVal, m_CarryVal, m_ParityVal, uint32_t(m_prefetch_count)}; const uint32_t at = pc();
			if (m_spin.pc == at && m_spin.writes == m_writes && !memcmp(m_spin.r, m_regs.w, 16) && !memcmp(m_spin.f, f, sizeof f)) { const int d = m_spin.icount - m_icount; if (d > 0 && m_icount > d) m_icount %= d; m_spin.pc = ~0u; }
			else { m_spin.pc = at; m_spin.icount = m_icount; m_spin.writes = m_writes; memcpy(m_spin.r, m_regs.w, 16); memcpy(m_spin.f, f, sizeof f); }
		}
	}
}
