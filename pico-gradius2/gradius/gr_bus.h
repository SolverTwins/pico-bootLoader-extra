/*
 * The 68000s' bus: what Musashi reads and writes, inline, from the machine's
 * RAM and the ROMs. Included by m68kconf.h, so every file of Musashi sees it.
 *
 * Musashi has one CPU; the two of the board take turns on it (gr.c swaps
 * their registers), and gr_bus points to the memory map of the one running.
 * A map has an entry per 64 KB of the first 8 MB: where it starts, and how
 * many of its bytes can be read and written; past them the slow side answers.
 * Instructions come from a pointer per 4 KB of the first megabyte, never
 * NULL, so that single pages of a ROM can have a copy in SRAM. The memory is
 * 16-bit words in the host's byte order, so a byte at address A is at byte
 * A ^ 1 of its word.
 */
#ifndef GR_BUS_H
#define GR_BUS_H

#include <stdint.h>

#include "gr_internal.h"

typedef struct
{
    uint16_t *p;
    uint32_t rd, wr; /* the bytes that can be read, and written */
} gr_region_t;

typedef struct
{
    const uint16_t *fetch[256];
    gr_region_t map[128];
} gr_map_t;

extern gr_map_t *gr_bus;

int gr_m68k_int_ack(int level);
unsigned gr_m68k_read16_slow(unsigned a);
/* mask: 0xff00, 0x00ff or both, the half of the word written */
void gr_m68k_write_slow(unsigned a, unsigned v, unsigned mask);

static inline unsigned gr_m68k_fetch16(unsigned a)
{
    return gr_bus->fetch[(a >> 12) & 0xff][(a & 0xfff) >> 1];
}

static inline unsigned gr_m68k_fetch32(unsigned a)
{
    return (gr_m68k_fetch16(a) << 16) | gr_m68k_fetch16(a + 2);
}

static inline unsigned gr_m68k_read16(unsigned a)
{
    a &= 0xffffff;
    if (a < 0x800000)
    {
        const gr_region_t *r = &gr_bus->map[a >> 16];
        const unsigned o = a & 0xffff;
        if (o < r->rd)
            return r->p[o >> 1];
    }
    return gr_m68k_read16_slow(a);
}

static inline unsigned gr_m68k_read8(unsigned a)
{
    a &= 0xffffff;
    if (a < 0x800000)
    {
        const gr_region_t *r = &gr_bus->map[a >> 16];
        const unsigned o = a & 0xffff;
        if (o < r->rd)
            return ((const uint8_t *)r->p)[o ^ 1];
    }
    const unsigned v = gr_m68k_read16_slow(a & ~1u);
    return (a & 1) ? (v & 0xff) : (v >> 8);
}

static inline unsigned gr_m68k_read32(unsigned a)
{
    return (gr_m68k_read16(a) << 16) | gr_m68k_read16(a + 2);
}

static inline void gr_m68k_write16(unsigned a, unsigned v)
{
    a &= 0xffffff;
    if (a < 0x800000)
    {
        const gr_region_t *r = &gr_bus->map[a >> 16];
        const unsigned o = a & 0xffff;
        if (o < r->wr)
        {
            r->p[o >> 1] = (uint16_t)v;
            return;
        }
    }
    gr_m68k_write_slow(a, v & 0xffff, 0xffff);
}

static inline void gr_m68k_write8(unsigned a, unsigned v)
{
    a &= 0xffffff;
    if (a < 0x800000)
    {
        const gr_region_t *r = &gr_bus->map[a >> 16];
        const unsigned o = a & 0xffff;
        if (o < r->wr)
        {
            ((uint8_t *)r->p)[o ^ 1] = (uint8_t)v;
            return;
        }
    }
    gr_m68k_write_slow(a & ~1u, (v & 0xff) * 0x101, (a & 1) ? 0xff : 0xff00);
}

static inline void gr_m68k_write32(unsigned a, unsigned v)
{
    gr_m68k_write16(a, v >> 16);
    gr_m68k_write16(a + 2, v & 0xffff);
}

#endif
