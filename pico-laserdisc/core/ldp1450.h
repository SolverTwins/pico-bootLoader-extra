/* Sony LDP-1450 on a serial line: the commands of the LDP-1000 family, and
 * three lines of text the player writes over the picture itself. */
#ifndef LDP1450_H
#define LDP1450_H
#include <stdint.h>
#include "ldplayer.h"
#ifdef __cplusplus
extern "C" {
#endif
typedef struct
{
    ldplayer_t *ldp;
    uint8_t out[64], head, tail; /* the answers on their way */
    uint8_t wait;                /* milliseconds until the next may leave */
    uint8_t mode, digits, searching, aborting;
    uint32_t number, repeat_to, repeat_from, queued;
    int32_t repeats;
    uint8_t text, got, line, len, buf[64]; /* a text command coming in */
    uint8_t shown, x, y, size;
    char str[3][24];
} ldp1450_t;
void ldp1450_reset(ldp1450_t *s, ldplayer_t *ldp);
void ldp1450_write(ldp1450_t *s, uint8_t v);
int ldp1450_read(ldp1450_t *s); /* once a millisecond: a byte, or -1 */
#ifdef __cplusplus
}
#endif
#endif
