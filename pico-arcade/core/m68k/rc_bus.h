/*
 * The 68000's bus: what Musashi reads and writes, inline, through page
 * tables (mm/wide.cpp): 256 blocks of 64 KB, each of 32 pages of 2 KB, with
 * a pointer to the page's words or NULL where the slow side answers. The
 * memory is 16-bit words in the host's byte order, so a byte at address A is
 * at byte A ^ 1 of its word. After pico-robocop's rc_bus.h.
 */
#ifndef RC_BUS_H
#define RC_BUS_H

#include <stdint.h>

#include "rc_internal.h"

#ifdef __cplusplus
extern "C" {
#endif
typedef struct mm_block_s
{
    const uint8_t *rd[32];
    uint8_t *wr[32];
    uint16_t rl[32], wl[32]; /* the slow side's lists */
} mm_block_t;
#if MM_TWO_68K /* boards with two 68000s: the one that runs has its table here */
extern mm_block_t **mm_m68k_blk;
#else
extern mm_block_t *mm_m68k_blk[256];
#endif

/* musashi/m68kcpu.c: for the polling loop detector, the I/O changes and the
 * words of RAM written since its last check, with what they held then */
extern uint32_t rc_m68k_changes;
typedef struct
{
    uint16_t *p[16];
    uint16_t old[16];
    uint8_t n, overflow;
} rc_m68k_wlog_t;
extern rc_m68k_wlog_t rc_m68k_wlog;

/* a word about to change */
static inline RC_INLINE_HOT void rc_m68k_log(uint16_t *p)
{
    if (rc_m68k_wlog.overflow)
        return;
    for (int i = 0; i < rc_m68k_wlog.n; i++)
        if (rc_m68k_wlog.p[i] == p)
            return;
    if (rc_m68k_wlog.n == 16)
    {
        rc_m68k_wlog.overflow = 1;
        return;
    }
    rc_m68k_wlog.p[rc_m68k_wlog.n] = p;
    rc_m68k_wlog.old[rc_m68k_wlog.n++] = *p;
}

/* rc.c: the interrupt acknowledge, and the slow side of the bus */
int rc_m68k_int_ack(int level);
unsigned rc_m68k_read16_slow(unsigned a);
unsigned rc_m68k_read8_slow(unsigned a);
void rc_m68k_write16_slow(unsigned a, unsigned v);
void rc_m68k_write8_slow(unsigned a, unsigned v);

static inline RC_INLINE_HOT unsigned rc_m68k_read16(unsigned a)
{
    const uint8_t *p = mm_m68k_blk[(a >> 16) & 0xff]->rd[(a >> 11) & 31];
    if (p)
        return *(const uint16_t *)(p + (a & 0x7fe));
    return rc_m68k_read16_slow(a & 0xffffff);
}

/* a 68000 reads what it is going to clear: some boards count on it */
static inline RC_INLINE_HOT void rc_m68k_clr(unsigned a)
{
    if (!mm_m68k_blk[(a >> 16) & 0xff]->wr[(a >> 11) & 31])
        (void)rc_m68k_read16(a & ~1u);
}

static inline RC_INLINE_HOT unsigned rc_m68k_fetch16(unsigned a)
{
    return rc_m68k_read16(a);
}

static inline RC_INLINE_HOT unsigned rc_m68k_fetch32(unsigned a)
{
    return (rc_m68k_fetch16(a) << 16) | rc_m68k_fetch16(a + 2);
}

static inline RC_INLINE_HOT unsigned rc_m68k_read8(unsigned a)
{
    const uint8_t *p = mm_m68k_blk[(a >> 16) & 0xff]->rd[(a >> 11) & 31];
    if (p)
        return p[(a & 0x7ff) ^ 1];
    return rc_m68k_read8_slow(a & 0xffffff);
}

static inline RC_INLINE_HOT unsigned rc_m68k_read32(unsigned a)
{
    return (rc_m68k_read16(a) << 16) | rc_m68k_read16(a + 2);
}

static inline RC_INLINE_HOT void rc_m68k_write16(unsigned a, unsigned v)
{
    uint8_t *w = mm_m68k_blk[(a >> 16) & 0xff]->wr[(a >> 11) & 31];
    if (w)
    {
        uint16_t *p = (uint16_t *)(w + (a & 0x7fe));
        if (*p != (uint16_t)v)
        {
            rc_m68k_log(p);
            *p = (uint16_t)v;
        }
        return;
    }
    rc_m68k_write16_slow(a & 0xffffff, v);
}

static inline RC_INLINE_HOT void rc_m68k_write8(unsigned a, unsigned v)
{
    uint8_t *w = mm_m68k_blk[(a >> 16) & 0xff]->wr[(a >> 11) & 31];
    if (w)
    {
        uint16_t *p = (uint16_t *)(w + (a & 0x7fe));
        uint8_t *b = &((uint8_t *)p)[(a & 1) ^ 1];
        if (*b != (uint8_t)v)
        {
            rc_m68k_log(p);
            *b = (uint8_t)v;
        }
        return;
    }
    rc_m68k_write8_slow(a & 0xffffff, v);
}

static inline RC_INLINE_HOT void rc_m68k_write32(unsigned a, unsigned v)
{
    rc_m68k_write16(a, v >> 16);
    rc_m68k_write16(a + 2, v & 0xffff);
}
#ifdef __cplusplus
}
#endif

#endif
