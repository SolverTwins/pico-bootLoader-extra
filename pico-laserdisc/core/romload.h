/*
 * ROM set loader.
 *
 * Finds the ROMs of a game's version (game.h) in a directory, either inside a zip (merged, split or non-merged; the
 * clone subfolders of a merged set are simply not matched) or as loose files.
 * Files are identified by size and CRC32 only, so their names do not matter.
 *
 * The file system is reached through dl_io_t, so the same code runs on FatFs
 * on the board and on stdio in the host harness. Large buffers are taken from
 * the heap, never the stack: the inflate state alone is about 11 KB.
 */
#ifndef ROMLOAD_H
#define ROMLOAD_H

#include <stdint.h>

#include "game.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef void (*dl_dir_cb)(void *arg, const char *name, uint32_t size, int is_dir);

typedef struct
{
    void *ctx;
    /* Calls cb for every entry of dir; returns 0 when dir cannot be opened. */
    int (*list_dir)(void *ctx, const char *dir, dl_dir_cb cb, void *arg);
    void *(*open)(void *ctx, const char *path);
    uint32_t (*size)(void *ctx, void *file);
    /* Returns the number of bytes read, or -1. */
    int (*read_at)(void *ctx, void *file, uint32_t offset, void *buf, uint32_t len);
    void (*close)(void *ctx, void *file);
} dl_io_t;

/* The files a version needs, one bit each */
uint32_t ld_rom_mask(const ld_game_t *g, int set);

/* Searches dir: the game's zip first, then any other .zip, then loose files.
 * `found` is the mask of files already loaded (bit i = g->roms[i]); the
 * updated mask is returned, ld_rom_mask() when the version is complete. */
uint32_t ld_romload(const ld_game_t *g, int set, uint8_t *mem, const dl_io_t *io, const char *dir, uint32_t found);

#ifdef __cplusplus
}
#endif

#endif
