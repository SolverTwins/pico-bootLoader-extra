/* YM2413 for the FM-PAC: emu2413 (MIT licence, emu2413/LICENSE), its memory
 * here instead of in the heap, at the chip's own rate and then to 44100 Hz. */
#include "opll.h"
#include "../core/gr_port.h"
#include <stdlib.h>
#include <string.h>

static uint64_t pool[4600 / 8];
static void *take(size_t n) { return n <= sizeof(pool) ? pool : 0; }
#define malloc take
#define calloc(a, b) take((a) * (b))
#define free(p) ((void)(p))
#include "emu2413/emu2413.inc"
#undef malloc
#undef calloc
#undef free

static OPLL *chip;
static int32_t was, is, frac;

void opll_reset(void)
{
    memset(pool, 0, sizeof(pool));
    chip = OPLL_new(3579545, 3579545 / 72);
    was = is = frac = 0;
}
void GR_HOT(opll_write)(uint8_t r, uint8_t v)
{
    if (chip)
        OPLL_writeReg(chip, r, v);
}
int GR_HOT(opll_sample)(void)
{
    if (!chip)
        return 0;
    for (frac += 73880; frac >= 65536; frac -= 65536) /* 49716 / 44100 */
    {
        was = is;
        is = OPLL_calc(chip);
    }
    return was + ((is - was) * (frac >> 8) >> 8);
}
void *opll_state(uint32_t *size)
{
    *size = sizeof(pool);
    return pool;
}
