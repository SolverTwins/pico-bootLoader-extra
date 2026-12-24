/* NEC V30: MAME 0.264's core (src/devices/cpu/nec, by Bryan McPhail, BSD-3-Clause)
 * with a table of pages in place of MAME's address spaces. No 8080 mode. */
#pragma once
#include <stdint.h>
struct v30_mem
{
	const uint8_t *rd[512]; uint8_t *wr[512]; /* pages of 2 KB, or null */
	uint8_t (*read8)(void *, uint32_t); uint16_t (*read16)(void *, uint32_t); void (*write8)(void *, uint32_t, uint8_t); void (*write16)(void *, uint32_t, uint16_t);
	uint8_t (*in8)(void *, uint32_t); uint16_t (*in16)(void *, uint32_t); void (*out8)(void *, uint32_t, uint8_t); void (*out16)(void *, uint32_t, uint16_t);
	int (*ack)(void *); void *ctx;
};
class v30_cpu
{
public:
	v30_mem mem; int m_icount;
	void start(); void reset(); void run(int n); void set_irq(int state); void set_nmi(int state); void set_poll(int state) { m_poll_state = state; }
	uint32_t pc() const { return (m_sregs[1] << 4) + m_ip; }
private:
	union { uint16_t w[8]; uint8_t b[16]; } m_regs;
	uint16_t m_sregs[4], m_ip, m_prev_ip;
	int32_t m_SignVal; uint32_t m_AuxVal, m_OverVal, m_ZeroVal, m_CarryVal, m_ParityVal; uint8_t m_TF, m_IF, m_DF, m_MF;
	uint32_t m_pending_irq, m_nmi_state, m_irq_state, m_poll_state; uint8_t m_no_interrupt, m_halted, m_prefetch_reset, m_em; int m_prefetch_count;
	uint32_t m_prefix_base, m_EA; uint8_t m_seg_prefix; uint16_t m_EO, m_E16;
	struct { uint32_t pc; int icount, writes; uint32_t r[4]; uint32_t f[7]; } m_spin; int m_writes;
	typedef void (v30_cpu::*nec_ophandler)(); typedef uint32_t (v30_cpu::*nec_eahandler)();
	static const nec_ophandler s_nec_instruction[256]; static const nec_eahandler s_GetEA[192];
	inline uint8_t rdop(uint32_t a); uint8_t rd8(uint32_t a); uint16_t rd16(uint32_t a); void wr8(uint32_t a, uint8_t d); void wr16(uint32_t a, uint16_t d);
	inline void prefetch(); inline void do_prefetch(int previous); uint8_t fetch(); uint16_t fetchword(); inline uint8_t fetchop();
	void nec_interrupt(unsigned int_num, int source); void nec_trap(); void nec_brk(unsigned int_num); void external_int();
	void i_add_br8(), i_add_wr16(), i_add_r8b(), i_add_r16w(), i_add_ald8(), i_add_axd16(), i_push_es(), i_pop_es(), i_or_br8(), i_or_wr16(), i_or_r8b(), i_or_r16w(), i_or_ald8(), i_or_axd16(), i_push_cs(), i_pre_nec(), i_adc_br8(), i_adc_wr16(), i_adc_r8b(), i_adc_r16w(), i_adc_ald8(), i_adc_axd16(), i_push_ss(), i_pop_ss(), i_sbb_br8(), i_sbb_wr16(), i_sbb_r8b(), i_sbb_r16w(), i_sbb_ald8(), i_sbb_axd16(), i_push_ds(), i_pop_ds(), i_and_br8(), i_and_wr16(), i_and_r8b(), i_and_r16w(), i_and_ald8(), i_and_axd16(), i_es(), i_daa(), i_sub_br8(), i_sub_wr16(), i_sub_r8b(), i_sub_r16w(), i_sub_ald8(), i_sub_axd16(), i_cs(), i_das(), i_xor_br8(), i_xor_wr16(), i_xor_r8b(), i_xor_r16w(), i_xor_ald8(), i_xor_axd16(), i_ss(), i_aaa(), i_cmp_br8(), i_cmp_wr16(), i_cmp_r8b(), i_cmp_r16w(), i_cmp_ald8(), i_cmp_axd16(), i_ds(), i_aas(), i_inc_ax(), i_inc_cx(), i_inc_dx(), i_inc_bx(), i_inc_sp(), i_inc_bp(), i_inc_si(), i_inc_di(), i_dec_ax(), i_dec_cx(), i_dec_dx(), i_dec_bx(), i_dec_sp(), i_dec_bp(), i_dec_si(), i_dec_di(), i_push_ax(), i_push_cx(), i_push_dx(), i_push_bx(), i_push_sp(), i_push_bp(), i_push_si(), i_push_di(), i_pop_ax(), i_pop_cx(), i_pop_dx(), i_pop_bx(), i_pop_sp(), i_pop_bp(), i_pop_si(), i_pop_di(), i_pusha(), i_popa(), i_chkind(), i_repnc(), i_repc(), i_push_d16(), i_imul_d16(), i_push_d8(), i_imul_d8(), i_insb(), i_insw(), i_outsb(), i_outsw(), i_jo(), i_jno(), i_jc(), i_jnc(), i_jz(), i_jnz(), i_jce(), i_jnce(), i_js(), i_jns(), i_jp(), i_jnp(), i_jl(), i_jnl(), i_jle(), i_jnle(), i_80pre(), i_81pre(), i_82pre(), i_83pre(), i_test_br8(), i_test_wr16(), i_xchg_br8(), i_xchg_wr16(), i_mov_br8(), i_mov_wr16(), i_mov_r8b(), i_mov_r16w(), i_mov_wsreg(), i_lea(), i_mov_sregw(), i_popw(), i_nop(), i_xchg_axcx(), i_xchg_axdx(), i_xchg_axbx(), i_xchg_axsp(), i_xchg_axbp(), i_xchg_axsi(), i_xchg_axdi(), i_cbw(), i_cwd(), i_call_far(), i_wait(), i_pushf(), i_popf(), i_sahf(), i_lahf(), i_mov_aldisp(), i_mov_axdisp(), i_mov_dispal(), i_mov_dispax(), i_movsb(), i_movsw(), i_cmpsb(), i_cmpsw(), i_test_ald8(), i_test_axd16(), i_stosb(), i_stosw(), i_lodsb(), i_lodsw(), i_scasb(), i_scasw(), i_mov_ald8(), i_mov_cld8(), i_mov_dld8(), i_mov_bld8(), i_mov_ahd8(), i_mov_chd8(), i_mov_dhd8(), i_mov_bhd8(), i_mov_axd16(), i_mov_cxd16(), i_mov_dxd16(), i_mov_bxd16(), i_mov_spd16(), i_mov_bpd16(), i_mov_sid16(), i_mov_did16(), i_rotshft_bd8(), i_rotshft_wd8(), i_ret_d16(), i_ret(), i_les_dw(), i_lds_dw(), i_mov_bd8(), i_mov_wd16(), i_enter(), i_leave(), i_retf_d16(), i_retf(), i_int3(), i_int(), i_into(), i_iret(), i_rotshft_b(), i_rotshft_w(), i_rotshft_bcl(), i_rotshft_wcl(), i_aam(), i_aad(), i_setalc(), i_trans(), i_fpo(), i_loopne(), i_loope(), i_loop(), i_jcxz(), i_inal(), i_inax(), i_outal(), i_outax(), i_call_d16(), i_jmp_d16(), i_jmp_far(), i_jmp_d8(), i_inaldx(), i_inaxdx(), i_outdxal(), i_outdxax(), i_lock(), i_repne(), i_repe(), i_hlt(), i_cmc(), i_f6pre(), i_f7pre(), i_clc(), i_stc(), i_di(), i_ei(), i_cld(), i_std(), i_fepre(), i_ffpre(), i_invalid();
	uint32_t EA_000(), EA_001(), EA_002(), EA_003(), EA_004(), EA_005(), EA_006(), EA_007(), EA_100(), EA_101(), EA_102(), EA_103(), EA_104(), EA_105(), EA_106(), EA_107(), EA_200(), EA_201(), EA_202(), EA_203(), EA_204(), EA_205(), EA_206(), EA_207();
};
