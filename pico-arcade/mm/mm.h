/* What the board (main.cpp) and the host harness see of the emulator. */
#ifndef MM_H
#define MM_H
#include <stdint.h>

struct game_driver;

/* The canvas: the framework's 320x240. */
#define MM_CANVAS_W 320
#define MM_CANVAS_H 240
enum mm_fmt_t { MM_FMT_RGB555 = 0, MM_FMT_RGB444, MM_FMT_RGB565 };

/* a player's controls, active high; player 2's are << 16 */
enum { MM_UP = 1, MM_DOWN = 2, MM_LEFT = 4, MM_RIGHT = 8, MM_B1 = 0x10, MM_B2 = 0x20, MM_B3 = 0x40, MM_B4 = 0x80, MM_START = 0x100, MM_COIN = 0x200, MM_SERVICE = 0x400, MM_B5 = 0x800 /* L */, MM_B6 = 0x1000 /* R */ };

typedef void (*mm_dir_cb)(void *arg, const char *name, uint32_t size, int is_dir);
typedef struct
{
    void *ctx;
    int (*list_dir)(void *ctx, const char *dir, mm_dir_cb cb, void *arg);
    void *(*open)(void *ctx, const char *path);
    uint32_t (*size)(void *ctx, void *file);
    int (*read_at)(void *ctx, void *file, uint32_t offset, void *buf, uint32_t len);
    void (*close)(void *ctx, void *file);
    void *(*alloc)(void *ctx, uint32_t size); /* the loader's scratch memory; NULL: malloc */
    void (*free)(void *ctx, void *p);
} mm_io_t;

/* The games of this program (games_*.cpp): each with its versions, in order
 * of preference. */
#define MM_MAX_VARIANTS 16
struct mm_title_t
{
    const char *title;  /* "Ghosts'n Goblins" */
    const char *folder; /* below /roms/arcade: "GNG" */
    const char *note;   /* shown while it loads, or null */
    const game_driver *const *sets; /* ends with a null */
};
extern const mm_title_t mm_titles[];
extern const int mm_ntitles;
extern const char *const mm_program; /* "picoCapcom" */

const char *mm_set_name(const game_driver *d);  /* "gngt" */
const char *mm_set_title(const game_driver *d); /* "Ghosts'n Goblins (US)" */

/* The first version whose files are all in dir (zips or loose, by CRC), or
 * -1; *files: how many of the first version's files are there. */
int mm_probe(int title, const mm_io_t *io, const char *dir, int *files);
/* The names of up to max files the first version lacks. */
int mm_missing(int title, const mm_io_t *io, const char *dir, const char **names, int max);

/* Memory: hot is SRAM, given once and for all; cold blocks come from alloc and
 * go back at mm_stop. */
void mm_init(mm_fmt_t fmt, int samplerate, void *hot, uint32_t hot_bytes, void *(*cold_alloc)(uint32_t), void (*cold_free)(void *));
/* 0, or what went wrong. */
const char *mm_start(int title, int variant, const mm_io_t *io, const char *dir);
void mm_stop(void);
void mm_reset(void);
uint32_t mm_hot_used(void);

/* What the running game keeps with its battery (or in its EEPROM), piece by
 * piece: 0 after the last one. To be read back before mm_reset(). */
int mm_nvram(int k, uint8_t **data, uint32_t *bytes);
/* 1 when the game has just set it up for the first time: to be saved. */
int mm_nvram_fresh(void);

/* The DIP switches, as rows of a menu. */
struct mm_dip_t { const char *label; uint8_t count; uint8_t def; const char *names[16]; };
int mm_dips(const mm_dip_t **rows);     /* of the running game */
int mm_dip_get(int row);
void mm_dip_set(int row, int choice);

void mm_run_frame(uint32_t pads);
/* The writes to the sound chips in the frame just run. */
#define MM_MAX_EVENTS 896
int mm_take_events(const uint32_t **events);
/* A frame of sound from those: n stereo samples. */
void mm_sound_frame(const uint32_t *events, int nevents, int16_t *audio, int n);
void mm_sound_reset(void);

/* The picture. rot: 0 upright; 1, 2: a vertical game for a monitor turned
 * clockwise or counterclockwise. */
void mm_set_rotation(int rot);
bool mm_is_vertical(void);
/* a game that reads what its picture's drawing found (collisions): no frame of it may be left out */
bool mm_must_draw(void);
/* Draws the canvas's rows y0..y1-1 at fb (the pixel (0, y0)); call it from top
 * to bottom, 16 rows or fewer at a time. Black outside the picture. */
/* The canvas the rows are drawn for: 320x240 unless set otherwise (at most 320
 * wide). mm_picture_size: the running game's picture as it is shown now. */
extern int mm_canvas_w, mm_canvas_h;
void mm_picture_size(int *w, int *h);
void mm_render_rows(uint16_t *fb, int stride, int y0, int y1);

extern uint32_t mm_prof[8];
uint32_t mm_dropped_events(void);
#endif
