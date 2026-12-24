/* Tecmo, 1986 to 1988 */
#include "emu.h"
#include "mm_internal.h"
#define D(n) extern const game_driver driver_##n;
D(rygar) D(rygar2) D(rygar3) D(rygarj) D(gemini) D(geminij) D(geminib) D(silkworm) D(silkwormj) D(silkwormp)
const char *const mm_program = "picoTecmo";
#define S(n, ...) static const game_driver *const s_##n[] = {__VA_ARGS__, nullptr};
S(ry, &driver_rygar, &driver_rygar2, &driver_rygar3, &driver_rygarj) S(ge, &driver_gemini, &driver_geminij, &driver_geminib) S(si, &driver_silkworm, &driver_silkwormj, &driver_silkwormp)
const mm_title_t mm_titles[] = {{"Rygar", "RYGAR", nullptr, s_ry}, {"Silk Worm", "SILKWORM", nullptr, s_si}, {"Gemini Wing", "GEMINI", nullptr, s_ge}};
const int mm_ntitles = 3;
