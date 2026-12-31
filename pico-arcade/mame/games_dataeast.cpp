/* Data East, 1988 to 1992: 68000 and HuC6280. Made by tools/programs.py from tools/programs.txt */
#include "emu.h"
#include "mm_internal.h"
#define D(n) extern const game_driver driver_##n;
D(actfancr) D(actfancr2) D(actfancr1) D(actfancrj) D(baddudes) D(drgninja) D(bouldash) D(bouldashj) D(cninja) D(cninja1) D(cninjau) D(joemac) D(stoneage) D(cninjabl) D(cninjabl2) D(chinatwn) D(funkyjet) D(funkyjeta) D(funkyjeta2) D(funkyjetj) D(hbarrel) D(hbarrelu) D(hippodrm) D(ffantasy) D(ffantasyj) D(ffantasya) D(ffantasyb) D(midres) D(midresu) D(midres2) D(midresj) D(slyspy) D(secretag) D(slyspy3) D(slyspy2) D(secretagj) D(supbtime) D(supbtimea) D(supbtimej) D(triothep) D(triothepj) D(tumblep) D(tumblepj)
const char *const mm_program = "picoDataEast88";
static const game_driver *const s_0[] = {&driver_actfancr, &driver_actfancr2, &driver_actfancr1, &driver_actfancrj, nullptr};
static const game_driver *const s_1[] = {&driver_baddudes, &driver_drgninja, nullptr};
static const game_driver *const s_2[] = {&driver_bouldash, &driver_bouldashj, nullptr};
static const game_driver *const s_3[] = {&driver_cninja, &driver_cninja1, &driver_cninjau, &driver_joemac, &driver_stoneage, &driver_cninjabl, &driver_cninjabl2, nullptr};
static const game_driver *const s_4[] = {&driver_chinatwn, nullptr};
static const game_driver *const s_5[] = {&driver_funkyjet, &driver_funkyjeta, &driver_funkyjeta2, &driver_funkyjetj, nullptr};
static const game_driver *const s_6[] = {&driver_hbarrel, &driver_hbarrelu, nullptr};
static const game_driver *const s_7[] = {&driver_hippodrm, &driver_ffantasy, &driver_ffantasyj, &driver_ffantasya, &driver_ffantasyb, nullptr};
static const game_driver *const s_8[] = {&driver_midres, &driver_midresu, &driver_midres2, &driver_midresj, nullptr};
static const game_driver *const s_9[] = {&driver_slyspy, &driver_secretag, &driver_slyspy3, &driver_slyspy2, &driver_secretagj, nullptr};
static const game_driver *const s_10[] = {&driver_supbtime, &driver_supbtimea, &driver_supbtimej, nullptr};
static const game_driver *const s_11[] = {&driver_triothep, &driver_triothepj, nullptr};
static const game_driver *const s_12[] = {&driver_tumblep, &driver_tumblepj, nullptr};
const mm_title_t mm_titles[] = {
	{"Act-Fancer Cybernetick Hyper Weapon", "ACTFANCR", nullptr, s_0},
	{"Bad Dudes vs. DragonNinja", "BADDUDES", nullptr, s_1},
	{"Boulder Dash", "BOULDASH", nullptr, s_2},
	{"Caveman Ninja", "CNINJA", nullptr, s_3},
	{"China Town", "CHINATWN", nullptr, s_4},
	{"Funky Jet", "FUNKYJET", nullptr, s_5},
	{"Heavy Barrel", "HBARREL", nullptr, s_6},
	{"Hippodrome", "HIPPODRM", nullptr, s_7},
	{"Midnight Resistance", "MIDRES", nullptr, s_8},
	{"Sly Spy", "SLYSPY", nullptr, s_9},
	{"Super Burger Time", "SUPBTIME", nullptr, s_10},
	{"Trio The Punch - Never Forget Me...", "TRIOTHEP", nullptr, s_11},
	{"Tumble Pop", "TUMBLEP", nullptr, s_12}};
const int mm_ntitles = int(sizeof(mm_titles) / sizeof(mm_titles[0]));
