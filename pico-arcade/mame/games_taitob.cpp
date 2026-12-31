/* Taito B, H and X systems, 1988 to 1994. Made by tools/programs.py from tools/programs.txt */
#include "emu.h"
#include "mm_internal.h"
#define D(n) extern const game_driver driver_##n;
D(ashura) D(ashuraj) D(ashurau) D(ballbros) D(crimec) D(crimecu) D(crimecj) D(dleague) D(dleaguej) D(gigandes) D(gigandesa) D(hitice) D(hiticerb) D(hiticej) D(kyustrkr) D(masterw) D(masterwu) D(masterwj) D(yukiwo) D(nastar) D(nastarw) D(rastsag2) D(pbobble) D(bublbust) D(rambo3) D(rambo3u) D(rambo3p) D(recordbr) D(gogold) D(ryujin) D(ryujina) D(selfeena) D(silentd) D(silentdj) D(silentdu) D(sbm) D(sbmj) D(spacedx) D(spacedxj) D(spacedxo) D(superman) D(supermanu) D(supermanj) D(twinhawk) D(twinhawku) D(daisenpu) D(viofight) D(viofightu) D(viofightj)
const char *const mm_program = "picoTaitoB";
static const game_driver *const s_0[] = {&driver_ashura, &driver_ashuraj, &driver_ashurau, nullptr};
static const game_driver *const s_1[] = {&driver_ballbros, nullptr};
static const game_driver *const s_2[] = {&driver_crimec, &driver_crimecu, &driver_crimecj, nullptr};
static const game_driver *const s_3[] = {&driver_dleague, &driver_dleaguej, nullptr};
static const game_driver *const s_4[] = {&driver_gigandes, &driver_gigandesa, nullptr};
static const game_driver *const s_5[] = {&driver_hitice, &driver_hiticerb, &driver_hiticej, nullptr};
static const game_driver *const s_6[] = {&driver_kyustrkr, nullptr};
static const game_driver *const s_7[] = {&driver_masterw, &driver_masterwu, &driver_masterwj, &driver_yukiwo, nullptr};
static const game_driver *const s_8[] = {&driver_nastar, &driver_nastarw, &driver_rastsag2, nullptr};
static const game_driver *const s_9[] = {&driver_pbobble, &driver_bublbust, nullptr};
static const game_driver *const s_10[] = {&driver_rambo3, &driver_rambo3u, &driver_rambo3p, nullptr};
static const game_driver *const s_11[] = {&driver_recordbr, &driver_gogold, nullptr};
static const game_driver *const s_12[] = {&driver_ryujin, &driver_ryujina, nullptr};
static const game_driver *const s_13[] = {&driver_selfeena, nullptr};
static const game_driver *const s_14[] = {&driver_silentd, &driver_silentdj, &driver_silentdu, nullptr};
static const game_driver *const s_15[] = {&driver_sbm, &driver_sbmj, nullptr};
static const game_driver *const s_16[] = {&driver_spacedx, &driver_spacedxj, &driver_spacedxo, nullptr};
static const game_driver *const s_17[] = {&driver_superman, &driver_supermanu, &driver_supermanj, nullptr};
static const game_driver *const s_18[] = {&driver_twinhawk, &driver_twinhawku, &driver_daisenpu, nullptr};
static const game_driver *const s_19[] = {&driver_viofight, &driver_viofightu, &driver_viofightj, nullptr};
const mm_title_t mm_titles[] = {
	{"Ashura Blaster", "ASHURA", nullptr, s_0},
	{"Balloon Brothers", "BALLBROS", nullptr, s_1},
	{"Crime City", "CRIMEC", nullptr, s_2},
	{"Dynamite League", "DLEAGUE", nullptr, s_3},
	{"Gigandes", "GIGANDES", nullptr, s_4},
	{"Hit the Ice", "HITICE", nullptr, s_5},
	{"Last Striker / Kyuukyoku no Striker", "KYUSTRKR", nullptr, s_6},
	{"Master of Weapon", "MASTERW", nullptr, s_7},
	{"Nastar", "NASTAR", nullptr, s_8},
	{"Puzzle Bobble", "PBOBBLE", nullptr, s_9},
	{"Rambo III", "RAMBO3", nullptr, s_10},
	{"Recordbreaker", "RECORDBR", nullptr, s_11},
	{"Ryu Jin", "RYUJIN", nullptr, s_12},
	{"Sel Feena", "SELFEENA", nullptr, s_13},
	{"Silent Dragon", "SILENTD", nullptr, s_14},
	{"Sonic Blast Man", "SBM", nullptr, s_15},
	{"Space Invaders DX", "SPACEDX", nullptr, s_16},
	{"Superman", "SUPERMAN", nullptr, s_17},
	{"Twin Hawk", "TWINHAWK", nullptr, s_18},
	{"Violence Fight", "VIOFIGHT", nullptr, s_19}};
const int mm_ntitles = int(sizeof(mm_titles) / sizeof(mm_titles[0]));
