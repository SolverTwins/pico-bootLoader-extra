/*
 * Reading a laserdisc in the form Daphne and Hypseus use: a framefile (text)
 * that gives the first picture number of every piece, and for each piece an
 * MPEG-2 video (.m2v) and its sound (.ogg) beside it. Same contract as
 * ldp_chd.h.
 */
#ifndef LDP_DAPHNE_H
#define LDP_DAPHNE_H
#include "ldp_chd.h"

typedef struct ldp_daphne ldp_daphne;
ldp_daphne *ldp_daphne_open(const char *path, int fps, char *err, size_t errlen);
void ldp_daphne_close(ldp_daphne *d);
int ldp_daphne_first(const ldp_daphne *d);
int ldp_daphne_last(const ldp_daphne *d);
int ldp_daphne_fps(const ldp_daphne *d);
void ldp_daphne_info(const ldp_daphne *d, char *out, size_t outlen);
int ldp_daphne_picture(ldp_daphne *d, int p, uint8_t *rgb, int16_t *audio, int *nsamples, char *err, size_t errlen);

/* Either kind of disc, by the file's name: *.txt is a framefile, anything
 * else a CHD. */
typedef struct ldp_src ldp_src;
ldp_src *ldp_src_open(const char *path, int fps, char *err, size_t errlen);
void ldp_src_close(ldp_src *d);
int ldp_src_first(const ldp_src *d);
int ldp_src_last(const ldp_src *d);
/* the picture numbers count 24 or 30 a second (fps 0 when opening: found out) */
int ldp_src_rate(const ldp_src *s); /* of the sound, samples a second */
int ldp_src_fps(const ldp_src *d);
void ldp_src_info(const ldp_src *d, char *out, size_t outlen);
uint32_t ldp_src_crc_errors(const ldp_src *d);
/* 0 a picture, 1 none on the disc, 2 the one before again, -1 an error */
int ldp_src_picture(ldp_src *d, int p, uint8_t *rgb, int16_t *audio, int *nsamples, char *err, size_t errlen);
#endif
