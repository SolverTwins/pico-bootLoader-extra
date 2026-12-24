/* Intel 8041/8042/8742 (UPI-41/42): the MCS-48 with a bus for a master CPU. Written for pico-arcade
 * after Intel's manual; the timing of its handshake checked against MAME's mcs48. */
#pragma once
#include <stdint.h>
struct upi41_cpu
{
	uint8_t a, psw, ram[256], p1, p2, timer, presc, sts; uint16_t pc; int icount; const uint8_t *rom; uint16_t rommask; uint8_t rammask;
	uint8_t dbbi, dbbo; bool ibf, obf, f1, ien, tien, tov, tirq, irqip, cnt, run_t, t1last, flags;
	uint8_t (*port_r)(void *, int port); void (*port_w)(void *, int port, uint8_t d); int (*test)(void *, int n); void *ctx;
	void init(const uint8_t *r, int bytes, int rambytes); void reset(); void run(int n);
	uint8_t master_r(int a0); void master_w(int a0, uint8_t d);
	uint8_t &R(int n) { return ram[((psw & 0x10) ? 24 : 0) + n]; } void push(); void pull(bool st); void add(uint8_t v, int c); void out2(uint8_t d); void burn(int n);
};
