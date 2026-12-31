/* The sound chips' other half: they are played from the list of what was
 * written to them, a frame at a time, maybe on the other core. */
#ifndef MM_SYNTH_H
#define MM_SYNTH_H
#include <stdint.h>
enum { SYN_NONE = 0, SYN_OPN, SYN_OPM, SYN_OPL, SYN_SSG, SYN_SN, SYN_DAC, SYN_MSM, SYN_OKI, SYN_VLM, SYN_UPD, SYN_CUS30, SYN_63701X, SYN_DRUMS, SYN_K007232, SYN_K053260, SYN_SCC, SYN_5232, SYN_POKEY, SYN_PCM, SYN_OPNB, SYN_X1, SYN_WSG, SYN_NES, SYN_TMS5220, SYN_VOTRAX };
void syn_begin(void);
/* outs: gains per output, left and right; returns the chip's number or -1 */
void syn_pcm_slot(int slot, const int16_t *p, uint32_t n, uint32_t rate, bool loop); /* what a SYN_PCM is told to play */
int syn_add(int kind, uint32_t clock, const float *gl, const float *gr, const uint8_t *rom, uint32_t len, int opt);
void syn_rom(int chip, const uint8_t *rom, uint32_t len);
void syn_rom2(int chip, const uint8_t *rom, uint32_t len);
void syn_lowpass(float hz); /* 0: none */
void syn_gain(int chip, int out, float l, float r);
/* now, in the frame being run */
void syn_put(int chip, uint32_t reg, uint32_t data);
void syn_frame_begin(void);
#endif
