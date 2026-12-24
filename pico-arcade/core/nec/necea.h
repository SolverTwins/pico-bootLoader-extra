// license:BSD-3-Clause
// copyright-holders:Bryan McPhail

uint32_t V30_HOT v30_cpu::EA_000() { m_EO=Wreg(BW)+Wreg(IX); m_EA=DefaultBase(DS0)+m_EO; return m_EA; }
uint32_t V30_HOT v30_cpu::EA_001() { m_EO=Wreg(BW)+Wreg(IY); m_EA=DefaultBase(DS0)+m_EO; return m_EA; }
uint32_t V30_HOT v30_cpu::EA_002() { m_EO=Wreg(BP)+Wreg(IX); m_EA=DefaultBase(SS)+m_EO; return m_EA; }
uint32_t V30_HOT v30_cpu::EA_003() { m_EO=Wreg(BP)+Wreg(IY); m_EA=DefaultBase(SS)+m_EO; return m_EA; }
uint32_t V30_HOT v30_cpu::EA_004() { m_EO=Wreg(IX); m_EA=DefaultBase(DS0)+m_EO; return m_EA; }
uint32_t V30_HOT v30_cpu::EA_005() { m_EO=Wreg(IY); m_EA=DefaultBase(DS0)+m_EO; return m_EA; }
uint32_t V30_HOT v30_cpu::EA_006() { m_EO=fetch(); m_EO+=fetch()<<8; m_EA=DefaultBase(DS0)+m_EO; return m_EA; }
uint32_t V30_HOT v30_cpu::EA_007() { m_EO=Wreg(BW); m_EA=DefaultBase(DS0)+m_EO; return m_EA; }

uint32_t V30_HOT v30_cpu::EA_100() { m_EO=(Wreg(BW)+Wreg(IX)+(int8_t)fetch()); m_EA=DefaultBase(DS0)+m_EO; return m_EA; }
uint32_t V30_HOT v30_cpu::EA_101() { m_EO=(Wreg(BW)+Wreg(IY)+(int8_t)fetch()); m_EA=DefaultBase(DS0)+m_EO; return m_EA; }
uint32_t V30_HOT v30_cpu::EA_102() { m_EO=(Wreg(BP)+Wreg(IX)+(int8_t)fetch()); m_EA=DefaultBase(SS)+m_EO; return m_EA; }
uint32_t V30_HOT v30_cpu::EA_103() { m_EO=(Wreg(BP)+Wreg(IY)+(int8_t)fetch()); m_EA=DefaultBase(SS)+m_EO; return m_EA; }
uint32_t V30_HOT v30_cpu::EA_104() { m_EO=(Wreg(IX)+(int8_t)fetch()); m_EA=DefaultBase(DS0)+m_EO; return m_EA; }
uint32_t V30_HOT v30_cpu::EA_105() { m_EO=(Wreg(IY)+(int8_t)fetch()); m_EA=DefaultBase(DS0)+m_EO; return m_EA; }
uint32_t V30_HOT v30_cpu::EA_106() { m_EO=(Wreg(BP)+(int8_t)fetch()); m_EA=DefaultBase(SS)+m_EO; return m_EA; }
uint32_t V30_HOT v30_cpu::EA_107() { m_EO=(Wreg(BW)+(int8_t)fetch()); m_EA=DefaultBase(DS0)+m_EO; return m_EA; }

uint32_t V30_HOT v30_cpu::EA_200() { m_E16=fetch(); m_E16+=fetch()<<8; m_EO=Wreg(BW)+Wreg(IX)+(int16_t)m_E16; m_EA=DefaultBase(DS0)+m_EO; return m_EA; }
uint32_t V30_HOT v30_cpu::EA_201() { m_E16=fetch(); m_E16+=fetch()<<8; m_EO=Wreg(BW)+Wreg(IY)+(int16_t)m_E16; m_EA=DefaultBase(DS0)+m_EO; return m_EA; }
uint32_t V30_HOT v30_cpu::EA_202() { m_E16=fetch(); m_E16+=fetch()<<8; m_EO=Wreg(BP)+Wreg(IX)+(int16_t)m_E16; m_EA=DefaultBase(SS)+m_EO; return m_EA; }
uint32_t V30_HOT v30_cpu::EA_203() { m_E16=fetch(); m_E16+=fetch()<<8; m_EO=Wreg(BP)+Wreg(IY)+(int16_t)m_E16; m_EA=DefaultBase(SS)+m_EO; return m_EA; }
uint32_t V30_HOT v30_cpu::EA_204() { m_E16=fetch(); m_E16+=fetch()<<8; m_EO=Wreg(IX)+(int16_t)m_E16; m_EA=DefaultBase(DS0)+m_EO; return m_EA; }
uint32_t V30_HOT v30_cpu::EA_205() { m_E16=fetch(); m_E16+=fetch()<<8; m_EO=Wreg(IY)+(int16_t)m_E16; m_EA=DefaultBase(DS0)+m_EO; return m_EA; }
uint32_t V30_HOT v30_cpu::EA_206() { m_E16=fetch(); m_E16+=fetch()<<8; m_EO=Wreg(BP)+(int16_t)m_E16; m_EA=DefaultBase(SS)+m_EO; return m_EA; }
uint32_t V30_HOT v30_cpu::EA_207() { m_E16=fetch(); m_E16+=fetch()<<8; m_EO=Wreg(BW)+(int16_t)m_E16; m_EA=DefaultBase(DS0)+m_EO; return m_EA; }

const v30_cpu::nec_eahandler v30_cpu::s_GetEA[192]=
{
	&v30_cpu::EA_000, &v30_cpu::EA_001, &v30_cpu::EA_002, &v30_cpu::EA_003, &v30_cpu::EA_004, &v30_cpu::EA_005, &v30_cpu::EA_006, &v30_cpu::EA_007,
	&v30_cpu::EA_000, &v30_cpu::EA_001, &v30_cpu::EA_002, &v30_cpu::EA_003, &v30_cpu::EA_004, &v30_cpu::EA_005, &v30_cpu::EA_006, &v30_cpu::EA_007,
	&v30_cpu::EA_000, &v30_cpu::EA_001, &v30_cpu::EA_002, &v30_cpu::EA_003, &v30_cpu::EA_004, &v30_cpu::EA_005, &v30_cpu::EA_006, &v30_cpu::EA_007,
	&v30_cpu::EA_000, &v30_cpu::EA_001, &v30_cpu::EA_002, &v30_cpu::EA_003, &v30_cpu::EA_004, &v30_cpu::EA_005, &v30_cpu::EA_006, &v30_cpu::EA_007,
	&v30_cpu::EA_000, &v30_cpu::EA_001, &v30_cpu::EA_002, &v30_cpu::EA_003, &v30_cpu::EA_004, &v30_cpu::EA_005, &v30_cpu::EA_006, &v30_cpu::EA_007,
	&v30_cpu::EA_000, &v30_cpu::EA_001, &v30_cpu::EA_002, &v30_cpu::EA_003, &v30_cpu::EA_004, &v30_cpu::EA_005, &v30_cpu::EA_006, &v30_cpu::EA_007,
	&v30_cpu::EA_000, &v30_cpu::EA_001, &v30_cpu::EA_002, &v30_cpu::EA_003, &v30_cpu::EA_004, &v30_cpu::EA_005, &v30_cpu::EA_006, &v30_cpu::EA_007,
	&v30_cpu::EA_000, &v30_cpu::EA_001, &v30_cpu::EA_002, &v30_cpu::EA_003, &v30_cpu::EA_004, &v30_cpu::EA_005, &v30_cpu::EA_006, &v30_cpu::EA_007,

	&v30_cpu::EA_100, &v30_cpu::EA_101, &v30_cpu::EA_102, &v30_cpu::EA_103, &v30_cpu::EA_104, &v30_cpu::EA_105, &v30_cpu::EA_106, &v30_cpu::EA_107,
	&v30_cpu::EA_100, &v30_cpu::EA_101, &v30_cpu::EA_102, &v30_cpu::EA_103, &v30_cpu::EA_104, &v30_cpu::EA_105, &v30_cpu::EA_106, &v30_cpu::EA_107,
	&v30_cpu::EA_100, &v30_cpu::EA_101, &v30_cpu::EA_102, &v30_cpu::EA_103, &v30_cpu::EA_104, &v30_cpu::EA_105, &v30_cpu::EA_106, &v30_cpu::EA_107,
	&v30_cpu::EA_100, &v30_cpu::EA_101, &v30_cpu::EA_102, &v30_cpu::EA_103, &v30_cpu::EA_104, &v30_cpu::EA_105, &v30_cpu::EA_106, &v30_cpu::EA_107,
	&v30_cpu::EA_100, &v30_cpu::EA_101, &v30_cpu::EA_102, &v30_cpu::EA_103, &v30_cpu::EA_104, &v30_cpu::EA_105, &v30_cpu::EA_106, &v30_cpu::EA_107,
	&v30_cpu::EA_100, &v30_cpu::EA_101, &v30_cpu::EA_102, &v30_cpu::EA_103, &v30_cpu::EA_104, &v30_cpu::EA_105, &v30_cpu::EA_106, &v30_cpu::EA_107,
	&v30_cpu::EA_100, &v30_cpu::EA_101, &v30_cpu::EA_102, &v30_cpu::EA_103, &v30_cpu::EA_104, &v30_cpu::EA_105, &v30_cpu::EA_106, &v30_cpu::EA_107,
	&v30_cpu::EA_100, &v30_cpu::EA_101, &v30_cpu::EA_102, &v30_cpu::EA_103, &v30_cpu::EA_104, &v30_cpu::EA_105, &v30_cpu::EA_106, &v30_cpu::EA_107,

	&v30_cpu::EA_200, &v30_cpu::EA_201, &v30_cpu::EA_202, &v30_cpu::EA_203, &v30_cpu::EA_204, &v30_cpu::EA_205, &v30_cpu::EA_206, &v30_cpu::EA_207,
	&v30_cpu::EA_200, &v30_cpu::EA_201, &v30_cpu::EA_202, &v30_cpu::EA_203, &v30_cpu::EA_204, &v30_cpu::EA_205, &v30_cpu::EA_206, &v30_cpu::EA_207,
	&v30_cpu::EA_200, &v30_cpu::EA_201, &v30_cpu::EA_202, &v30_cpu::EA_203, &v30_cpu::EA_204, &v30_cpu::EA_205, &v30_cpu::EA_206, &v30_cpu::EA_207,
	&v30_cpu::EA_200, &v30_cpu::EA_201, &v30_cpu::EA_202, &v30_cpu::EA_203, &v30_cpu::EA_204, &v30_cpu::EA_205, &v30_cpu::EA_206, &v30_cpu::EA_207,
	&v30_cpu::EA_200, &v30_cpu::EA_201, &v30_cpu::EA_202, &v30_cpu::EA_203, &v30_cpu::EA_204, &v30_cpu::EA_205, &v30_cpu::EA_206, &v30_cpu::EA_207,
	&v30_cpu::EA_200, &v30_cpu::EA_201, &v30_cpu::EA_202, &v30_cpu::EA_203, &v30_cpu::EA_204, &v30_cpu::EA_205, &v30_cpu::EA_206, &v30_cpu::EA_207,
	&v30_cpu::EA_200, &v30_cpu::EA_201, &v30_cpu::EA_202, &v30_cpu::EA_203, &v30_cpu::EA_204, &v30_cpu::EA_205, &v30_cpu::EA_206, &v30_cpu::EA_207,
	&v30_cpu::EA_200, &v30_cpu::EA_201, &v30_cpu::EA_202, &v30_cpu::EA_203, &v30_cpu::EA_204, &v30_cpu::EA_205, &v30_cpu::EA_206, &v30_cpu::EA_207
};
