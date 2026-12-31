/* Tehkan and Tecmo, 1983 to 1995. Made by tools/programs.py from tools/programs.txt */
#include "emu.h"
#include "mm_internal.h"
#define D(n) extern const game_driver driver_##n;
D(baluba) D(fstarfrc) D(fstarfrcj) D(fstarfrcja) D(fstarfrcw) D(ginkun) D(gemini) D(geminij) D(geminib) D(shadoww) D(shadowwa) D(gaiden) D(ryukendn) D(ryukendna) D(stratof) D(raiga) D(riot) D(riotw) D(rygar) D(rygar2) D(rygar3) D(rygarj) D(senjyo) D(silkworm) D(silkwormj) D(silkwormp) D(solomon) D(solomonj) D(starforc) D(starforce) D(starforcb) D(starforca) D(megaforc) D(megaforcu) D(wildfang) D(wildfangs) D(tknight) D(wildfangh) D(tehkanwc) D(tehkanwcb) D(tehkanwcd) D(tehkanwch)
const char *const mm_program = "picoTecmo";
static const game_driver *const s_0[] = {&driver_baluba, nullptr};
static const game_driver *const s_1[] = {&driver_fstarfrc, &driver_fstarfrcj, &driver_fstarfrcja, &driver_fstarfrcw, nullptr};
static const game_driver *const s_2[] = {&driver_ginkun, nullptr};
static const game_driver *const s_3[] = {&driver_gemini, &driver_geminij, &driver_geminib, nullptr};
static const game_driver *const s_4[] = {&driver_shadoww, &driver_shadowwa, &driver_gaiden, &driver_ryukendn, &driver_ryukendna, nullptr};
static const game_driver *const s_5[] = {&driver_stratof, &driver_raiga, nullptr};
static const game_driver *const s_6[] = {&driver_riot, &driver_riotw, nullptr};
static const game_driver *const s_7[] = {&driver_rygar, &driver_rygar2, &driver_rygar3, &driver_rygarj, nullptr};
static const game_driver *const s_8[] = {&driver_senjyo, nullptr};
static const game_driver *const s_9[] = {&driver_silkworm, &driver_silkwormj, &driver_silkwormp, nullptr};
static const game_driver *const s_10[] = {&driver_solomon, &driver_solomonj, nullptr};
static const game_driver *const s_11[] = {&driver_starforc, &driver_starforce, &driver_starforcb, &driver_starforca, &driver_megaforc, &driver_megaforcu, nullptr};
static const game_driver *const s_12[] = {&driver_wildfang, &driver_wildfangs, &driver_tknight, &driver_wildfangh, nullptr};
static const game_driver *const s_13[] = {&driver_tehkanwc, &driver_tehkanwcb, &driver_tehkanwcd, &driver_tehkanwch, nullptr};
const mm_title_t mm_titles[] = {
	{"Baluba-louk no Densetsu", "BALUBA", nullptr, s_0},
	{"Final Star Force", "FSTARFRC", nullptr, s_1},
	{"Ganbare Ginkun", "GINKUN", nullptr, s_2},
	{"Gemini Wing", "GEMINI", nullptr, s_3},
	{"Ninja Gaiden", "NGAIDEN", nullptr, s_4},
	{"Raiga: Strato Fighter", "STRATOF", nullptr, s_5},
	{"Riot", "RIOT", nullptr, s_6},
	{"Rygar", "RYGAR", nullptr, s_7},
	{"Senjyo", "SENJYO", nullptr, s_8},
	{"Silk Worm", "SILKWORM", nullptr, s_9},
	{"Solomon's Key", "SOLOMON", nullptr, s_10},
	{"Star Force", "STARFORC", nullptr, s_11},
	{"Tecmo Knight", "WILDFANG", nullptr, s_12},
	{"Tehkan World Cup", "TEHKANWC", nullptr, s_13}};
const int mm_ntitles = int(sizeof(mm_titles) / sizeof(mm_titles[0]));
