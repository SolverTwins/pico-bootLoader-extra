/* Taito F2 system and its sisters, 1988 to 1994. Made by tools/programs.py from tools/programs.txt */
#include "emu.h"
#include "mm_internal.h"
#define D(n) extern const game_driver driver_##n;
D(asuka) D(asukaj) D(asukaja) D(bonzeadv) D(bonzeadvo) D(bonzeadvu) D(jigkmgri) D(bonzeadvp) D(bonzeadvp2) D(cadash) D(cadashj) D(cadashj1) D(cadashjo) D(cadashu) D(cadashu1) D(cadashi) D(cadashf) D(cadashg) D(cadashgo) D(cadashp) D(cadashs) D(cameltry) D(cameltryj) D(cameltrya) D(cameltryau) D(deadconx) D(deadconxj) D(dondokod) D(dondokodu) D(dondokodj) D(driftout) D(driftoutct) D(driftoutj) D(driveout) D(finalb) D(finalbu) D(finalbj) D(footchmp) D(htherou) D(htheroj) D(galmedes) D(growl) D(growla) D(growlu) D(runark) D(growlp) D(gunfront) D(gunfrontj) D(eto) D(liquidk) D(liquidku) D(mizubaku) D(mofflott) D(metalb) D(metalbj) D(ninjak) D(ninjaku) D(ninjakj) D(pulirula) D(pulirulaa) D(pulirulaj) D(solfigtr) D(ssi) D(ssia) D(ssib) D(majest12u) D(majest12ua) D(majest12ub) D(majest12j) D(thundfox) D(thundfoxu) D(thundfoxj) D(earthjkr) D(earthjkra) D(earthjkrb) D(earthjkrp)
const char *const mm_program = "picoTaitoF2";
static const game_driver *const s_0[] = {&driver_asuka, &driver_asukaj, &driver_asukaja, nullptr};
static const game_driver *const s_1[] = {&driver_bonzeadv, &driver_bonzeadvo, &driver_bonzeadvu, &driver_jigkmgri, &driver_bonzeadvp, &driver_bonzeadvp2, nullptr};
static const game_driver *const s_2[] = {&driver_cadash, &driver_cadashj, &driver_cadashj1, &driver_cadashjo, &driver_cadashu, &driver_cadashu1, &driver_cadashi, &driver_cadashf, &driver_cadashg, &driver_cadashgo, &driver_cadashp, &driver_cadashs, nullptr};
static const game_driver *const s_3[] = {&driver_cameltry, &driver_cameltryj, &driver_cameltrya, &driver_cameltryau, nullptr};
static const game_driver *const s_4[] = {&driver_deadconx, &driver_deadconxj, nullptr};
static const game_driver *const s_5[] = {&driver_dondokod, &driver_dondokodu, &driver_dondokodj, nullptr};
static const game_driver *const s_6[] = {&driver_driftout, &driver_driftoutct, &driver_driftoutj, &driver_driveout, nullptr};
static const game_driver *const s_7[] = {&driver_finalb, &driver_finalbu, &driver_finalbj, nullptr};
static const game_driver *const s_8[] = {&driver_footchmp, &driver_htherou, &driver_htheroj, nullptr};
static const game_driver *const s_9[] = {&driver_galmedes, nullptr};
static const game_driver *const s_10[] = {&driver_growl, &driver_growla, &driver_growlu, &driver_runark, &driver_growlp, nullptr};
static const game_driver *const s_11[] = {&driver_gunfront, &driver_gunfrontj, nullptr};
static const game_driver *const s_12[] = {&driver_eto, nullptr};
static const game_driver *const s_13[] = {&driver_liquidk, &driver_liquidku, &driver_mizubaku, nullptr};
static const game_driver *const s_14[] = {&driver_mofflott, nullptr};
static const game_driver *const s_15[] = {&driver_metalb, &driver_metalbj, nullptr};
static const game_driver *const s_16[] = {&driver_ninjak, &driver_ninjaku, &driver_ninjakj, nullptr};
static const game_driver *const s_17[] = {&driver_pulirula, &driver_pulirulaa, &driver_pulirulaj, nullptr};
static const game_driver *const s_18[] = {&driver_solfigtr, nullptr};
static const game_driver *const s_19[] = {&driver_ssi, &driver_ssia, &driver_ssib, &driver_majest12u, &driver_majest12ua, &driver_majest12ub, &driver_majest12j, nullptr};
static const game_driver *const s_20[] = {&driver_thundfox, &driver_thundfoxu, &driver_thundfoxj, nullptr};
static const game_driver *const s_21[] = {&driver_earthjkr, &driver_earthjkra, &driver_earthjkrb, &driver_earthjkrp, nullptr};
const mm_title_t mm_titles[] = {
	{"Asuka & Asuka", "ASUKA", nullptr, s_0},
	{"Bonze Adventure", "BONZEADV", nullptr, s_1},
	{"Cadash", "CADASH", nullptr, s_2},
	{"Cameltry", "CAMELTRY", nullptr, s_3},
	{"Dead Connection", "DEADCONX", nullptr, s_4},
	{"Don Doko Don", "DONDOKOD", nullptr, s_5},
	{"Drift Out", "DRIFTOUT", nullptr, s_6},
	{"Final Blow", "FINALB", nullptr, s_7},
	{"Football Champ / Euro Football Champ", "FOOTCHMP", nullptr, s_8},
	{"Galmedes", "GALMEDES", nullptr, s_9},
	{"Growl", "GROWL", nullptr, s_10},
	{"Gun & Frontier", "GUNFRONT", nullptr, s_11},
	{"Kokontouzai Eto Monogatari", "ETO", nullptr, s_12},
	{"Liquid Kids", "LIQUIDK", nullptr, s_13},
	{"Maze of Flott", "MOFFLOTT", nullptr, s_14},
	{"Metal Black", "METALB", nullptr, s_15},
	{"The Ninja Kids", "NINJAK", nullptr, s_16},
	{"PuLiRuLa", "PULIRULA", nullptr, s_17},
	{"Solitary Fighter", "SOLFIGTR", nullptr, s_18},
	{"Super Space Invaders '91", "SSI", nullptr, s_19},
	{"Thunder Fox", "THUNDFOX", nullptr, s_20},
	{"U.N. Defense Force: Earth Joker", "EARTHJKR", nullptr, s_21}};
const int mm_ntitles = int(sizeof(mm_titles) / sizeof(mm_titles[0]));
