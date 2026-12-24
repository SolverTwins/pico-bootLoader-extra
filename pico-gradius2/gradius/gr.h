/*
 * Konami's Twin16 (Vulcan Venture / Gradius II, 1988; Devil World, 1987) and
 * Gradius III (1989), the emulated boards, for the Frens family of RP2350
 * emulators.
 *
 * Plain C with no Pico dependencies: the same sources build for the board and
 * for the host harness in hosttest/. One set runs at a time.
 *
 * The boards, after MAME's konami/twin16.cpp (Phil Stroffolino) and
 * konami/gradius3.cpp (Nicola Salmoria):
 *   - Twin16: two 68000s at 9.216 MHz that share RAM and interrupt each other;
 *     a text layer, two layers of 64x64 characters whose pixels are in RAM
 *     (256 KB), and up to 512 sprites of 16x16 to 128x128;
 *   - Gradius III: two 68000s at 10 MHz, a K052109 with its characters in RAM
 *     (128 KB) and a K051960 with zoomable sprites;
 *   - both: a Z80 at 3.58 MHz with a YM2151 and a K007232, on the Twin16 a
 *     uPD7759 too, fed by a latch and an interrupt.
 * The picture is 320x224, horizontal.
 *
 * Memory: 3 to 4 MB of ROMs and up to 384 KB of character RAM, in PSRAM; the
 * rest of the machine's RAM is in SRAM.
 *
 * A frame runs from the start of vblank to the start of the next (gr.c), and
 * the picture is then drawn from the RAM as it is, in bands of rows
 * (gr_video.c). The main CPUs only talk to the sound board through the latch
 * and its interrupt, so it runs a frame after them, from the frame's list of
 * timestamped events (gr_sound.c), on the board on core1.
 */
#ifndef GR_CORE_H
#define GR_CORE_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* The picture. */
#define GR_W 320
#define GR_H 224

typedef enum
{
    GR_SET_GRADIUS2 = 0,
    GR_SET_VULCAN,
    GR_SET_GRADIUS3,
    GR_SET_DEVILW,
    GR_SET_COUNT
} gr_set_id_t;

/* Pixel format of the canvas: RGB555 on HSTX, RGB444 on PicoDVI, RGB565 on
 * the host. */
typedef enum
{
    GR_FMT_RGB555 = 0,
    GR_FMT_RGB444,
    GR_FMT_RGB565
} gr_fmt_t;

/* Inputs, active high; a player's in the bits of the board's ports. */
#define GR_IN_LEFT 0x01 /* P1 in bits 0..6, P2 the same in bits 8..14 */
#define GR_IN_RIGHT 0x02
#define GR_IN_UP 0x04
#define GR_IN_DOWN 0x08
#define GR_IN_B1 0x10 /* power-up; Devil World: start, power-up */
#define GR_IN_B2 0x20 /* shoot; attack */
#define GR_IN_B3 0x40 /* missile; jump */
#define GR_IN_P2(b) ((uint32_t)(b) << 8)
#define GR_IN_START1 0x10000u
#define GR_IN_START2 0x20000u
#define GR_IN_COIN1 0x40000u
#define GR_IN_COIN2 0x80000u
#define GR_IN_SERVICE 0x100000u

/* --- File access, implemented by the board (FatFs) and the host (stdio) --- */

typedef void (*gr_dir_cb)(void *arg, const char *name, uint32_t size, int is_dir);

typedef struct
{
    void *ctx;
    /* Calls cb for every entry of dir; returns 0 when dir cannot be opened. */
    int (*list_dir)(void *ctx, const char *dir, gr_dir_cb cb, void *arg);
    void *(*open)(void *ctx, const char *path);
    uint32_t (*size)(void *ctx, void *file);
    /* Returns the number of bytes read, or -1. */
    int (*read_at)(void *ctx, void *file, uint32_t offset, void *buf, uint32_t len);
    void (*close)(void *ctx, void *file);
    /* The loader's scratch memory, all freed before it returns: the list of a
     * folder's files (6.5 KB), a 4 KB read buffer and the inflate state (about
     * 8 KB). NULL for malloc and free. */
    void *(*alloc)(void *ctx, uint32_t size);
    void (*free)(void *ctx, void *p);
} gr_io_t;

/* --- The ROM sets ----------------------------------------------------------- */

/* The machine's data, as the machine reads it, each part built from the files
 * of its own region. */
typedef enum
{
    GR_P_MAIN = 0, /* CPU A's ROM, 16-bit words in the host's order, 256 KB */
    GR_P_SUB,      /* CPU B's, 256 KB or 1 MB */
    GR_P_SOUND,    /* the Z80's */
    GR_P_FIX,      /* Twin16: the text layer's characters, 16 KB */
    GR_P_GFX,      /* the sprites' pixels, 2 MB, 16-bit words */
    GR_P_DATA,     /* Devil World: tile data CPU B reads, 128 KB, words */
    GR_P_PCM,      /* the K007232's samples */
    GR_P_UPD,      /* Twin16: the uPD7759's */
    GR_P_COUNT
} gr_part_t;

/* How a file's bytes are laid out in its part */
#define GR_L_PLAIN 1
#define GR_L_BYTE2 2 /* every other byte, of big-endian words: MAME's ROM_LOAD16_BYTE */
#define GR_L_BYTE4 4 /* a byte of four: ROM_LOAD32_BYTE */
#define GR_L_WORD4 5 /* two bytes of four: ROM_LOAD32_WORD */

typedef struct
{
    const char *name; /* MAME's name, for messages */
    uint32_t crc;
    uint32_t size;
    uint8_t region;  /* gr_part_t */
    uint8_t skip;    /* GR_L_* */
    uint32_t offset; /* in the part, as MAME's */
    /* 0: every variant of the set needs the file; else the variants (bit v)
     * whose own file it is */
    uint8_t variants;
} gr_romfile_t;

#define GR_MAX_VARIANTS 8

/* The DIP switches, as rows of a menu. A variant's ports hold every switch of
 * the board, and only the ones listed here are offered. */
typedef enum
{
    GR_DIP_DSW1 = 0,
    GR_DIP_DSW2,
    GR_DIP_DSW3,
    GR_DIP_PORTS
} gr_dip_port_t;

typedef struct
{
    const char *label;        /* "Lives" */
    const char *help;         /* at most 40 characters */
    uint8_t port;             /* gr_dip_port_t */
    uint8_t mask;             /* its bits in that port */
    uint8_t count;            /* its choices */
    const char *const *names; /* what each choice is shown as */
    const uint8_t *values;    /* the bits of each choice */
} gr_dip_t;

typedef struct
{
    const char *title;   /* "Gradius II" */
    const char *folder;  /* below /roms/arcade: "GRADIUS2" */
    const char *mameset; /* "gradius2": the zip the set is usually found in */
    const char *variant_set[GR_MAX_VARIANTS];
    const char *variant_name[GR_MAX_VARIANTS];
    uint8_t nvariants;
    uint8_t gradius3; /* the board: Gradius III's, or the Twin16 */
    uint8_t slices;   /* the two CPUs take turns so many times a line */
    const gr_romfile_t *files;
    uint8_t nfiles;
    uint8_t dsw[GR_DIP_PORTS]; /* MAME's defaults */
    uint32_t part_size[GR_P_COUNT];
    uint32_t tile_ram; /* bytes of RAM in PSRAM: gr_start's `slow` */
    const gr_dip_t *dips;
    uint8_t ndips;
} gr_set_info_t;

extern const gr_set_info_t gr_sets[GR_SET_COUNT];

/* The ports (GR_DIP_PORTS bytes) a variant starts with: MAME's defaults. */
void gr_dip_defaults(gr_set_id_t set, int variant, uint8_t *ports);

/* The choice these ports hold for a switch, or -1 if they hold none of them. */
int gr_dip_choice(const gr_dip_t *d, const uint8_t *ports);

/* Puts a choice of a switch into the ports. */
void gr_dip_select(const gr_dip_t *d, uint8_t *ports, int choice);

/* A mask of a set's files: bit i = files[i]. */
typedef uint64_t gr_files_t;

/* The files of the set's variant v (all of the set's files that variant v
 * needs). */
gr_files_t gr_variant_files(gr_set_id_t set, int v);

/* The first variant (in order of preference) whose files are all in found, or
 * -1. */
int gr_variant_found(gr_set_id_t set, gr_files_t found);

/* The variant closest to complete: for listing the missing files. */
int gr_variant_nearest(gr_set_id_t set, gr_files_t found);

/* The mask of the set's files present in dir (and dir/<mameset>, and
 * dir/<variant set> for an unzipped merged set), from the zip directories and
 * the names and sizes of loose files, without loading anything. A loose file
 * with another name is read for its CRC. */
gr_files_t gr_probe(gr_set_id_t set, const gr_io_t *io, const char *dir);

/* The same, but with every loose file read for its CRC: whether the files are
 * good, before the flash store is erased for them. */
gr_files_t gr_verify(gr_set_id_t set, const gr_io_t *io, const char *dir);

/* The ROM loader: loads the files in `want` from dir, each to dest(arg, i)
 * (i = its index in the set's files), which may return NULL to skip one.
 * Returns the mask of the wanted files found. */
gr_files_t gr_load_files(gr_set_id_t set, gr_files_t want, const gr_io_t *io, const char *dir,
                           uint8_t *(*dest)(void *arg, int i), void *arg);

/* Loads the set's variant v from dir into memory from alloc (the parts, at
 * most 4 MB, and at most 2 MB more while loading; on the board PSRAM), one
 * part after another. Fills parts[] and returns the mask of files found; the
 * parts are complete only when the variant's files are all in it. */
gr_files_t gr_load(gr_set_id_t set, int v, const gr_io_t *io, const char *dir, void *(*alloc)(uint32_t),
                   void (*free_fn)(void *), const uint8_t **parts);

/* --- Life cycle ------------------------------------------------------------ */

/* Once, before anything else. */
void gr_init(gr_fmt_t fmt, int samplerate);

/* Memory the core keeps while a set runs, in SRAM: the sound board's (needed,
 * GR_FAST_MIN bytes at most), then the sound CPU's ROM and pages of the main
 * CPUs' ROMs, while there is any: NULL when it cannot be had. */
typedef void *(*gr_alloc_fn)(uint32_t size);
#define GR_FAST_MIN (28 * 1024)

/* Starts the machine on the parts (which must stay where they are) and
 * gr_sets[set].tile_ram bytes at `slow`. Returns 0 when it cannot. */
int gr_start(gr_set_id_t set, int variant, const uint8_t *const *parts, void *slow, gr_alloc_fn fast);

/* Nothing runs any more: the parts may go. */
void gr_stop(void);

/* The running set, or -1. */
int gr_running(void);

/* Power-on reset. */
void gr_reset(void);

/* The DIP switches (GR_DIP_PORTS bytes), seen the next time the game reads
 * them. gr_start sets the defaults. */
void gr_set_dips(const uint8_t *ports);

/* --- Running --------------------------------------------------------------- */

/* Runs a frame of the main CPUs with these inputs (GR_IN_*): from the start of
 * vblank to the start of the next. */
void gr_run_frame(uint32_t inputs);

/* Something the main CPU did to the sound board, at its time in the frame, in
 * 1/65536 of a frame. */
typedef struct
{
    uint16_t time;
    uint8_t kind; /* GR_EV_* */
    uint8_t value;
} gr_event_t;

#define GR_EV_LATCH 0 /* the sound latch written */
#define GR_EV_IRQ 1   /* the sound CPU's interrupt */
#define GR_MAX_EVENTS 64

/* The events of the frame just run; they stay valid until the next
 * gr_run_frame. */
int gr_take_events(const gr_event_t **events);

/* The sound board: a frame from those events, n stereo samples (left and
 * right interleaved) at the rate given to gr_init. */
void gr_sound_frame(const gr_event_t *events, int nevents, int16_t *audio, int n);

/* The sound board's own reset (with gr_reset when it runs elsewhere). */
void gr_sound_reset(void);

/* --- Video ------------------------------------------------------------------ */

/* Once per frame, before its bands: the sprite list, the scroll and the
 * colours. */
void gr_render_begin(void);

/* Draws rows y0..y1-1 of the picture; `fb` is the canvas pixel of the
 * picture's (0, y0), `stride` the canvas width in pixels. */
void gr_render_rows(uint16_t *fb, int stride, int y0, int y1);

/* --- Diagnostics ------------------------------------------------------------ */

typedef struct
{
    uint32_t main_pc, sub_pc, sound_pc;
    uint32_t latch_writes, sound_irqs;
    uint32_t sprites_drawn; /* last frame */
    uint32_t palette_rebuilds;
} gr_stats_t;

const gr_stats_t *gr_stats(void);

/* The core's SRAM use: the bytes from `fast` at the last gr_start. */
uint32_t gr_fast_bytes(void);

#ifdef __cplusplus
}
#endif

#endif
