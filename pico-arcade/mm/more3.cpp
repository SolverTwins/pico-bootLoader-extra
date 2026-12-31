/* Atari's chips */
#include "emu.h"
#include "sound/pokey.h"
#include "machine/er2055.h"
#include "machine/x2212.h"
#include "machine/eeprompar.h"
#include "synth.h"
#include "gr_port.h"
#include "pokey.h"
DEFINE_DEVICE_TYPE(POKEY, pokey_device, "pokey", "") pokey_device::pokey_device(const machine_config &mc, const char *tag, device_t *o, u32 clk) : snd_device(mc, POKEY, tag, o, clk, SYN_POKEY, 1) {}
void pokey_device::device_start() { pokey_init(); snd_device::device_start(); m_all.resolve(); m_irq.resolve(); for (devcb &c : m_pot) c.resolve(); }
void pokey_device::device_reset() { m_ctl = m_sk = m_en = 0; m_potgo = 0; }
u64 pokey_device::cycles() const { return u64(g_machine->time().ps / 1000) * (m_clock / 1000) / 1000000; }
void pokey_device::write(offs_t o, u8 d) { o &= 15; if (o == 8) m_ctl = d; else if (o == 11) { m_potgo = cycles(); return; } else if (o == 14) { m_en = d; return; } else if (o == 15) m_sk = d; put(o, d); }
u8 pokey_device::read(offs_t o)
{
	o &= 15; if (o < 8) { const u64 e = (cycles() - m_potgo) / ((m_sk & 4) ? 1 : 114); const u8 v = m_pot[o].isnull() ? 228 : u8(m_pot[o].read(0)); return e > v ? v : u8(e); }
	switch (o)
	{
	case 8: { if (!m_all.isnull()) return u8(m_all.read(0)); const u64 e = (cycles() - m_potgo) / ((m_sk & 4) ? 1 : 114); u8 v = 0; for (int i = 0; i < 8; i++) if (e <= (m_pot[i].isnull() ? 228u : u32(m_pot[i].read(0)))) v |= u8(1 << i); return v; }
	case 10: { pokey_t p; p.skctl = m_sk; p.ctl = m_ctl; const u64 c = cycles(); p.cyc = u32(c % ((m_ctl & 0x80) ? 511 : 131071)); return pokey_random(&p); }
	default: return 0xff;
	}
}
#define NV_(T, C, n) DEFINE_DEVICE_TYPE(T, C, #n, "") C::C(const machine_config &mc, const char *tag, device_t *o, u32 clk) : device_t(mc, T, tag, o, clk) {}
static u8 *nv(device_t *d, u32 n, u8 fill) { u8 *p = static_cast<u8 *>(mm_alloc(n, MM_HOT)); memset(p, fill, n); if (memory_region *r = d->owner()->memregion(d->basetag())) memcpy(p, r->base(), std::min(n, r->bytes())); g_machine->add_nv(p, n); return p; }
NV_(ER2055, er2055_device, er2055) void er2055_device::device_start() { m_r = nv(this, 64, 0xff); }
NV_(X2212, x2212_device, x2212) void x2212_device::device_start() { m_r = nv(this, 256, 0x0f); }
NV_(EEPROM_2804, eeprom_parallel_28xx_device, eeprom28) void eeprom_parallel_28xx_device::device_start() { m_r = nv(this, 2048, 0xff); }

#include "sound/x1_010.h"
DEFINE_DEVICE_TYPE(X1_010, x1_010_device, "x1_010", "") x1_010_device::x1_010_device(const machine_config &mc, const char *tag, device_t *o, u32 clk) : snd_device(mc, X1_010, tag, o, clk, SYN_X1, 2) {}
void x1_010_device::device_start()
{
	memory_region *r = m_owner->memregion(basetag()); if (!r) { mm_fatal("no samples", tag()); return; } m_len = r->bytes(); m_r = static_cast<u8 *>(mm_alloc(0x2000, MM_HOT)); m_hi = static_cast<u8 *>(mm_alloc(0x2000, MM_COLD)); memset(m_r, 0, 0x2000); memset(m_hi, 0, 0x2000);
	add_chip(r->base(), r->bytes(), 0); syn_rom2(m_id, m_r, 0x2000); /* the waves are read where they are written */
}
void x1_010_device::device_reset() { memset(m_r, 0, 0x2000); for (s64 &u : m_until) u = 0; }
void MM_HOTF(x1_010_device::write)(offs_t o, u8 d)
{
	o &= 0x1fff; const u8 old = m_r[o]; m_r[o] = d; if (o >= 0x80) return; put(o, d);
	if (!(o & 7) && (d & 1) && !(old & 1))
	{
		const u8 *g = m_r + (o & ~7u); const int c = int(o >> 3), dv = (d >> 7) & 1; const double rate = double(m_clock) / 512; double n = 0;
		if (!(d & 2)) { int f = g[2] >> dv; if (!f) f = 4; n = double(std::max(0, (0x100 - g[5]) * 0x1000 - g[4] * 0x1000)) * 16 / f; } else if ((d & 4) && g[4]) n = 128.0 * 1024 / g[4];
		m_until[c] = n > 0 ? g_machine->time().ps + s64(n / rate * 1e12) : 0;
	}
}
u8 x1_010_device::read(offs_t o) { o &= 0x1fff; if (o < 0x80 && !(o & 7) && (m_r[o] & 1) && m_until[o >> 3] && g_machine->time().ps >= m_until[o >> 3]) m_r[o] &= 0xfe; return m_r[o]; }
#include "diserial.h"
DEFINE_DEVICE_TYPE(STUB_, stub_device_, "stub", "") stub_device_::stub_device_(const machine_config &mc, const char *tag, device_t *o, u32 clk) : device_t(mc, STUB_, tag, o, clk) {}
