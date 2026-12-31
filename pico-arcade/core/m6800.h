/* Motorola 6800, 6802 and 6808: the behaviour and the cycles of MAME's
 * src/devices/cpu/m6800 (BSD-3-Clause, copyright-holders Aaron Giles),
 * written again as one function. The memory is outside, all of it. */
#pragma once
#include <stdint.h>
struct m6800_cpu
{
	const uint8_t *rd[256]; uint8_t *wr[256];
	uint8_t (*read)(void *, uint16_t); void (*write)(void *, uint16_t, uint8_t); void (*ack)(void *); void *ctx;
	int icount; uint16_t pc, s, x; uint8_t a, b, cc, wai, irq, nmi, nmip; uint8_t ns = 0; /* an NSC8105: bits of its opcodes change places */
	void reset(); void run(int n); void irq_line(int st) { irq = st != 0; } void nmi_line(int st) { if (st && !nmi) nmip = 1; nmi = st != 0; }
	uint8_t r(uint16_t ad) { const uint8_t *p = rd[ad >> 8]; return p ? p[ad & 255] : read(ctx, ad); }
	void w(uint16_t ad, uint8_t d) { uint8_t *p = wr[ad >> 8]; if (p) p[ad & 255] = d; else write(ctx, ad, d); }
	uint16_t r2(uint16_t ad) { const uint8_t h = r(ad); return uint16_t((h << 8) | r(uint16_t(ad + 1))); }
	void push(uint8_t d) { w(s--, d); } uint8_t pull() { return r(++s); } void push2(uint16_t d) { push(uint8_t(d)); push(uint8_t(d >> 8)); } uint16_t pull2() { const uint8_t h = pull(); return uint16_t((h << 8) | pull()); }
	void all() { push2(pc); push2(x); push(a); push(b); push(cc); } void enter(uint16_t v); void lines();
};
