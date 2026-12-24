/*
 * Host harness: loads a set through the same loader as the firmware, runs it,
 * dumps frames as PPM (320x240) and the audio as WAV.
 *
 *   ./hosttest/gr_host <romroot> <set folder> <frames> <dump-every-N> [outdir] [options]
 *
 *   --variant N        the version of the set; by default the first found
 *   --wav FILE         the audio (stereo, 16-bit, 44.1 kHz)
 *   --coin F, --start F  a coin, 1P start at frame F, held for 6 frames
 *   --keys F:MASK      hold inputs MASK (GR_IN_*, hex) from frame F for 6 frames
 *   --only ym|pcm|upd  hear only one of the chips
 *   --layers M         draw only the layers (1), the sprites (2), the text (4)
 *   --peek C:ADDR:N    N bytes of CPU C's memory at the end, in hex
 */
#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/stat.h>
#include <time.h>

#include "gr.h"
#include "gr_internal.h"

#define SAMPLERATE 44100
#define SAMPLES_PER_FRAME 735
#define CANVAS_W 320
#define CANVAS_H 240
#define MAX_KEYS 64

extern int gr_video_mask, gr_snd_mask;
unsigned gr_host_peek(int cpu, unsigned a); /* gr.c */

/* The machine's data is kept until the end: no leak reports for it. */
const char *__asan_default_options(void)
{
    return "detect_leaks=0";
}

/* --- stdio implementation of gr_io_t --- */

static int host_list_dir(void *ctx, const char *dir, gr_dir_cb cb, void *arg)
{
    (void)ctx;
    DIR *d = opendir(dir);
    if (!d)
        return 0;
    struct dirent *e;
    while ((e = readdir(d)) != NULL)
    {
        if (e->d_name[0] == '.')
            continue;
        char path[1024];
        snprintf(path, sizeof(path), "%s/%s", dir, e->d_name);
        struct stat st;
        if (stat(path, &st) != 0)
            continue;
        cb(arg, e->d_name, (uint32_t)st.st_size, S_ISDIR(st.st_mode));
    }
    closedir(d);
    return 1;
}

static void *host_open(void *ctx, const char *path)
{
    (void)ctx;
    return fopen(path, "rb");
}

static uint32_t host_size(void *ctx, void *f)
{
    (void)ctx;
    long cur = ftell((FILE *)f);
    fseek((FILE *)f, 0, SEEK_END);
    long n = ftell((FILE *)f);
    fseek((FILE *)f, cur, SEEK_SET);
    return (uint32_t)n;
}

static int host_read_at(void *ctx, void *f, uint32_t ofs, void *buf, uint32_t len)
{
    (void)ctx;
    if (fseek((FILE *)f, ofs, SEEK_SET) != 0)
        return -1;
    return (int)fread(buf, 1, len, (FILE *)f);
}

static void host_close(void *ctx, void *f)
{
    (void)ctx;
    fclose((FILE *)f);
}

/* --- output helpers ------------------------------------------------------ */

static uint32_t rgb565(uint16_t p)
{
    return (uint32_t)(((p >> 11) & 0x1f) * 255 / 31) << 16 | (uint32_t)(((p >> 5) & 0x3f) * 255 / 63) << 8 |
           (uint32_t)((p & 0x1f) * 255 / 31);
}

static void to_rgb32(const uint16_t *fb, uint32_t *out)
{
    for (int i = 0; i < CANVAS_W * CANVAS_H; i++)
        out[i] = rgb565(fb[i]);
}

static void put_rgb(FILE *f, const uint16_t *fb)
{
    static uint32_t px[CANVAS_W * CANVAS_H];
    static uint8_t rgb[CANVAS_W * CANVAS_H * 3];
    to_rgb32(fb, px);
    for (int i = 0; i < CANVAS_W * CANVAS_H; i++)
    {
        rgb[3 * i] = (uint8_t)(px[i] >> 16);
        rgb[3 * i + 1] = (uint8_t)(px[i] >> 8);
        rgb[3 * i + 2] = (uint8_t)px[i];
    }
    fwrite(rgb, 3, CANVAS_W * CANVAS_H, f);
}

static void dump_frame(const char *outdir, int frame, const uint16_t *fb)
{
    char path[1100];
    snprintf(path, sizeof(path), "%s/frame_%05d.ppm", outdir, frame);
    FILE *f = fopen(path, "wb");
    if (!f)
        return;
    fprintf(f, "P6\n%d %d\n255\n", CANVAS_W, CANVAS_H);
    put_rgb(f, fb);
    fclose(f);
}

static void put16(FILE *f, uint16_t v)
{
    fputc(v & 0xff, f);
    fputc(v >> 8, f);
}

static void put32(FILE *f, uint32_t v)
{
    put16(f, v & 0xffff);
    put16(f, v >> 16);
}

static void wav_header(FILE *f, uint32_t samples)
{
    fseek(f, 0, SEEK_SET);
    fwrite("RIFF", 1, 4, f);
    put32(f, 36 + samples * 4);
    fwrite("WAVEfmt ", 1, 8, f);
    put32(f, 16);
    put16(f, 1);
    put16(f, 2);
    put32(f, SAMPLERATE);
    put32(f, SAMPLERATE * 4);
    put16(f, 4);
    put16(f, 16);
    fwrite("data", 1, 4, f);
    put32(f, samples * 4);
}


static double now_s(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return ts.tv_sec + ts.tv_nsec * 1e-9;
}

static const gr_io_t io = {NULL, host_list_dir, host_open, host_size, host_read_at, host_close, NULL, NULL};

/* PSRAM, counted */
static uint64_t mem_now, mem_peak;
static void *big_alloc(uint32_t size)
{
    uint64_t *p = malloc(size + 16);
    p[0] = size;
    mem_now += size;
    if (mem_now > mem_peak)
        mem_peak = mem_now;
    return p + 2;
}
static void big_free(void *p)
{
    uint64_t *h = (uint64_t *)p - 2;
    mem_now -= h[0];
    free(h);
}

/* the board's arena (main.cpp) */
static uint32_t arena_left = 64 * 1024;
static void *fast_alloc(uint32_t size)
{
    if (size > arena_left)
        return NULL;
    arena_left -= size;
    return malloc(size);
}

int main(int argc, char **argv)
{
    const char *pos[5] = {0}, *wav_path = NULL;
    int npos = 0, variant = -1, coin = -1, start = -1, nkeys = 0, key_at[MAX_KEYS];
    unsigned key_mask[MAX_KEYS], peek_cpu = 0, peek_at = 0, peek_n = 0;
    for (int a = 1; a < argc; a++)
    {
        const char *v = a + 1 < argc ? argv[a + 1] : "";
        if (argv[a][0] != '-')
        {
            if (npos < 5)
                pos[npos++] = argv[a];
            continue;
        }
        if (!strcmp(argv[a], "--variant"))
            variant = atoi(v);
        else if (!strcmp(argv[a], "--wav"))
            wav_path = v;
        else if (!strcmp(argv[a], "--coin"))
            coin = atoi(v);
        else if (!strcmp(argv[a], "--start"))
            start = atoi(v);
        else if (!strcmp(argv[a], "--keys") && nkeys < MAX_KEYS)
        {
            if (sscanf(v, "%d:%x", &key_at[nkeys], &key_mask[nkeys]) == 2)
                nkeys++;
        }
        else if (!strcmp(argv[a], "--only"))
            gr_snd_mask = !strcmp(v, "ym") ? 1 : !strcmp(v, "pcm") ? 2 : 4;
        else if (!strcmp(argv[a], "--layers"))
            gr_video_mask = atoi(v);
        else if (!strcmp(argv[a], "--peek"))
            sscanf(v, "%u:%x:%u", &peek_cpu, &peek_at, &peek_n);
        else
        {
            fprintf(stderr, "unknown option %s\n", argv[a]);
            return 1;
        }
        a++;
    }
    if (npos < 4)
    {
        fprintf(stderr, "usage: %s <romroot> <set folder> <frames> <dump-every-N> [outdir] [options]\n", argv[0]);
        return 1;
    }
    int set = -1;
    for (int s = 0; s < GR_SET_COUNT; s++)
        if (!strcasecmp(pos[1], gr_sets[s].folder))
            set = s;
    if (set < 0)
    {
        fprintf(stderr, "no set %s\n", pos[1]);
        return 1;
    }
    const gr_set_info_t *si = &gr_sets[set];
    const int frames = atoi(pos[2]), every = atoi(pos[3]);
    const char *outdir = pos[4] ? pos[4] : "hosttest/out";
    gr_init(GR_FMT_RGB565, SAMPLERATE);
    char dir[1024];
    snprintf(dir, sizeof(dir), "%s/%s", pos[0], si->folder);
    const gr_files_t found = gr_probe((gr_set_id_t)set, &io, dir);
    if (variant < 0)
        variant = gr_variant_found((gr_set_id_t)set, found);
    if (variant < 0)
    {
        const int near = gr_variant_nearest((gr_set_id_t)set, found);
        const gr_files_t missing = gr_variant_files((gr_set_id_t)set, near) & ~found;
        printf("%s is incomplete; for %s these are missing:\n", si->title, si->variant_set[near]);
        for (int i = 0; i < si->nfiles; i++)
            if (missing & ((gr_files_t)1 << i))
                printf("  %s (crc %08x)\n", si->files[i].name, si->files[i].crc);
        return 2;
    }
    const uint8_t *parts[GR_P_COUNT];
    if (gr_load((gr_set_id_t)set, variant, &io, dir, big_alloc, big_free, parts) !=
        gr_variant_files((gr_set_id_t)set, variant))
    {
        printf("loading failed\n");
        return 2;
    }
    void *slow = big_alloc(si->tile_ram);
    if (!gr_start((gr_set_id_t)set, variant, parts, slow, fast_alloc))
    {
        printf("start failed\n");
        return 2;
    }
    printf("%s (%s): %u bytes kept in SRAM, %.2f MB of PSRAM, %.2f at most while loading\n", si->title,
           si->variant_set[variant], gr_fast_bytes(), mem_now / 1048576.0, mem_peak / 1048576.0);
    mkdir(outdir, 0755);
    FILE *wav = wav_path ? fopen(wav_path, "wb") : NULL;
    if (wav)
        wav_header(wav, 0);
    static uint16_t fb[CANVAS_W * CANVAS_H];
    int16_t audio[2 * SAMPLES_PER_FRAME];
    uint32_t total = 0;
    int max_events = 0;
    double te = 0, ts = 0, tr = 0;
    for (int f = 0; f < frames; f++)
    {
        uint32_t in = 0;
        if (coin >= 0 && f >= coin && f < coin + 6)
            in |= GR_IN_COIN1;
        if (start >= 0 && f >= start && f < start + 6)
            in |= GR_IN_START1;
        for (int k = 0; k < nkeys; k++)
            if (f >= key_at[k] && f < key_at[k] + 6)
                in |= key_mask[k];
        const double t0 = now_s();
        gr_run_frame(in);
        const double t1 = now_s();
        const gr_event_t *ev;
        const int n = gr_take_events(&ev);
        if (n > max_events)
            max_events = n;
        gr_sound_frame(ev, n, audio, SAMPLES_PER_FRAME);
        const double t2 = now_s();
        gr_render_begin();
        gr_render_rows(fb + 8 * CANVAS_W, CANVAS_W, 0, GR_H);
        const double t3 = now_s();
        te += t1 - t0;
        ts += t2 - t1;
        tr += t3 - t2;
        if (wav)
        {
            for (int i = 0; i < 2 * SAMPLES_PER_FRAME; i++)
                put16(wav, (uint16_t)audio[i]);
            total += SAMPLES_PER_FRAME;
        }
        if (every && (f + 1) % every == 0)
            dump_frame(outdir, f + 1, fb);
    }
    const gr_stats_t *st = gr_stats();
    printf("ms a frame: CPUs %.2f, sound %.2f, drawing %.2f; pc %06x %06x %04x, latch %u, irqs %u, sprites %u, "
           "events %d at most\n",
           te * 1000 / frames, ts * 1000 / frames, tr * 1000 / frames, st->main_pc, st->sub_pc, st->sound_pc,
           st->latch_writes, st->sound_irqs, st->sprites_drawn, max_events);
    if (peek_n)
    {
        printf("peek ");
        for (unsigned i = 0; i < peek_n; i++)
            printf("%02x", gr_host_peek((int)peek_cpu, peek_at + i));
        printf("\n");
    }
    if (wav)
    {
        wav_header(wav, total);
        fclose(wav);
    }
    return 0;
}
