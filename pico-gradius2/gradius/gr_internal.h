/*
 * Core internals: the machine state shared by the core's files.
 *
 * One machine runs at a time; its state is a single struct, `m`, for the main
 * CPUs and the video, and the sound board's own (gr_sound.c), which may run on
 * another core. The 68000s' RAM is kept as 16-bit words in the host's byte
 * order, so a word at address A is ram[A >> 1] and the byte at A is
 * ((uint8_t *)ram)[A ^ 1].
 */
#ifndef GR_INTERNAL_H
#define GR_INTERNAL_H

#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "gr.h"
#include "gr_port.h"

/* The picture is raster lines 16..239; a frame starts at line 240. */
#define GR_FIRST_LINE 16
#define GR_VBLANK_LINE 240

typedef struct
{
    int set; /* gr_set_id_t, or -1 */
    int variant;
    int gradius3;
    gr_fmt_t fmt;
    int samplerate;

    const uint8_t *part[GR_P_COUNT];

    /* RAM shared by the boards' layouts. Twin16: work RAM of CPU A and B, the
     * communication RAM. Gradius III the same: 040000, 100000 of CPU B, the
     * shared RAM. */
    uint16_t work[2][0x2000] __attribute__((aligned(4)));
    uint16_t share[0x2000] __attribute__((aligned(4)));
    union
    {
        struct
        {
            uint16_t fix[0x2000];    /* 100000-103fff */
            uint16_t video[2][0x1000]; /* 120000-121fff, 122000-123fff */
            uint16_t sprite[0x2000]; /* 140000-143fff, seen by both */
            uint16_t sprite_wait[0x800], sprite_show[0x800]; /* MAME's m_sprite_buffer, and what is drawn */
        } t;
        struct
        {
            uint8_t k52[0x4000];
            uint8_t obj[0x400];
        } g;
    } __attribute__((aligned(4)));
    uint16_t pal[0x800]; /* Twin16: the low bytes of 080000-080fff; Gradius III: words */
    uint8_t pal_dirty;

    /* in PSRAM: Twin16 the characters of the layers (256 KB) and the sprite
     * RAM (128 KB); Gradius III the K052109's characters (128 KB) */
    uint16_t *tiles;
    uint16_t *sprite_ram;

    uint16_t rega, regb;  /* Twin16: CPUA_register, CPUB_register */
    uint16_t video_reg;   /* 0c0000 */
    uint16_t scroll[6];   /* x, y of the sprites, layer 0, layer 1 */
    uint8_t need_process;
    int32_t busy_until;   /* the sprite chip's busy flag, in cycles of the frame */
    uint8_t priority, irqa_on, irqb_mask, sub_running; /* Gradius III */
    uint8_t k51937[8];

    uint8_t dsw[GR_DIP_PORTS];
    uint32_t inputs;

    /* the frame: lines, cycles a line, and the cycles done at the start of the
     * slice being run */
    int lines, per_line;
    int32_t frame_cycle, frame_cycles;

    gr_event_t events[GR_MAX_EVENTS];
    int nevents;

    gr_stats_t stats;
    uint32_t fast_bytes;
} gr_t;

extern gr_t m;

/* gr_video.c */
void gr_video_init(void);

/* gr_sound.c */
int gr_sound_memory(gr_alloc_fn fast);
void gr_sound_start(void);

/* --- Profiling: in GR_FRAME_STATS builds, CPU cycles summed per part of the
 * frame into gr_prof[]: 0 the main CPUs, 1 the sound board, 2 the YM2151, 4
 * drawing (5 the layers and 6 the sprites included). */
#if GR_FRAME_STATS
#define GR_NPROF 8
extern uint32_t gr_prof[GR_NPROF];
uint32_t gr_cycles(void);
#define GR_PROF_START(t) const uint32_t t = gr_cycles()
#define GR_PROF_ADD(i, t) (gr_prof[i] += gr_cycles() - (t))
#else
#define GR_PROF_START(t) ((void)0)
#define GR_PROF_ADD(i, t) ((void)0)
#endif

#endif
