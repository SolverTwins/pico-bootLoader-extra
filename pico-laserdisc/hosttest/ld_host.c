/*
 * Runs a game on a PC the way the program does: its ROMs through the same
 * loader, its disc through the same decoder.
 *
 *   ld_host <folder> <romdir> <disc.pld or -> <fields> [options]
 *     -k F:keys:N  hold keys (UDLR 1 2 s S c v) for N fields from field F
 *     -d N DIR     write every Nth field as DIR/fNNNNN.ppm (-from F: from F on)
 *     -w FILE      the sound as WAV
 *     -o I=V       option I set to V
 *     -l           log what goes to and from the player
 *     -pc          the CPU's place at the end
 */
#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>

#include "game.h"
#include "ldstream.h"
#include "romload.h"

static uint32_t field;
static int logging;
static void on_trace(const char *what, uint32_t v)
{
    if (logging)
        printf("%6u %s %u (%02x)\n", field, what, v, v);
}
static int list_dir(void *ctx, const char *dir, dl_dir_cb cb, void *arg)
{
    DIR *d = opendir(dir);
    struct dirent *e;
    char p[1024];
    struct stat st;
    (void)ctx;
    if (!d)
        return 0;
    while ((e = readdir(d)))
    {
        snprintf(p, sizeof(p), "%s/%s", dir, e->d_name);
        if (!stat(p, &st))
            cb(arg, e->d_name, (uint32_t)st.st_size, S_ISDIR(st.st_mode));
    }
    closedir(d);
    return 1;
}
static void *h_open(void *c, const char *p) { (void)c; return fopen(p, "rb"); }
static uint32_t h_size(void *c, void *f) { (void)c; fseek(f, 0, SEEK_END); return (uint32_t)ftell(f); }
static int h_read(void *c, void *f, uint32_t o, void *b, uint32_t n) { (void)c; fseek(f, o, SEEK_SET); return (int)fread(b, 1, n, f); }
static void h_close(void *c, void *f) { (void)c; fclose(f); }
static int disc_read(void *c, uint32_t o, void *b, uint32_t n) { fseek(c, o, SEEK_SET); return (int)fread(b, 1, n, c); }
char getcharslicefrom8x8font(char c, int row);
uint8_t ld_font(int c, int line) { return c < 32 || c > 126 ? 0 : (uint8_t)getcharslicefrom8x8font((char)c, line); }

int main(int argc, char **argv)
{
    if (argc < 5)
        return 1;
    const ld_game_t *g = NULL;
    for (int i = 0; i < ld_ngames; i++)
        if (!strcmp(ld_games[i]->folder, argv[1]))
            g = ld_games[i];
    if (!g)
        return 1;
    const uint32_t n = (uint32_t)atoi(argv[4]);
    static uint8_t mem[LD_MEM], pic[320 * 240];
    uint8_t dips[LD_MAX_DIPS];
    for (int i = 0; i < g->ndips; i++)
        dips[i] = g->dips[i].def;
    struct { uint32_t at, len; uint16_t k; } key[256];
    int nkeys = 0, every = 0;
    uint32_t from = 0;
    const char *dir = NULL, *wav = NULL;
    for (int a = 5; a < argc; a++)
    {
        if (!strcmp(argv[a], "-k"))
        {
            char ks[32];
            unsigned at, len = 8;
            sscanf(argv[++a], "%u:%31[^:]:%u", &at, ks, &len);
            uint16_t k = 0;
            for (char *q = ks; *q; q++)
                k |= *q == 'U' ? LD_UP : *q == 'D' ? LD_DOWN : *q == 'L' ? LD_LEFT : *q == 'R' ? LD_RIGHT : *q == '1' ? LD_B1
                     : *q == '2' ? LD_B2 : *q == 's' ? LD_START1 : *q == 'S' ? LD_START2 : *q == 'c' ? LD_COIN : LD_SERVICE;
            key[nkeys].at = at; key[nkeys].len = len; key[nkeys++].k = k;
        }
        else if (!strcmp(argv[a], "-d")) { every = atoi(argv[++a]); dir = argv[++a]; mkdir(dir, 0755); }
        else if (!strcmp(argv[a], "-from")) from = (uint32_t)atoi(argv[++a]);
        else if (!strcmp(argv[a], "-w")) wav = argv[++a];
        else if (!strcmp(argv[a], "-l")) logging = 1;
        else if (!strcmp(argv[a], "-o")) { int i, v; sscanf(argv[++a], "%d=%d", &i, &v); dips[i] = (uint8_t)v; }
    }
    if (g->ext)
        ld_ext = calloc(1, LD_EXT_MAX);
    const dl_io_t io = {NULL, list_dir, h_open, h_size, h_read, h_close};
    const int set = g->nsets > 1 ? dips[0] : 0;
    const uint32_t need = ld_rom_mask(g, set), got = ld_romload(g, set, mem, &io, argv[2], 0);
    if ((got & need) != need)
    {
        printf("ROMs missing\n");
        return 1;
    }
    static ldstream_t disc;
    ldstream_t *dp = NULL;
    FILE *df = strcmp(argv[3], "-") ? fopen(argv[3], "rb") : NULL;
    if (df)
    {
        const ldstream_io_t dio = {disc_read, df, df};
        const int e = ldstream_open(&disc, &dio, h_size(NULL, df), NULL, 1 << 20, 8192, pic, 735);
        if (e) { printf("disc error %d\n", e); return 1; }
        dp = &disc;
        printf("disc %u-%u at %u\n", ldstream_first_frame(dp), ldstream_last_frame(dp), disc.hdr.fps_num / disc.hdr.fps_den);
    }
    ld_trace = on_trace;
    ld_player.trace = (void (*)(void *, const char *, uint32_t))0;
    ldp_init(&ld_player, dp, 1, 54000);
    g->init(mem, dips, 44100);
    FILE *wf = wav ? fopen(wav, "wb") : NULL;
    if (wf)
    {
        const uint32_t b = n * 735 * 2;
        const uint32_t h[11] = {0x46464952, b + 36, 0x45564157, 0x20746d66, 16, 0x00010001, 44100, 88200, 0x00100002, 0x61746164, b};
        fwrite(h, 1, 44, wf);
    }
    static uint8_t shown[320 * 240];
    static uint16_t spal[256];
    uint32_t pics = 0, late = 0;
    double busy = 0;
    int last_state = -1;
    for (field = 0; field < n; field++)
    {
        const uint32_t display = ldp_display_frame(&ld_player);
        if (dp && ldstream_picture_due(dp, display))
        {
            memcpy(shown, pic, sizeof(pic));
            memcpy(spal, disc.palette, sizeof(spal));
            late += display != disc.buf_frame;
            pics++;
            ldstream_picture_shown(dp);
        }
        uint16_t in = 0;
        for (int i = 0; i < nkeys; i++)
            if (field >= key[i].at && field < key[i].at + key[i].len)
                in |= key[i].k;
        int16_t audio[735] = {0};
        struct timespec t0, t1;
        clock_gettime(CLOCK_MONOTONIC, &t0);
        g->field(in, audio, 735);
        clock_gettime(CLOCK_MONOTONIC, &t1);
        extern uint32_t gott_pc(int);
        if (getenv("PC") && field % atoi(getenv("PC")) == 0)
            printf("%6u at %05x %04x %04x\n", field, gott_pc(0), gott_pc(1), gott_pc(2));
        busy += (t1.tv_sec - t0.tv_sec) * 1e3 + (t1.tv_nsec - t0.tv_nsec) / 1e6;
        if (logging && (int)ld_player.state != last_state)
        {
            last_state = ld_player.state;
            printf("%6u player state %d frame %u target %u audio %d%d\n", field, last_state, ld_player.frame, ld_player.target, ld_player.audio1, ld_player.audio2);
        }
        if (dp && ldp_audio_on(&ld_player))
            ldstream_audio_render(dp, audio, 735, g->disc_gain);
        if (wf)
            fwrite(audio, 2, 735, wf);
        for (int i = 0; dp && i < 4000 && ldstream_step(dp, ldp_display_frame(&ld_player), ld_player.state == LDP_PLAYING, 65536); i++)
            ;
        if (every && field >= from && field % (uint32_t)every == 0)
        {
            char p[600];
            snprintf(p, sizeof(p), "%s/f%05u.ppm", dir, field);
            FILE *f = fopen(p, "wb");
            fprintf(f, "P6\n320 240\n255\n");
            for (int y = 0; y < 240; y++)
            {
                uint8_t row[320], o[960];
                const bool any = g->overlay(y, row);
                for (int x = 0; x < 320; x++)
                {
                    const uint16_t c = ld_blank || ld_player.state == LDP_PARKED ? 0 : spal[shown[320 * y + x]];
                    if (any && row[x])
                        memcpy(o + 3 * x, ld_overlay_rgb[row[x]], 3);
                    else
                    {
                        o[3 * x] = (uint8_t)((c >> 10 & 31) * 255 / 31);
                        o[3 * x + 1] = (uint8_t)((c >> 5 & 31) * 255 / 31);
                        o[3 * x + 2] = (uint8_t)((c & 31) * 255 / 31);
                    }
                }
                fwrite(o, 1, 960, f);
            }
            fclose(f);
        }
    }
    extern uint8_t dl2_touched[512];
    extern uint32_t dl2_pc(void);
    if (!strcmp(g->folder, "DLAIR2"))
    {
        printf("pc %05x, other memory:", dl2_pc());
        for (int i = 0; i < 512; i++)
            if (dl2_touched[i])
                printf(" %05x:%d", i << 11, dl2_touched[i]);
        printf("\n");
    }
    if (wf)
        fclose(wf);
    printf("%u pictures, %u late, %u seeks, %u errors, %.3f ms a field\n", pics, late, disc.seeks, disc.checksum_errors + disc.format_errors, busy / n);
    return 0;
}
