/* Motorola 6805, HMOS: the 68705P3/P5/U3/R3 and the mask parts, with their ports and timer.
 * Written for pico-arcade after the data sheet; cycles, timer and ports checked against MAME's m6805. */
#pragma once
#include <stdint.h>
struct m6805_cpu
{
	uint8_t a, x, cc; uint16_t pc; uint8_t s; int icount; uint8_t irq, pend; /* bit 0: INT, bit 1: timer */
	uint8_t ram[128]; const uint8_t *rom; uint16_t mask; /* 0x7ff or 0xfff */
	uint8_t latch[4], ddr[4], in[4], pmask[4], od, mux; bool analog;
	uint8_t topt, div, src, tdr, tcr, pin; unsigned presc, edges;
	uint8_t (*port_r)(void *, int port, uint8_t mask); void (*port_w)(void *, int port, uint8_t d, uint8_t mask); uint8_t (*an_r)(void *, int); void *ctx;
	void init(const uint8_t *r, int bytes, bool psize, bool eprom, uint8_t mor); void reset(); void run(int n); void set_line(int l, bool s); void timer_pin(int s);
	uint8_t rd(uint16_t ad); void wr(uint16_t ad, uint8_t d); void out(int p); uint8_t inp(int p); void burn(unsigned n); void take(); void push(uint8_t v); uint8_t pull();
};
