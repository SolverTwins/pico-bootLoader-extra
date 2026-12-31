/* Irem, 1982 to 1986. Made by tools/programs.py from tools/programs.txt */
#include "emu.h"
#include "mm_internal.h"
#define D(n) extern const game_driver driver_##n;
D(10yard) D(10yardj) D(vs10yard) D(vs10yardj) D(vs10yardu) D(10yard85) D(kidniki) D(kidnikiu) D(yanchamr) D(kungfum) D(kungfumd) D(spartanx) D(kungfub) D(kungfub2) D(ldrun) D(ldruna) D(ldrun2) D(ldrun3) D(ldrun4) D(lotlot) D(mpatrol) D(mpatrolw) D(mranger) D(spelunkr) D(spelunkrj) D(spelunk2) D(travrusa) D(travrusab) D(travrusab2) D(mototour) D(motorace) D(troangel) D(newtangl) D(wilytowr) D(atomboy) D(atomboya)
const char *const mm_program = "picoIrem82";
static const game_driver *const s_0[] = {&driver_10yard, &driver_10yardj, &driver_vs10yard, &driver_vs10yardj, &driver_vs10yardu, &driver_10yard85, nullptr};
static const game_driver *const s_1[] = {&driver_kidniki, &driver_kidnikiu, &driver_yanchamr, nullptr};
static const game_driver *const s_2[] = {&driver_kungfum, &driver_kungfumd, &driver_spartanx, &driver_kungfub, &driver_kungfub2, nullptr};
static const game_driver *const s_3[] = {&driver_ldrun, &driver_ldruna, nullptr};
static const game_driver *const s_4[] = {&driver_ldrun2, nullptr};
static const game_driver *const s_5[] = {&driver_ldrun3, nullptr};
static const game_driver *const s_6[] = {&driver_ldrun4, nullptr};
static const game_driver *const s_7[] = {&driver_lotlot, nullptr};
static const game_driver *const s_8[] = {&driver_mpatrol, &driver_mpatrolw, &driver_mranger, nullptr};
static const game_driver *const s_9[] = {&driver_spelunkr, &driver_spelunkrj, nullptr};
static const game_driver *const s_10[] = {&driver_spelunk2, nullptr};
static const game_driver *const s_11[] = {&driver_travrusa, &driver_travrusab, &driver_travrusab2, &driver_mototour, &driver_motorace, nullptr};
static const game_driver *const s_12[] = {&driver_troangel, &driver_newtangl, nullptr};
static const game_driver *const s_13[] = {&driver_wilytowr, &driver_atomboy, &driver_atomboya, nullptr};
const mm_title_t mm_titles[] = {
	{"10-Yard Fight", "TENYARD", nullptr, s_0},
	{"Kid Niki", "KIDNIKI", nullptr, s_1},
	{"Kung-Fu Master", "KUNGFUM", nullptr, s_2},
	{"Lode Runner", "LDRUN", nullptr, s_3},
	{"Lode Runner II", "LDRUN2", nullptr, s_4},
	{"Lode Runner III", "LDRUN3", nullptr, s_5},
	{"Lode Runner IV", "LDRUN4", nullptr, s_6},
	{"Lot Lot", "LOTLOT", nullptr, s_7},
	{"Moon Patrol", "MPATROL", nullptr, s_8},
	{"Spelunker", "SPELUNKR", nullptr, s_9},
	{"Spelunker II", "SPELUNK2", nullptr, s_10},
	{"Traverse USA", "TRAVRUSA", nullptr, s_11},
	{"Tropical Angel", "TROANGEL", nullptr, s_12},
	{"Wily Tower", "WILYTOWR", nullptr, s_13}};
const int mm_ntitles = int(sizeof(mm_titles) / sizeof(mm_titles[0]));
