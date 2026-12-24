/*
 * What a laserdisc game gives the program around it: its files, its options,
 * and its board, which runs one video field (1/59.94 s) at a time. One game
 * runs at a time, in the one block of memory the program keeps for it.
 *
 * All games share the laserdisc player (ldplayer.h); what differs is how the
 * board talks to it (ldv1000.h, pr8210.h, ldp1450.h) and the graphics the
 * board puts over the picture, given row by row as numbers of colours, 0
 * where the picture is seen.
 */
#ifndef LD_GAME_H
#define LD_GAME_H

#include <stdbool.h>
#include <stdint.h>

#include "ldplayer.h"

#ifdef __cplusplus
extern "C" {
#endif

/* inputs, active high */
#define LD_UP 0x0001
#define LD_DOWN 0x0002
#define LD_LEFT 0x0004
#define LD_RIGHT 0x0008
#define LD_B1 0x0010
#define LD_B2 0x0020
#define LD_START1 0x0100
#define LD_START2 0x0200
#define LD_COIN 0x0400
#define LD_SERVICE 0x1000

typedef struct
{
    const char *name; /* used in messages only: files are known by size and CRC */
    uint32_t crc;
    uint32_t size, offset; /* in the game's memory */
    uint8_t set;           /* the version it belongs to, 0xff: every one */
} ld_romfile_t;

#define LD_MAX_ROMFILES 16
/* offsets from here on are in ld_ext, the game's memory in PSRAM */
#define LD_EXT 0x100000
/* a version of none: a file the game also runs without */
#define LD_OPTIONAL 0xfe
#define LD_MAX_DIPS 8

typedef struct
{
    const char *label;
    const char *const *names;
    uint8_t count, def;
} ld_dip_t;

typedef struct ld_game
{
    const char *title, *maker, *folder; /* /roms/arcade/<folder> */
    const char *zip;            /* MAME's set */
    const char *disc;           /* the converted disc */
    const char *from;           /* Daphne's framefile */
    const ld_romfile_t *roms;
    uint8_t nroms, nsets; /* the first option chooses the version when there are several */
    uint32_t rom_bytes;   /* of the game's memory, filled by the loader */
    const ld_dip_t *dips;
    uint8_t ndips;
    uint8_t coins;        /* a credit takes this many */
    uint16_t disc_gain;   /* of the disc's sound, Q8 */
    /* mem: LD_MEM bytes, the ROMs at their offsets */
    void (*init)(uint8_t *mem, const uint8_t *dips, uint32_t samplerate);
    void (*reset)(void);
    void (*field)(uint16_t inputs, int16_t *audio, int n);
    /* a row (0..239) of what lies over the picture; false: nothing there */
    bool (*overlay)(int y, uint8_t row[320]);
    uint8_t *(*nvram)(uint32_t *size); /* may be NULL */
    uint32_t ext;     /* bytes of PSRAM it needs besides, 0: it runs without */
    bool with_picture; /* what it draws moves: it changes together with the picture */
} ld_game_t;

#ifdef LD_HOST
#define LD_MEM (72 * 1024) /* its pointers are twice as long */
#else
#define LD_MEM (68 * 1024)
#endif
#define LD_EXT_MAX (2 * 1024 * 1024)

extern uint8_t *ld_ext; /* LD_EXT_MAX bytes of PSRAM, NULL on boards without */

/* the player, and what lies over its picture */
extern ldplayer_t ld_player;
extern uint32_t ld_overlay_serial;      /* changes when a row may have changed */
extern uint8_t ld_overlay_rgb[32][3];
extern bool ld_blank;                   /* the board hides the picture */
extern void (*ld_trace)(const char *what, uint32_t value); /* for the host harness */

static inline void ld_log(const char *what, uint32_t value)
{
    if (ld_trace)
        ld_trace(what, value);
}

extern const ld_game_t *const ld_games[];
extern const int ld_ngames;

#ifdef __cplusplus
}
#endif

#endif
