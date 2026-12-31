/* SNK and Alpha Denshi, their 68000 boards, 1987 to 1990. Made by tools/programs.py from tools/programs.txt */
#include "emu.h"
#include "mm_internal.h"
#define D(n) extern const game_driver driver_##n;
D(gangwars) D(gangwarsj) D(gangwarsu) D(gangwarsb) D(goldmedl) D(goldmedla) D(goldmedlb) D(ikari3) D(ikari3w) D(ikari3u) D(ikari3j) D(ikari3k) D(kyros) D(kyrosj) D(tnextspc) D(tnextspc2) D(tnextspcj) D(pow) D(powa) D(powj) D(powb) D(paddlema) D(prehisle) D(prehisleu) D(prehislek) D(gensitou) D(prehisleb) D(searchar) D(searcharu) D(searcharj) D(skyadvnt) D(skyadvntu) D(skyadvntj) D(skysoldr) D(skysoldrbl) D(streetsm) D(streetsm1) D(streetsmw) D(streetsmj) D(sbasebal) D(sbasebalj) D(timesold) D(timesold1) D(btlfield) D(btlfieldb)
const char *const mm_program = "picoSNK68";
static const game_driver *const s_0[] = {&driver_gangwars, &driver_gangwarsj, &driver_gangwarsu, &driver_gangwarsb, nullptr};
static const game_driver *const s_1[] = {&driver_goldmedl, &driver_goldmedla, &driver_goldmedlb, nullptr};
static const game_driver *const s_2[] = {&driver_ikari3, &driver_ikari3w, &driver_ikari3u, &driver_ikari3j, &driver_ikari3k, nullptr};
static const game_driver *const s_3[] = {&driver_kyros, &driver_kyrosj, nullptr};
static const game_driver *const s_4[] = {&driver_tnextspc, &driver_tnextspc2, &driver_tnextspcj, nullptr};
static const game_driver *const s_5[] = {&driver_pow, &driver_powa, &driver_powj, &driver_powb, nullptr};
static const game_driver *const s_6[] = {&driver_paddlema, nullptr};
static const game_driver *const s_7[] = {&driver_prehisle, &driver_prehisleu, &driver_prehislek, &driver_gensitou, &driver_prehisleb, nullptr};
static const game_driver *const s_8[] = {&driver_searchar, &driver_searcharu, &driver_searcharj, nullptr};
static const game_driver *const s_9[] = {&driver_skyadvnt, &driver_skyadvntu, &driver_skyadvntj, nullptr};
static const game_driver *const s_10[] = {&driver_skysoldr, &driver_skysoldrbl, nullptr};
static const game_driver *const s_11[] = {&driver_streetsm, &driver_streetsm1, &driver_streetsmw, &driver_streetsmj, nullptr};
static const game_driver *const s_12[] = {&driver_sbasebal, &driver_sbasebalj, nullptr};
static const game_driver *const s_13[] = {&driver_timesold, &driver_timesold1, &driver_btlfield, &driver_btlfieldb, nullptr};
const mm_title_t mm_titles[] = {
	{"Gang Wars", "GANGWARS", nullptr, s_0},
	{"Gold Medalist", "GOLDMEDL", nullptr, s_1},
	{"Ikari III: The Rescue", "IKARI3", nullptr, s_2},
	{"Kyros", "KYROS", nullptr, s_3},
	{"The Next Space", "TNEXTSPC", nullptr, s_4},
	{"P.O.W.", "POW", nullptr, s_5},
	{"Paddle Mania", "PADDLEMA", nullptr, s_6},
	{"Prehistoric Isle in 1930", "PREHISLE", nullptr, s_7},
	{"S.A.R.", "SEARCHAR", nullptr, s_8},
	{"Sky Adventure", "SKYADVNT", nullptr, s_9},
	{"Sky Soldiers", "SKYSOLDR", nullptr, s_10},
	{"Street Smart", "STREETSM", nullptr, s_11},
	{"Super Champion Baseball", "SBASEBAL", nullptr, s_12},
	{"Time Soldiers", "TIMESOLD", nullptr, s_13}};
const int mm_ntitles = int(sizeof(mm_titles) / sizeof(mm_titles[0]));
