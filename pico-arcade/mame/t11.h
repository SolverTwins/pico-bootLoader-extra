// license:BSD-3-Clause
// copyright-holders:Aaron Giles
/* DEC's T11 (a PDP-11 on a chip), written anew for pico-arcade after MAME's t11:
 * one switch, the addressing modes worked out by hand, memory by pages of 2 KB. */
#pragma once
#include "emu.h"
class t11_device : public cpu_device
{
public:
	enum { CP0_LINE = 0, CP1_LINE, CP2_LINE, CP3_LINE };
	t11_device(const machine_config &mc, const char *tag, device_t *o, u32 clk);
	void set_initial_mode(u16 m) { static const u16 pc[8] = {0xc000, 0x8000, 0x4000, 0x2000, 0x1000, 0x0000, 0xf600, 0xf400}; m_first = pc[m >> 13]; }
	void run(int) override; void input(int, int) override; int left() override { return c && c->icount > 0 ? c->icount : 0; } void eat(int n) override { c->icount -= n; } u32 pc() override { return c ? c->r[7] : 0; }
	void bind_spaces() override; void device_reset() override; void space_changed(address_space *) override;
	/* somebody who hears each address read: always those of 512 bytes from `base`, and the others when *all says so */
	void set_tap(u16 base, const bool *all, void (*f)(void *, u32), void *x) { m_tapb = base; m_tapall = all; m_tap = f; m_tapx = x; }
	struct state { u16 r[8]; u8 psw, cp; bool wait, chk; int icount; const u8 *rd[32]; u8 *wr[32]; } *c = nullptr;
private:
	u16 rw(u32 a); u8 rb(u32 a); void ww(u32 a, u16 d); void wb(u32 a, u8 d); void irqs(); void trap(u32 v); u32 ea(int m, int r, int n);
	u16 m_first = 0x8000, m_tapb = 0; const bool *m_tapall = nullptr; void (*m_tap)(void *, u32) = nullptr; void *m_tapx = nullptr;
};
extern const device_creator<t11_device> T11;
