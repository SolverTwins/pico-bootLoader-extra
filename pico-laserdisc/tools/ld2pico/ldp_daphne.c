/* See ldp_daphne.h. */
#include "ldp_daphne.h"

#include <stdlib.h>
#include <string.h>

#include "ldp_plat.h"
#include "mpeg2.h"

#define STB_VORBIS_HEADER_ONLY
#include "stb_vorbis.c"

typedef struct
{
    int first; /* picture number of its first picture */
    char *path;
} piece_t;

struct ldp_daphne
{
    piece_t *pieces;
    int npieces, last, missing;
    int dnum; /* pictures a second of the disc: dnum / 1001 */
    int width, height;
    /* the piece being read */
    int cur;     /* its index, -1: none */
    int next;    /* the picture (0..) the decoder gives next */
    int ended;
    int vnum;    /* pictures a second of its video, likewise */
    int have;    /* the picture in rgb, -1: none */
    uint8_t *rgb;
    uint8_t *data;
    size_t size, given;
    mpeg2dec_t *dec;
    int flushed;
    int16_t *pcm; /* stereo */
    int npcm, rate;
};

static uint8_t *read_all(const char *path, size_t *size)
{
    FILE *f = ldp_fopen(path, "rb");
    if (!f)
        return NULL;
    const int64_t n = ldp_fsize64(f);
    uint8_t *p = n > 0 && n < 0x7fffffff ? (uint8_t *)malloc((size_t)n) : NULL;
    if (p && (ldp_fseek64(f, 0) || fread(p, 1, (size_t)n, f) != (size_t)n))
    {
        free(p);
        p = NULL;
    }
    fclose(f);
    *size = p ? (size_t)n : 0;
    return p;
}

static void drop(ldp_daphne *d)
{
    if (d->dec)
        mpeg2_close(d->dec);
    free(d->data);
    free(d->pcm);
    d->dec = NULL;
    d->data = NULL;
    d->pcm = NULL;
    d->npcm = 0;
    d->cur = -1;
}

/* pictures a second (times 1001) from the first sequence header */
static int video_rate(const uint8_t *p, size_t n)
{
    static const int rate[] = {0, 24000, 24024, 25025, 30000, 30030, 50050, 60000, 60060};
    for (size_t i = 0; i + 8 <= n && i < 65536; i++)
        if (!p[i] && !p[i + 1] && p[i + 2] == 1 && p[i + 3] == 0xb3)
        {
            const int c = p[i + 7] & 15;
            return c >= 1 && c <= 8 ? rate[c] : 0;
        }
    return 0;
}

/* starts on a piece; one whose video is missing stays empty */
static void take(ldp_daphne *d, int i, int sound)
{
    drop(d);
    d->cur = i;
    d->next = 0;
    d->given = 0;
    d->flushed = 0;
    d->ended = 0;
    d->have = -1;
    d->vnum = d->dnum;
    d->data = read_all(d->pieces[i].path, &d->size);
    if (d->data)
    {
        const int v = video_rate(d->data, d->size);
        if (v)
            d->vnum = v;
        mpeg2_accel(0);
        d->dec = mpeg2_init();
    }
    if (!d->dec)
        d->ended = 1;
    const size_t n = strlen(d->pieces[i].path);
    if (!sound || n < 4)
        return;
    char *ogg = (char *)malloc(n + 1);
    if (!ogg)
        return;
    memcpy(ogg, d->pieces[i].path, n + 1);
    strcpy(ogg + n - 4, ".ogg");
    size_t osize;
    uint8_t *o = read_all(ogg, &osize);
    free(ogg);
    if (!o)
        return;
    int channels = 0, rate = 0;
    short *s = NULL;
    const int got = stb_vorbis_decode_memory(o, (int)osize, &channels, &rate, &s);
    free(o);
    if (got > 0 && channels > 0 && (d->pcm = (int16_t *)malloc(sizeof(int16_t) * 2 * (size_t)got)) != NULL)
    {
        for (int k = 0; k < got; k++)
        {
            d->pcm[2 * k] = s[channels * k];
            d->pcm[2 * k + 1] = s[channels * k + (channels > 1)];
        }
        d->npcm = got;
        d->rate = rate;
    }
    free(s);
}

/* the next picture of the piece in display order, or NULL at its end */
static const mpeg2_info_t *decode(ldp_daphne *d)
{
    static uint8_t end[4] = {0, 0, 1, 0xb7};
    if (d->ended)
        return NULL;
    const mpeg2_info_t *info = mpeg2_info(d->dec);
    for (;;)
    {
        switch (mpeg2_parse(d->dec))
        {
        case STATE_BUFFER:
            if (d->given < d->size)
            {
                size_t k = d->size - d->given;
                if (k > 65536)
                    k = 65536;
                mpeg2_buffer(d->dec, d->data + d->given, d->data + d->given + k);
                d->given += k;
            }
            else if (!d->flushed)
            {
                d->flushed = 1; /* gives out the last picture */
                mpeg2_buffer(d->dec, end, end + 4);
            }
            else
            {
                d->ended = 1;
                return NULL;
            }
            break;
        case STATE_SEQUENCE:
            d->width = (int)info->sequence->picture_width;
            d->height = (int)info->sequence->picture_height;
            break;
        case STATE_SLICE:
        case STATE_END:
        case STATE_INVALID_END:
            if (info->display_fbuf)
            {
                d->next++;
                return info;
            }
            break;
        default:
            break;
        }
    }
}

static inline uint8_t clip(double v)
{
    return v <= 0 ? 0 : v >= 255 ? 255 : (uint8_t)(v + 0.5);
}

/* area average of a plane to LDP_W x LDP_H */
static void shrink(const uint8_t *src, int w, int h, int stride, float *out)
{
    static const float zero;
    for (int y = 0; y < LDP_H; y++)
    {
        const double y0 = (double)y * h / LDP_H, y1 = (double)(y + 1) * h / LDP_H;
        for (int x = 0; x < LDP_W; x++)
        {
            const double x0 = (double)x * w / LDP_W, x1 = (double)(x + 1) * w / LDP_W;
            double sum = zero, area = 0;
            for (int v = (int)y0; v < h && v < y1; v++)
            {
                const double a = (v + 1 < y1 ? v + 1 : y1) - (v > y0 ? v : y0);
                for (int u = (int)x0; u < w && u < x1; u++)
                {
                    const double b = (u + 1 < x1 ? u + 1 : x1) - (u > x0 ? u : x0);
                    sum += a * b * src[v * stride + u];
                    area += a * b;
                }
            }
            out[y * LDP_W + x] = area > 0 ? (float)(sum / area) : 0;
        }
    }
}

static int to_rgb(const mpeg2_info_t *info, uint8_t *rgb)
{
    const mpeg2_sequence_t *s = info->sequence;
    float *t = (float *)malloc(sizeof(float) * 3 * LDP_W * LDP_H);
    if (!t)
        return -1;
    const int n = LDP_W * LDP_H, sx = s->chroma_width ? (int)(s->width / s->chroma_width) : 2,
              sy = s->chroma_height ? (int)(s->height / s->chroma_height) : 2;
    const int w = (int)s->picture_width, h = (int)s->picture_height;
    shrink(info->display_fbuf->buf[0], w, h, (int)s->width, t);
    shrink(info->display_fbuf->buf[1], w / sx, h / sy, (int)s->chroma_width, t + n);
    shrink(info->display_fbuf->buf[2], w / sx, h / sy, (int)s->chroma_width, t + 2 * n);
    for (int i = 0; i < n; i++)
    {
        /* ITU-R BT.601, video levels */
        const double y = 1.164383 * (t[i] - 16), u = t[n + i] - 128, v = t[2 * n + i] - 128;
        rgb[3 * i] = clip(y + 1.596027 * v);
        rgb[3 * i + 1] = clip(y - 0.391762 * u - 0.812968 * v);
        rgb[3 * i + 2] = clip(y + 2.017232 * u);
    }
    free(t);
    return 0;
}

static int bad(char *err, size_t errlen, const char *what)
{
    snprintf(err, errlen, "%s", what);
    return 0;
}

ldp_daphne *ldp_daphne_open(const char *path, int fps, char *err, size_t errlen)
{
    size_t n;
    uint8_t *raw = read_all(path, &n);
    if (!raw)
    {
        bad(err, errlen, "cannot read it");
        return NULL;
    }
    char *text = (char *)malloc(n + 1);
    ldp_daphne *d = (ldp_daphne *)calloc(1, sizeof(*d));
    if (!text || !d)
    {
        free(raw);
        free(text);
        free(d);
        bad(err, errlen, "out of memory");
        return NULL;
    }
    memcpy(text, raw, n);
    text[n] = 0;
    free(raw);
    d->cur = -1;

    /* the folder of the framefile */
    size_t base = 0;
    for (size_t i = 0; path[i]; i++)
        if (path[i] == '/' || path[i] == '\\')
            base = i + 1;
    /* Only the discs of Dragon's Lair and Space Ace number the film's own
     * pictures, 24 a second; all others number the video's, 30. The framefile
     * does not say, so it goes by its name. */
    {
        static const char *const film[] = {"lair", "dlair", "dl", "ace", "spaceace", "sa"};
        char nm[16];
        size_t k = 0;
        for (const char *q = path + base; *q && *q != '.' && k < sizeof(nm) - 1; q++)
            nm[k++] = *q >= 'A' && *q <= 'Z' ? (char)(*q + 32) : *q;
        nm[k] = 0;
        d->dnum = fps ? fps * 1000 : 30000;
        for (size_t i = 0; !fps && i < sizeof(film) / sizeof(*film); i++)
            if (!strcmp(nm, film[i]))
                d->dnum = 24000;
    }
    char dir[260] = "";
    int cap = 0, have_dir = 0;
    char *t = text;
    if ((uint8_t)t[0] == 0xef && (uint8_t)t[1] == 0xbb && (uint8_t)t[2] == 0xbf)
        t += 3;
    for (char *next; t && *t; t = next)
    {
        next = strpbrk(t, "\r\n");
        if (next)
            *next++ = 0;
        while (*t == ' ' || *t == '\t')
            t++;
        size_t k = strlen(t);
        while (k && (t[k - 1] == ' ' || t[k - 1] == '\t'))
            t[--k] = 0;
        if (!k)
            continue;
        if (!have_dir)
        {
            /* the first line: where the videos are, seen from the framefile */
            have_dir = 1;
            if (k < sizeof(dir) - 1 && strcmp(t, "."))
            {
                strcpy(dir, t);
                if (dir[k - 1] != '/' && dir[k - 1] != '\\')
                    strcat(dir, "/");
            }
            continue;
        }
        char *name;
        const long first = strtol(t, &name, 10);
        if (name == t || first < 0)
            continue;
        while (*name == ' ' || *name == '\t')
            name++;
        if (!*name)
            continue;
        if (d->npieces == cap)
        {
            cap = cap ? cap * 2 : 256;
            piece_t *q = (piece_t *)realloc(d->pieces, sizeof(piece_t) * (size_t)cap);
            if (!q)
                break;
            d->pieces = q;
        }
        const int absolute = dir[0] == '/' || dir[0] == '\\' || (dir[0] && dir[1] == ':');
        const size_t bl = absolute ? 0 : base, len = bl + strlen(dir) + strlen(name) + 1;
        char *full = (char *)malloc(len);
        if (!full)
            break;
        memcpy(full, path, bl);
        snprintf(full + bl, len - bl, "%s%s", dir, name);
        for (char *c = full + bl; *c; c++)
            if (*c == '\\')
                *c = '/';
        /* in order of the picture numbers; of two for the same, the later */
        int at = d->npieces;
        while (at > 0 && d->pieces[at - 1].first > first)
            at--;
        memmove(&d->pieces[at + 1], &d->pieces[at], sizeof(piece_t) * (size_t)(d->npieces - at));
        d->pieces[at].first = (int)first;
        d->pieces[at].path = full;
        d->npieces++;
    }
    free(text);
    int found = 0;
    for (int i = 0; i < d->npieces; i++)
    {
        FILE *f = ldp_fopen(d->pieces[i].path, "rb");
        if (f)
        {
            fclose(f);
            found++;
        }
        else
            d->missing++;
    }
    if (!found)
    {
        bad(err, errlen, d->npieces ? "none of the videos it names are there" : "not a Daphne framefile");
        ldp_daphne_close(d);
        return NULL;
    }
    /* the disc ends with the last piece's last picture */
    int i = d->npieces - 1, count = 0;
    take(d, i, 0);
    while (decode(d))
        count++;
    d->last = d->pieces[i].first + (count ? (int)(((int64_t)count * d->dnum + d->vnum - 1) / d->vnum) - 1 : 0);
    drop(d);
    return d;
}

void ldp_daphne_close(ldp_daphne *d)
{
    if (!d)
        return;
    drop(d);
    free(d->rgb);
    for (int i = 0; i < d->npieces; i++)
        free(d->pieces[i].path);
    free(d->pieces);
    free(d);
}

int ldp_daphne_first(const ldp_daphne *d) { return d->pieces[0].first; }
int ldp_daphne_last(const ldp_daphne *d) { return d->last; }
int ldp_daphne_fps(const ldp_daphne *d) { return d->dnum / 1000; }
void ldp_daphne_info(const ldp_daphne *d, char *out, size_t outlen)
{
    int k = snprintf(out, outlen, "Daphne disc: %d videos, %dx%d, pictures %d-%d, %d a second", d->npieces, d->width,
                     d->height, d->pieces[0].first, d->last, d->dnum / 1000);
    if (d->missing && k > 0 && (size_t)k < outlen)
        snprintf(out + k, outlen - (size_t)k, "; %d of the videos are missing", d->missing);
}

int ldp_daphne_picture(ldp_daphne *d, int p, uint8_t *rgb, int16_t *audio, int *nsamples, char *err, size_t errlen)
{
    int lo = 0, hi = d->npieces - 1;
    while (lo < hi)
    {
        const int m = (lo + hi + 1) / 2;
        if (d->pieces[m].first <= p)
            lo = m;
        else
            hi = m - 1;
    }
    const int i = lo, at0 = p - d->pieces[i].first;
    const int64_t a = (int64_t)p * 44100 * 1001 / d->dnum, b = (int64_t)(p + 1) * 44100 * 1001 / d->dnum;
    *nsamples = (int)(b - a);
    memset(audio, 0, sizeof(int16_t) * 2 * (size_t)*nsamples);
    if (at0 < 0)
        return 1;
    if (i != d->cur)
        take(d, i, 1);
    /* a film of 24 pictures a second on a disc of 30: every fourth one twice */
    int k = (int)((int64_t)at0 * d->vnum / d->dnum);
    if (k < d->next && k != d->have)
        take(d, i, 1);
    if (d->pcm)
    {
        const int64_t s0 = (int64_t)at0 * 44100 * 1001 / d->dnum;
        for (int j = 0; j < *nsamples; j++)
        {
            const double at = (double)(s0 + j) * d->rate / 44100;
            const int64_t q = (int64_t)at;
            const double fr = at - q;
            if (q + 1 >= d->npcm)
                break;
            for (int c = 0; c < 2; c++)
                audio[2 * j + c] = (int16_t)(d->pcm[2 * q + c] * (1 - fr) + d->pcm[2 * q + 2 + c] * fr);
        }
    }
    if (k == d->have)
    {
        memcpy(rgb, d->rgb, 3 * LDP_W * LDP_H);
        return 2; /* the last one again */
    }
    const mpeg2_info_t *info = NULL;
    while (d->next <= k)
        if (!(info = decode(d)))
            return 1; /* a gap before the next piece */
    if ((!d->rgb && !(d->rgb = (uint8_t *)malloc(3 * LDP_W * LDP_H))) || to_rgb(info, rgb))
    {
        bad(err, errlen, "out of memory");
        return -1;
    }
    memcpy(d->rgb, rgb, 3 * LDP_W * LDP_H);
    d->have = k;
    return 0;
}

/* --- either kind of disc ------------------------------------------------- */

struct ldp_src
{
    ldp_chd *chd;
    ldp_daphne *daphne;
};

ldp_src *ldp_src_open(const char *path, int fps, char *err, size_t errlen)
{
    const size_t n = strlen(path);
    const char *e = n >= 4 ? path + n - 4 : path;
    const int txt = e[0] == '.' && (e[1] | 32) == 't' && (e[2] | 32) == 'x' && (e[3] | 32) == 't';
    ldp_src *s = (ldp_src *)calloc(1, sizeof(*s));
    if (!s)
    {
        bad(err, errlen, "out of memory");
        return NULL;
    }
    if (txt)
        s->daphne = ldp_daphne_open(path, fps, err, errlen);
    else
        s->chd = ldp_chd_open(path, err, errlen);
    if (!s->daphne && !s->chd)
    {
        free(s);
        return NULL;
    }
    return s;
}
void ldp_src_close(ldp_src *s)
{
    if (s->daphne)
        ldp_daphne_close(s->daphne);
    else
        ldp_chd_close(s->chd);
    free(s);
}
int ldp_src_first(const ldp_src *s) { return s->daphne ? ldp_daphne_first(s->daphne) : ldp_chd_first(s->chd); }
int ldp_src_last(const ldp_src *s) { return s->daphne ? ldp_daphne_last(s->daphne) : ldp_chd_last(s->chd); }
int ldp_src_rate(const ldp_src *s) { return s->chd ? ldp_chd_rate(s->chd) : 44100; }

int ldp_src_fps(const ldp_src *s) { return s->daphne ? ldp_daphne_fps(s->daphne) : ldp_chd_fps(s->chd); }
uint32_t ldp_src_crc_errors(const ldp_src *s) { return s->daphne ? 0 : ldp_chd_crc_errors(s->chd); }
void ldp_src_info(const ldp_src *s, char *out, size_t outlen)
{
    if (s->daphne)
        ldp_daphne_info(s->daphne, out, outlen);
    else
        ldp_chd_info(s->chd, out, outlen);
}
int ldp_src_picture(ldp_src *s, int p, uint8_t *rgb, int16_t *audio, int *ns, char *err, size_t errlen)
{
    return s->daphne ? ldp_daphne_picture(s->daphne, p, rgb, audio, ns, err, errlen)
                     : ldp_chd_picture(s->chd, p, rgb, audio, ns, err, errlen);
}
