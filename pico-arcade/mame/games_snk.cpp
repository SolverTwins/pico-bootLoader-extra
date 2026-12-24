/* SNK, 1985 to 1989 */
#include "emu.h"
#include "mm_internal.h"
#define D(n) extern const game_driver driver_##n;
D(ikari) D(ikaria) D(ikaria2) D(ikarinc) D(ikarijp) D(ikarijpb) D(ikariram) D(victroad) D(dogosoke) D(dogosokb) D(ikari3) D(ikari3w) D(ikari3u) D(ikari3j) D(ikari3k) D(athena) D(athenab) D(sathena) D(psychos) D(psychosj) D(pow) D(powa) D(powj) D(powb) D(streetsm) D(streetsm1) D(streetsmw) D(streetsmj) D(searchar) D(searcharu) D(searcharj) D(prehisle) D(prehisleu) D(prehislek) D(gensitou) D(prehisleb) D(gwar) D(gwarj) D(gwara) D(gwarab) D(gwarb) D(bermudat) D(bermudatj) D(chopper) D(choppera) D(chopperb) D(legofair) D(aso) D(alphamis) D(arian) D(tnk3) D(tnk3j) D(tnk3b) D(fsoccer) D(fsoccerj) D(fsoccerb) D(fsoccerba)
const char *const mm_program = "picoSNK";
static const game_driver *const s_0[] = {&driver_ikari, &driver_ikaria, &driver_ikaria2, &driver_ikarinc, &driver_ikarijp, &driver_ikarijpb, &driver_ikariram, nullptr};
static const game_driver *const s_1[] = {&driver_victroad, &driver_dogosoke, &driver_dogosokb, nullptr};
static const game_driver *const s_2[] = {&driver_ikari3, &driver_ikari3w, &driver_ikari3u, &driver_ikari3j, &driver_ikari3k, nullptr};
static const game_driver *const s_3[] = {&driver_athena, &driver_athenab, &driver_sathena, nullptr};
static const game_driver *const s_4[] = {&driver_psychos, &driver_psychosj, nullptr};
static const game_driver *const s_5[] = {&driver_pow, &driver_powa, &driver_powj, &driver_powb, nullptr};
static const game_driver *const s_6[] = {&driver_streetsm, &driver_streetsm1, &driver_streetsmw, &driver_streetsmj, nullptr};
static const game_driver *const s_7[] = {&driver_searchar, &driver_searcharu, &driver_searcharj, nullptr};
static const game_driver *const s_8[] = {&driver_prehisle, &driver_prehisleu, &driver_prehislek, &driver_gensitou, &driver_prehisleb, nullptr};
static const game_driver *const s_9[] = {&driver_gwar, &driver_gwarj, &driver_gwara, &driver_gwarab, &driver_gwarb, nullptr};
static const game_driver *const s_10[] = {&driver_bermudat, &driver_bermudatj, nullptr};
static const game_driver *const s_11[] = {&driver_chopper, &driver_choppera, &driver_chopperb, &driver_legofair, nullptr};
static const game_driver *const s_12[] = {&driver_aso, &driver_alphamis, &driver_arian, nullptr};
static const game_driver *const s_13[] = {&driver_tnk3, &driver_tnk3j, &driver_tnk3b, nullptr};
static const game_driver *const s_14[] = {&driver_fsoccer, &driver_fsoccerj, &driver_fsoccerb, &driver_fsoccerba, nullptr};
const mm_title_t mm_titles[] = {
	{"Ikari Warriors", "IKARI", nullptr, s_0},
	{"Victory Road", "VICTROAD", nullptr, s_1},
	{"Ikari III: The Rescue", "IKARI3", nullptr, s_2},
	{"Athena", "ATHENA", nullptr, s_3},
	{"Psycho Soldier", "PSYCHOS", nullptr, s_4},
	{"P.O.W.", "POW", nullptr, s_5},
	{"Street Smart", "STREETSM", nullptr, s_6},
	{"S.A.R.", "SEARCHAR", nullptr, s_7},
	{"Prehistoric Isle in 1930", "PREHISLE", nullptr, s_8},
	{"Guerrilla War", "GWAR", nullptr, s_9},
	{"Bermuda Triangle", "BERMUDAT", nullptr, s_10},
	{"Chopper I", "CHOPPER", nullptr, s_11},
	{"ASO: Armored Scrum Object", "ASO", nullptr, s_12},
	{"T.N.K. III", "TNK3", nullptr, s_13},
	{"Fighting Soccer", "FSOCCER", nullptr, s_14}};
const int mm_ntitles = int(sizeof(mm_titles) / sizeof(mm_titles[0]));
