/* TMS32010: MAME's core (Tony La Porta), made a plain class. */
// license:BSD-3-Clause
#include "emu.h"
#include "mm_internal.h"
struct PAIR_ { union { u32 d; struct { u16 l, h; } w; struct { u8 l, h, h2, h3; } b; }; };
#define PAIR PAIR_
struct tms_core
{
	using opf = void (tms_core::*)(); struct op { uint8_t cycles; opf function; };
	static const op s_opcode_main[256], s_opcode_7F[32];
	u16 m_PC, m_PREVPC, m_STR; PAIR m_ACC, m_ALU, m_Preg; u16 m_Treg, m_AR[2], m_STACK[4]; PAIR m_opcode; int m_INTF, m_icount; PAIR m_oldacc; u16 m_memaccess; int m_addr_mask;
	u16 ram[256]; const u8 *rom; u32 rommask; mm_fn rd[8], wr[8]; devcb *bio;
	u16 prog(u32 a) const { a = (a * 2) & rommask; return u16((rom[a] << 8) | rom[a + 1]); }
	u16 in(int p) { return rd[p & 7] ? u16(rd[p & 7](0, 0, 0xffff)) : 0; } void out(int p, u16 v) { if (wr[p & 7]) wr[p & 7](0, v, 0xffff); }
	int m_bio_in() { return int(bio->read(0, 1)) & 1; }
	inline void CLR(uint16_t flag);
	inline void SET_FLAG(uint16_t flag);
	inline void CALCULATE_ADD_OVERFLOW(int32_t addval);
	inline void CALCULATE_SUB_OVERFLOW(int32_t subval);
	inline uint16_t POP_STACK();
	inline void PUSH_STACK(uint16_t data);
	inline void UPDATE_AR();
	inline void UPDATE_ARP();
	inline void getdata(uint8_t shift,uint8_t signext);
	inline void putdata(uint16_t data);
	inline void putdata_sar(uint8_t data);
	inline void putdata_sst(uint16_t data);
	void opcodes_7F();
	void illegal();
	void abst();
	void add_sh();
	void addh();
	void adds();
	void and_();
	void apac();
	void br();
	void banz();
	void bgez();
	void bgz();
	void bioz();
	void blez();
	void blz();
	void bnz();
	void bv();
	void bz();
	void cala();
	void call();
	void dint();
	void dmov();
	void eint();
	void in_p();
	void lac_sh();
	void lack();
	void lar_ar0();
	void lar_ar1();
	void lark_ar0();
	void lark_ar1();
	void larp_mar();
	void ldp();
	void ldpk();
	void lst();
	void lt();
	void lta();
	void ltd();
	void mpy();
	void mpyk();
	void nop();
	void or_();
	void out_p();
	void pac();
	void pop();
	void push();
	void ret();
	void rovm();
	void sach_sh();
	void sacl();
	void sar_ar0();
	void sar_ar1();
	void sovm();
	void spac();
	void sst();
	void sub_sh();
	void subc();
	void subh();
	void subs();
	void tblr();
	void tblw();
	void xor_();
	void zac();
	void zalh();
	void zals();
	inline int add_branch_cycle();
	int Ext_IRQ(); void run();
};
#define OV_FLAG     0x8000  /* OV   (Overflow flag) 1 indicates an overflow */
#define OVM_FLAG    0x4000  /* OVM  (Overflow Mode bit) 1 forces ACC overflow to greatest positive or negative saturation value */
#define INTM_FLAG   0x2000  /* INTM (Interrupt Mask flag) 0 enables maskable interrupts */
#define ARP_REG     0x0100  /* ARP  (Auxiliary Register Pointer) */
#define DP_REG      0x0001  /* DP   (Data memory Pointer (bank) bit) */

#define OV      ( m_STR & OV_FLAG)          /* OV   (Overflow flag) */
#define OVM     ( m_STR & OVM_FLAG)         /* OVM  (Overflow Mode bit) 1 indicates an overflow */
#define INTM    ( m_STR & INTM_FLAG)        /* INTM (Interrupt enable flag) 0 enables maskable interrupts */
#define ARP     ((m_STR & ARP_REG) >> 8)    /* ARP  (Auxiliary Register Pointer) */
#define DP      ((m_STR & DP_REG) << 7)     /* DP   (Data memory Pointer bit) */

#define DMA_DP  (DP | (m_opcode.b.l & 0x7f))    /* address used in direct memory access operations */
#define DMA_DP1 (0x80 | m_opcode.b.l)           /* address used in direct memory access operations for sst instruction */
#define IND     (m_AR[ARP] & 0xff)              /* address used in indirect memory access operations */


#undef TMS320C1X_In
#define TMS320C1X_In(P) in(P)
#define TMS320C1X_Out(P, V) out(P, V)
#define TMS320C1X_ROM_RDMEM(A) prog(A)
#define TMS320C1X_ROM_WRMEM(A, V) ((void)(A), (void)(V))
#define TMS320C1X_RAM_RDMEM(A) ram[(A) & 0xff]
#define TMS320C1X_RAM_WRMEM(A, V) (ram[(A) & 0xff] = u16(V))
#define TMS320C1X_RDOP(A) prog(A)
#define TMS320C1X_RDOP_ARG(A) prog(A)
#define M_IN(A) TMS320C1X_In(A)
#define M_OUT(A, V) TMS320C1X_Out(A, V)
#define M_RDROM(A) prog(A)
#define M_WRTROM(A, V) TMS320C1X_ROM_WRMEM(A, V)
#define M_RDRAM(A) ram[(A) & 0xff]
#define M_WRTRAM(A, V) (ram[(A) & 0xff] = u16(V))
#define M_RDOP(A) prog(A)
#define M_RDOP_ARG(A) prog(A)
#define P_IN(A) in(A)
#define P_OUT(A, V) out(A, V)
void tms_core::CLR(uint16_t flag) { m_STR &= ~flag; m_STR |= 0x1efe; }
void tms_core::SET_FLAG(uint16_t flag) { m_STR |=  flag; m_STR |= 0x1efe; }


void tms_core::CALCULATE_ADD_OVERFLOW(int32_t addval)
{
	if (int32_t(~(m_oldacc.d ^ addval) & (m_oldacc.d ^ m_ACC.d)) < 0) {
		SET_FLAG(OV_FLAG);
		if (OVM)
			m_ACC.d = ((int32_t)m_oldacc.d < 0) ? 0x80000000 : 0x7fffffff;
	}
}
void tms_core::CALCULATE_SUB_OVERFLOW(int32_t subval)
{
	if (int32_t((m_oldacc.d ^ subval) & (m_oldacc.d ^ m_ACC.d)) < 0) {
		SET_FLAG(OV_FLAG);
		if (OVM)
			m_ACC.d = ((int32_t)m_oldacc.d < 0) ? 0x80000000 : 0x7fffffff;
	}
}

uint16_t tms_core::POP_STACK()
{
	uint16_t data = m_STACK[3];
	m_STACK[3] = m_STACK[2];
	m_STACK[2] = m_STACK[1];
	m_STACK[1] = m_STACK[0];
	return (data & m_addr_mask);
}
void tms_core::PUSH_STACK(uint16_t data)
{
	m_STACK[0] = m_STACK[1];
	m_STACK[1] = m_STACK[2];
	m_STACK[2] = m_STACK[3];
	m_STACK[3] = (data & m_addr_mask);
}

void tms_core::UPDATE_AR()
{
	if (m_opcode.b.l & 0x30) {
		uint16_t tmpAR = m_AR[ARP];
		if (m_opcode.b.l & 0x20) tmpAR++ ;
		if (m_opcode.b.l & 0x10) tmpAR-- ;
		m_AR[ARP] = (m_AR[ARP] & 0xfe00) | (tmpAR & 0x01ff);
	}
}
void tms_core::UPDATE_ARP()
{
	if (~m_opcode.b.l & 0x08) {
		if (m_opcode.b.l & 0x01) SET_FLAG(ARP_REG);
		else CLR(ARP_REG);
	}
}


void tms_core::getdata(uint8_t shift,uint8_t signext)
{
	if (m_opcode.b.l & 0x80)
		m_memaccess = IND;
	else
		m_memaccess = DMA_DP;

	m_ALU.d = (uint16_t)M_RDRAM(m_memaccess);
	if (signext) m_ALU.d = (int16_t)m_ALU.d;
	m_ALU.d <<= shift;
	if (m_opcode.b.l & 0x80) {
		UPDATE_AR();
		UPDATE_ARP();
	}
}

void tms_core::putdata(uint16_t data)
{
	if (m_opcode.b.l & 0x80)
		m_memaccess = IND;
	else
		m_memaccess = DMA_DP;

	if (m_opcode.b.l & 0x80) {
		UPDATE_AR();
		UPDATE_ARP();
	}
	M_WRTRAM(m_memaccess,data);
}
void tms_core::putdata_sar(uint8_t data)
{
	if (m_opcode.b.l & 0x80)
		m_memaccess = IND;
	else
		m_memaccess = DMA_DP;

	if (m_opcode.b.l & 0x80) {
		UPDATE_AR();
		UPDATE_ARP();
	}
	M_WRTRAM(m_memaccess,m_AR[data]);
}
void tms_core::putdata_sst(uint16_t data)
{
	if (m_opcode.b.l & 0x80)
		m_memaccess = IND;
	else
		m_memaccess = DMA_DP1;  /* Page 1 only */

	if (m_opcode.b.l & 0x80) {
		UPDATE_AR();
	}
	M_WRTRAM(m_memaccess,data);
}



/************************************************************************
 *  Emulate the Instructions
 ************************************************************************/

/* This following function is here to fill in the void for */
/* the opcode call function. This function is never called. */

void tms_core::opcodes_7F()
{
	(void)("Should never get here!\n");
}


void tms_core::illegal()
{
	logerror("TMS320C1x:  PC=%04x,  Illegal opcode = %04x\n", (m_PC-1), m_opcode.w.l);
}

void tms_core::abst()
{
	if (int32_t(m_ACC.d) < 0) {
		m_ACC.d = -m_ACC.d;
		if (OVM && (m_ACC.d == 0x80000000)) m_ACC.d-- ;
	}
}

/*** The manual doesn't mention overflow with the ADD? instructions however ***
 *** overflow is implemented here, because it makes little sense otherwise ****
 *** while newer generations of this type of chip supported it. The ***********
 *** manual may be wrong wrong (apart from other errors the manual has). ******

void tms_core::add_sh()    { getdata(m_opcode.b.h,1); m_ACC.d += m_ALU.d; }
void tms_core::addh()      { getdata(0,0); m_ACC.d += (m_ALU.d << 16); }
 ***/

void tms_core::add_sh()
{
	m_oldacc.d = m_ACC.d;
	getdata((m_opcode.b.h & 0xf),1);
	m_ACC.d += m_ALU.d;
	CALCULATE_ADD_OVERFLOW(m_ALU.d);
}
void tms_core::addh()
{
	m_oldacc.d = m_ACC.d;
	getdata(0,0);
	m_ACC.w.h += m_ALU.w.l;
	if (int16_t(~(m_oldacc.w.h ^ m_ALU.w.l) & (m_oldacc.w.h ^ m_ACC.w.h)) < 0) {
		SET_FLAG(OV_FLAG);
		if (OVM)
			m_ACC.w.h = ((int16_t)m_oldacc.w.h < 0) ? 0x8000 : 0x7fff;
	}
}
void tms_core::adds()
{
	m_oldacc.d = m_ACC.d;
	getdata(0,0);
	m_ACC.d += m_ALU.d;
	CALCULATE_ADD_OVERFLOW(m_ALU.d);
}
void tms_core::and_()
{
	getdata(0,0);
	m_ACC.d &= m_ALU.d;
}
void tms_core::apac()
{
	m_oldacc.d = m_ACC.d;
	m_ACC.d += m_Preg.d;
	CALCULATE_ADD_OVERFLOW(m_Preg.d);
}
void tms_core::br()
{
	m_PC = M_RDOP_ARG(m_PC);
}
void tms_core::banz()
{
	if (m_AR[ARP] & 0x01ff) {
		m_PC = M_RDOP_ARG(m_PC);
		m_icount -= add_branch_cycle();
	}
	else
		m_PC++ ;
	m_ALU.w.l = m_AR[ARP];
	m_ALU.w.l-- ;
	m_AR[ARP] = (m_AR[ARP] & 0xfe00) | (m_ALU.w.l & 0x01ff);
}
void tms_core::bgez()
{
	if (int32_t(m_ACC.d) >= 0) {
		m_PC = M_RDOP_ARG(m_PC);
		m_icount -= add_branch_cycle();
	}
	else
		m_PC++ ;
}
void tms_core::bgz()
{
	if (int32_t(m_ACC.d) > 0) {
		m_PC = M_RDOP_ARG(m_PC);
		m_icount -= add_branch_cycle();
	}
	else
		m_PC++ ;
}
void tms_core::bioz()
{
	if (m_bio_in() != CLEAR_LINE) {
		m_PC = M_RDOP_ARG(m_PC);
		m_icount -= add_branch_cycle();
	}
	else
		m_PC++ ;
}
void tms_core::blez()
{
	if (int32_t(m_ACC.d) <= 0) {
		m_PC = M_RDOP_ARG(m_PC);
		m_icount -= add_branch_cycle();
	}
	else
		m_PC++ ;
}
void tms_core::blz()
{
	if (int32_t(m_ACC.d) <  0) {
		m_PC = M_RDOP_ARG(m_PC);
		m_icount -= add_branch_cycle();
	}
	else
		m_PC++ ;
}
void tms_core::bnz()
{
	if (m_ACC.d != 0) {
		m_PC = M_RDOP_ARG(m_PC);
		m_icount -= add_branch_cycle();
	}
	else
		m_PC++ ;
}
void tms_core::bv()
{
	if (OV) {
		CLR(OV_FLAG);
		m_PC = M_RDOP_ARG(m_PC);
		m_icount -= add_branch_cycle();
	}
	else
		m_PC++ ;
}
void tms_core::bz()
{
	if (m_ACC.d == 0) {
		m_PC = M_RDOP_ARG(m_PC);
		m_icount -= add_branch_cycle();
	}
	else
		m_PC++ ;
}
void tms_core::cala()
{
	PUSH_STACK(m_PC);
	m_PC = m_ACC.w.l & m_addr_mask;
}
void tms_core::call()
{
	m_PC++ ;
	PUSH_STACK(m_PC);
	m_PC = M_RDOP_ARG((m_PC - 1));
}
void tms_core::dint()
{
	SET_FLAG(INTM_FLAG);
}
void tms_core::dmov()
{
	getdata(0,0);
	M_WRTRAM((m_memaccess + 1),m_ALU.w.l);
}
void tms_core::eint()
{
	CLR(INTM_FLAG);
}
void tms_core::in_p()
{
	m_ALU.w.l = P_IN(m_opcode.b.h & 7);
	putdata(m_ALU.w.l);
}
void tms_core::lac_sh()
{
	getdata((m_opcode.b.h & 0x0f),1);
	m_ACC.d = m_ALU.d;
}
void tms_core::lack()
{
	m_ACC.d = m_opcode.b.l;
}
void tms_core::lar_ar0()
{
	getdata(0,0);
	m_AR[0] = m_ALU.w.l;
}
void tms_core::lar_ar1()
{
	getdata(0,0);
	m_AR[1] = m_ALU.w.l;
}
void tms_core::lark_ar0()
{
	m_AR[0] = m_opcode.b.l;
}
void tms_core::lark_ar1()
{
	m_AR[1] = m_opcode.b.l;
}
void tms_core::larp_mar()
{
	if (m_opcode.b.l & 0x80) {
		UPDATE_AR();
		UPDATE_ARP();
	}
}
void tms_core::ldp()
{
	getdata(0,0);
	if (m_ALU.d & 1)
		SET_FLAG(DP_REG);
	else
		CLR(DP_REG);
}
void tms_core::ldpk()
{
	if (m_opcode.b.l & 1)
		SET_FLAG(DP_REG);
	else
		CLR(DP_REG);
}
void tms_core::lst()
{
	if (m_opcode.b.l & 0x80) {
		m_opcode.b.l |= 0x08; /* In Indirect Addressing mode, next ARP is not supported here so mask it */
	}
	getdata(0,0);
	m_ALU.w.l &= (~INTM_FLAG);  /* Must not affect INTM */
	m_STR &= INTM_FLAG;
	m_STR |= m_ALU.w.l;
	m_STR |= 0x1efe;
}
void tms_core::lt()
{
	getdata(0,0);
	m_Treg = m_ALU.w.l;
}
void tms_core::lta()
{
	m_oldacc.d = m_ACC.d;
	getdata(0,0);
	m_Treg = m_ALU.w.l;
	m_ACC.d += m_Preg.d;
	CALCULATE_ADD_OVERFLOW(m_Preg.d);
}
void tms_core::ltd()
{
	m_oldacc.d = m_ACC.d;
	getdata(0,0);
	m_Treg = m_ALU.w.l;
	M_WRTRAM((m_memaccess + 1),m_ALU.w.l);
	m_ACC.d += m_Preg.d;
	CALCULATE_ADD_OVERFLOW(m_Preg.d);
}
void tms_core::mpy()
{
	getdata(0,0);
	m_Preg.d = (int16_t)m_ALU.w.l * (int16_t)m_Treg;
	if (m_Preg.d == 0x40000000) m_Preg.d = 0xc0000000;
}
void tms_core::mpyk()
{
	m_Preg.d = (int16_t)m_Treg * (int16_t(m_opcode.w.l << 3) >> 3);
}
void tms_core::nop()
{
	/* Nothing to do */
}
void tms_core::or_()
{
	getdata(0,0);
	m_ACC.w.l |= m_ALU.w.l;
}
void tms_core::out_p()
{
	getdata(0,0);
	P_OUT( (m_opcode.b.h & 7), m_ALU.w.l );
}
void tms_core::pac()
{
	m_ACC.d = m_Preg.d;
}
void tms_core::pop()
{
	m_ACC.w.l = POP_STACK();
	m_ACC.w.h = 0x0000;
}
void tms_core::push()
{
	PUSH_STACK(m_ACC.w.l);
}
void tms_core::ret()
{
	m_PC = POP_STACK();
}
void tms_core::rovm()
{
	CLR(OVM_FLAG);
}
void tms_core::sach_sh()
{
	m_ALU.d = (m_ACC.d << (m_opcode.b.h & 7));
	putdata(m_ALU.w.h);
}
void tms_core::sacl()
{
	putdata(m_ACC.w.l);
}
void tms_core::sar_ar0()
{
	putdata_sar(0);
}
void tms_core::sar_ar1()
{
	putdata_sar(1);
}
void tms_core::sovm()
{
	SET_FLAG(OVM_FLAG);
}
void tms_core::spac()
{
	m_oldacc.d = m_ACC.d;
	m_ACC.d -= m_Preg.d;
	CALCULATE_SUB_OVERFLOW(m_Preg.d);
}
void tms_core::sst()
{
	putdata_sst(m_STR);
}
void tms_core::sub_sh()
{
	m_oldacc.d = m_ACC.d;
	getdata((m_opcode.b.h & 0x0f),1);
	m_ACC.d -= m_ALU.d;
	CALCULATE_SUB_OVERFLOW(m_ALU.d);
}
void tms_core::subc()
{
	m_oldacc.d = m_ACC.d;
	getdata(15,0);
	m_ALU.d = (int32_t) m_ACC.d - m_ALU.d;
	if (int32_t((m_oldacc.d ^ m_ALU.d) & (m_oldacc.d ^ m_ACC.d)) < 0)
		SET_FLAG(OV_FLAG);
	if (int32_t(m_ALU.d) >= 0)
		m_ACC.d = (m_ALU.d << 1) + 1;
	else
		m_ACC.d = m_ACC.d << 1;
}
void tms_core::subh()
{
	m_oldacc.d = m_ACC.d;
	getdata(16,0);
	m_ACC.d -= m_ALU.d;
	CALCULATE_SUB_OVERFLOW(m_ALU.d);
}
void tms_core::subs()
{
	m_oldacc.d = m_ACC.d;
	getdata(0,0);
	m_ACC.d -= m_ALU.d;
	CALCULATE_SUB_OVERFLOW(m_ALU.d);
}
void tms_core::tblr()
{
	m_ALU.d = M_RDROM((m_ACC.w.l & m_addr_mask));
	putdata(m_ALU.w.l);
	m_STACK[0] = m_STACK[1];
}
void tms_core::tblw()
{
	getdata(0,0);
	M_WRTROM(((m_ACC.w.l & m_addr_mask)),m_ALU.w.l);
	m_STACK[0] = m_STACK[1];
}
void tms_core::xor_()
{
	getdata(0,0);
	m_ACC.w.l ^= m_ALU.w.l;
}
void tms_core::zac()
{
	m_ACC.d = 0;
}
void tms_core::zalh()
{
	getdata(0,0);
	m_ACC.w.h = m_ALU.w.l;
	m_ACC.w.l = 0x0000;
}
void tms_core::zals()
{
	getdata(0,0);
	m_ACC.w.l = m_ALU.w.l;
	m_ACC.w.h = 0x0000;
}



/***********************************************************************
 *  Opcode Table (Cycles, Instruction)
 ***********************************************************************/

/* Conditional Branch instructions take two cycles when the test condition is met and the branch performed */

const tms_core::op tms_core::s_opcode_main[256]=
{
/*00*/  {1, &tms_core::add_sh  },{1, &tms_core::add_sh    },{1, &tms_core::add_sh    },{1, &tms_core::add_sh    },{1, &tms_core::add_sh    },{1, &tms_core::add_sh    },{1, &tms_core::add_sh    },{1, &tms_core::add_sh    },
/*08*/  {1, &tms_core::add_sh  },{1, &tms_core::add_sh    },{1, &tms_core::add_sh    },{1, &tms_core::add_sh    },{1, &tms_core::add_sh    },{1, &tms_core::add_sh    },{1, &tms_core::add_sh    },{1, &tms_core::add_sh    },
/*10*/  {1, &tms_core::sub_sh  },{1, &tms_core::sub_sh    },{1, &tms_core::sub_sh    },{1, &tms_core::sub_sh    },{1, &tms_core::sub_sh    },{1, &tms_core::sub_sh    },{1, &tms_core::sub_sh    },{1, &tms_core::sub_sh    },
/*18*/  {1, &tms_core::sub_sh  },{1, &tms_core::sub_sh    },{1, &tms_core::sub_sh    },{1, &tms_core::sub_sh    },{1, &tms_core::sub_sh    },{1, &tms_core::sub_sh    },{1, &tms_core::sub_sh    },{1, &tms_core::sub_sh    },
/*20*/  {1, &tms_core::lac_sh  },{1, &tms_core::lac_sh    },{1, &tms_core::lac_sh    },{1, &tms_core::lac_sh    },{1, &tms_core::lac_sh    },{1, &tms_core::lac_sh    },{1, &tms_core::lac_sh    },{1, &tms_core::lac_sh    },
/*28*/  {1, &tms_core::lac_sh  },{1, &tms_core::lac_sh    },{1, &tms_core::lac_sh    },{1, &tms_core::lac_sh    },{1, &tms_core::lac_sh    },{1, &tms_core::lac_sh    },{1, &tms_core::lac_sh    },{1, &tms_core::lac_sh    },
/*30*/  {1, &tms_core::sar_ar0 },{1, &tms_core::sar_ar1   },{0, &tms_core::illegal   },{0, &tms_core::illegal   },{0, &tms_core::illegal   },{0, &tms_core::illegal   },{0, &tms_core::illegal   },{0, &tms_core::illegal   },
/*38*/  {1, &tms_core::lar_ar0 },{1, &tms_core::lar_ar1   },{0, &tms_core::illegal   },{0, &tms_core::illegal   },{0, &tms_core::illegal   },{0, &tms_core::illegal   },{0, &tms_core::illegal   },{0, &tms_core::illegal   },
/*40*/  {2, &tms_core::in_p    },{2, &tms_core::in_p      },{2, &tms_core::in_p      },{2, &tms_core::in_p      },{2, &tms_core::in_p      },{2, &tms_core::in_p      },{2, &tms_core::in_p      },{2, &tms_core::in_p      },
/*48*/  {2, &tms_core::out_p   },{2, &tms_core::out_p     },{2, &tms_core::out_p     },{2, &tms_core::out_p     },{2, &tms_core::out_p     },{2, &tms_core::out_p     },{2, &tms_core::out_p     },{2, &tms_core::out_p     },
/*50*/  {1, &tms_core::sacl    },{0, &tms_core::illegal   },{0, &tms_core::illegal   },{0, &tms_core::illegal   },{0, &tms_core::illegal   },{0, &tms_core::illegal   },{0, &tms_core::illegal   },{0, &tms_core::illegal   },
/*58*/  {1, &tms_core::sach_sh },{1, &tms_core::sach_sh   },{1, &tms_core::sach_sh   },{1, &tms_core::sach_sh   },{1, &tms_core::sach_sh   },{1, &tms_core::sach_sh   },{1, &tms_core::sach_sh   },{1, &tms_core::sach_sh   },
/*60*/  {1, &tms_core::addh    },{1, &tms_core::adds      },{1, &tms_core::subh      },{1, &tms_core::subs      },{1, &tms_core::subc      },{1, &tms_core::zalh      },{1, &tms_core::zals      },{3, &tms_core::tblr      },
/*68*/  {1, &tms_core::larp_mar},{1, &tms_core::dmov      },{1, &tms_core::lt        },{1, &tms_core::ltd       },{1, &tms_core::lta       },{1, &tms_core::mpy       },{1, &tms_core::ldpk      },{1, &tms_core::ldp       },
/*70*/  {1, &tms_core::lark_ar0},{1, &tms_core::lark_ar1  },{0, &tms_core::illegal   },{0, &tms_core::illegal   },{0, &tms_core::illegal   },{0, &tms_core::illegal   },{0, &tms_core::illegal   },{0, &tms_core::illegal   },
/*78*/  {1, &tms_core::xor_    },{1, &tms_core::and_      },{1, &tms_core::or_       },{1, &tms_core::lst       },{1, &tms_core::sst       },{3, &tms_core::tblw      },{1, &tms_core::lack      },{0, &tms_core::opcodes_7F    },
/*80*/  {1, &tms_core::mpyk    },{1, &tms_core::mpyk      },{1, &tms_core::mpyk      },{1, &tms_core::mpyk      },{1, &tms_core::mpyk      },{1, &tms_core::mpyk      },{1, &tms_core::mpyk      },{1, &tms_core::mpyk      },
/*88*/  {1, &tms_core::mpyk    },{1, &tms_core::mpyk      },{1, &tms_core::mpyk      },{1, &tms_core::mpyk      },{1, &tms_core::mpyk      },{1, &tms_core::mpyk      },{1, &tms_core::mpyk      },{1, &tms_core::mpyk      },
/*90*/  {1, &tms_core::mpyk    },{1, &tms_core::mpyk      },{1, &tms_core::mpyk      },{1, &tms_core::mpyk      },{1, &tms_core::mpyk      },{1, &tms_core::mpyk      },{1, &tms_core::mpyk      },{1, &tms_core::mpyk      },
/*98*/  {1, &tms_core::mpyk    },{1, &tms_core::mpyk      },{1, &tms_core::mpyk      },{1, &tms_core::mpyk      },{1, &tms_core::mpyk      },{1, &tms_core::mpyk      },{1, &tms_core::mpyk      },{1, &tms_core::mpyk      },
/*A0*/  {0, &tms_core::illegal },{0, &tms_core::illegal   },{0, &tms_core::illegal   },{0, &tms_core::illegal   },{0, &tms_core::illegal   },{0, &tms_core::illegal   },{0, &tms_core::illegal   },{0, &tms_core::illegal   },
/*A8*/  {0, &tms_core::illegal },{0, &tms_core::illegal   },{0, &tms_core::illegal   },{0, &tms_core::illegal   },{0, &tms_core::illegal   },{0, &tms_core::illegal   },{0, &tms_core::illegal   },{0, &tms_core::illegal   },
/*B0*/  {0, &tms_core::illegal },{0, &tms_core::illegal   },{0, &tms_core::illegal   },{0, &tms_core::illegal   },{0, &tms_core::illegal   },{0, &tms_core::illegal   },{0, &tms_core::illegal   },{0, &tms_core::illegal   },
/*B8*/  {0, &tms_core::illegal },{0, &tms_core::illegal   },{0, &tms_core::illegal   },{0, &tms_core::illegal   },{0, &tms_core::illegal   },{0, &tms_core::illegal   },{0, &tms_core::illegal   },{0, &tms_core::illegal   },
/*C0*/  {0, &tms_core::illegal },{0, &tms_core::illegal   },{0, &tms_core::illegal   },{0, &tms_core::illegal   },{0, &tms_core::illegal   },{0, &tms_core::illegal   },{0, &tms_core::illegal   },{0, &tms_core::illegal   },
/*C8*/  {0, &tms_core::illegal },{0, &tms_core::illegal   },{0, &tms_core::illegal   },{0, &tms_core::illegal   },{0, &tms_core::illegal   },{0, &tms_core::illegal   },{0, &tms_core::illegal   },{0, &tms_core::illegal   },
/*D0*/  {0, &tms_core::illegal },{0, &tms_core::illegal   },{0, &tms_core::illegal   },{0, &tms_core::illegal   },{0, &tms_core::illegal   },{0, &tms_core::illegal   },{0, &tms_core::illegal   },{0, &tms_core::illegal   },
/*D8*/  {0, &tms_core::illegal },{0, &tms_core::illegal   },{0, &tms_core::illegal   },{0, &tms_core::illegal   },{0, &tms_core::illegal   },{0, &tms_core::illegal   },{0, &tms_core::illegal   },{0, &tms_core::illegal   },
/*E0*/  {0, &tms_core::illegal },{0, &tms_core::illegal   },{0, &tms_core::illegal   },{0, &tms_core::illegal   },{0, &tms_core::illegal   },{0, &tms_core::illegal   },{0, &tms_core::illegal   },{0, &tms_core::illegal   },
/*E8*/  {0, &tms_core::illegal },{0, &tms_core::illegal   },{0, &tms_core::illegal   },{0, &tms_core::illegal   },{0, &tms_core::illegal   },{0, &tms_core::illegal   },{0, &tms_core::illegal   },{0, &tms_core::illegal   },
/*F0*/  {0, &tms_core::illegal },{0, &tms_core::illegal   },{0, &tms_core::illegal   },{0, &tms_core::illegal   },{1, &tms_core::banz      },{1, &tms_core::bv        },{1, &tms_core::bioz      },{0, &tms_core::illegal   },
/*F8*/  {2, &tms_core::call    },{2, &tms_core::br        },{1, &tms_core::blz       },{1, &tms_core::blez      },{1, &tms_core::bgz       },{1, &tms_core::bgez      },{1, &tms_core::bnz       },{1, &tms_core::bz        }
};

const tms_core::op tms_core::s_opcode_7F[32]=
{
/*80*/  {1, &tms_core::nop     },{1, &tms_core::dint      },{1, &tms_core::eint      },{0, &tms_core::illegal   },{0, &tms_core::illegal   },{0, &tms_core::illegal   },{0, &tms_core::illegal   },{0, &tms_core::illegal   },
/*88*/  {1, &tms_core::abst    },{1, &tms_core::zac       },{1, &tms_core::rovm      },{1, &tms_core::sovm      },{2, &tms_core::cala      },{2, &tms_core::ret       },{1, &tms_core::pac       },{1, &tms_core::apac      },
/*90*/  {1, &tms_core::spac    },{0, &tms_core::illegal   },{0, &tms_core::illegal   },{0, &tms_core::illegal   },{0, &tms_core::illegal   },{0, &tms_core::illegal   },{0, &tms_core::illegal   },{0, &tms_core::illegal   },
/*98*/  {0, &tms_core::illegal },{0, &tms_core::illegal   },{0, &tms_core::illegal   },{0, &tms_core::illegal   },{2, &tms_core::push      },{2, &tms_core::pop       },{0, &tms_core::illegal   },{0, &tms_core::illegal   }
};


int tms_core::add_branch_cycle() { return s_opcode_main[m_opcode.b.h].cycles; }
int tms_core::Ext_IRQ()
{
	if (INTM == 0) { m_INTF = 0; SET_FLAG(INTM_FLAG); PUSH_STACK(m_PC); m_PC = 2; return s_opcode_7F[0x1c].cycles + s_opcode_7F[1].cycles; }
	return 0;
}
void tms_core::run()
{
	while (m_icount > 0)
	{
		if (m_INTF && m_opcode.b.h != 0x6d && (m_opcode.b.h & 0xe0) != 0x80 && m_opcode.w.l != 0x7f82) m_icount -= Ext_IRQ();
		m_PREVPC = m_PC; m_opcode.d = prog(m_PC); m_PC++;
		const op &o = m_opcode.b.h != 0x7f ? s_opcode_main[m_opcode.b.h] : s_opcode_7F[m_opcode.b.l & 0x1f]; m_icount -= o.cycles ? o.cycles : 1; (this->*o.function)();
	}
}
DEFINE_DEVICE_TYPE(TMS32010, tms32010_device, "tms32010", "")
tms32010_device::tms32010_device(const machine_config &mc, const char *tag, device_t *o, u32 clk) : cpu_device(mc, TMS32010, tag, o, clk) {}
void tms32010_device::device_start()
{
	cpu_device::device_start(); m_bio.resolve(); c = static_cast<tms_core *>(mm_alloc(sizeof(tms_core), MM_HOT)); c->bio = &m_bio; c->m_addr_mask = 0xfff;
	memory_region *r = m_owner->memregion(tag()); if (!r) { mm_fatal("no program for", tag()); return; }
	/* it is a small program: into the SRAM */
	const u32 n = std::min<u32>(r->bytes(), 0x2000); u8 *p = static_cast<u8 *>(mm_alloc(n, MM_HOT)); memcpy(p, r->base(), n); c->rom = p; c->rommask = n - 1;
	address_space *s = m_space[AS_IO]; if (s) for (address_map_entry *e : s->m_map->m_e) for (offs_t a = e->m_start; a <= e->m_end && a < 8; a++) { if (e->m_rk == address_map_entry::M_FN) c->rd[a] = e->m_rf; if (e->m_wk == address_map_entry::M_FN) c->wr[a] = e->m_wf; }
}
void tms32010_device::device_reset() { c->m_PC = 0; c->m_ACC.d = 0; c->m_INTF = 0; c->CLR(OV_FLAG | ARP_REG | DP_REG); c->SET_FLAG(OVM_FLAG | INTM_FLAG); }
void tms32010_device::run(int n) { c->m_icount += n; c->run(); }
void tms32010_device::input(int, int st) { if (st != CLEAR_LINE) c->m_INTF = 1; }
int tms32010_device::left() { return c->m_icount > 0 ? c->m_icount : 0; } void tms32010_device::eat(int n) { c->m_icount -= n; } u32 tms32010_device::pc() { return c->m_PC; }
