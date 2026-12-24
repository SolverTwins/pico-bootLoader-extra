/* Pioneer PR-8210: commands of ten pulses on one wire, the distance between
 * two giving the bit. */
#ifndef PR8210_H
#define PR8210_H
#include <stdint.h>
#include "ldplayer.h"
#ifdef __cplusplus
extern "C" {
#endif
typedef struct
{
    ldplayer_t *ldp;
    uint8_t wire, digits, seeking;
    uint32_t accumulator, last, number;
    uint64_t last_edge, first_edge, last_command;
} pr8210_t;
void pr_reset(pr8210_t *p, ldplayer_t *ldp);
void pr_wire(pr8210_t *p, int level, uint64_t us);
/* the code of the picture as the player reads it off the disc, 0xf8dddd..;
 * 0 while there is none */
uint32_t pr_code(const pr8210_t *p);
#ifdef __cplusplus
}
#endif
#endif
