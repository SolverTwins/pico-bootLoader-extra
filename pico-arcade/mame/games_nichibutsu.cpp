/* Nichibutsu, 1981 to 1988. Made by tools/programs.py from tools/programs.txt */
#include "emu.h"
#include "mm_internal.h"
#define D(n) extern const game_driver driver_##n;
D(armedf) D(armedff) D(cop01) D(cop01a) D(galivan) D(galivan2) D(galivan3) D(cclimbr2) D(cclimbr2a) D(dynamski) D(friskyt) D(friskyta) D(friskytb) D(horekid) D(horekidb) D(horekidb2) D(boobhack) D(kozure) D(legion) D(legionj) D(legionj2) D(legionjb) D(legionjb2) D(magmax) D(magmaxa) D(mightguy) D(ninjemak) D(youma) D(youma2) D(radrad) D(radradj) D(rjammer) D(seicross) D(seicrossa) D(sectrzon) D(sectrzont) D(sectrzona) D(amazon) D(amazont) D(amatelas) D(terracre) D(terracreo) D(terracrea) D(terracren) D(terraf) D(terrafu) D(terrafua) D(terrafj) D(terrafjb) D(terrafb) D(tubep) D(tubepb) D(dangar) D(dangara) D(dangarj) D(dangarb) D(dangarbt)
const char *const mm_program = "picoNichibutsu";
static const game_driver *const s_0[] = {&driver_armedf, &driver_armedff, nullptr};
static const game_driver *const s_1[] = {&driver_cop01, &driver_cop01a, nullptr};
static const game_driver *const s_2[] = {&driver_galivan, &driver_galivan2, &driver_galivan3, nullptr};
static const game_driver *const s_3[] = {&driver_cclimbr2, &driver_cclimbr2a, nullptr};
static const game_driver *const s_4[] = {&driver_dynamski, nullptr};
static const game_driver *const s_5[] = {&driver_friskyt, &driver_friskyta, &driver_friskytb, nullptr};
static const game_driver *const s_6[] = {&driver_horekid, &driver_horekidb, &driver_horekidb2, &driver_boobhack, nullptr};
static const game_driver *const s_7[] = {&driver_kozure, nullptr};
static const game_driver *const s_8[] = {&driver_legion, &driver_legionj, &driver_legionj2, &driver_legionjb, &driver_legionjb2, nullptr};
static const game_driver *const s_9[] = {&driver_magmax, &driver_magmaxa, nullptr};
static const game_driver *const s_10[] = {&driver_mightguy, nullptr};
static const game_driver *const s_11[] = {&driver_ninjemak, &driver_youma, &driver_youma2, nullptr};
static const game_driver *const s_12[] = {&driver_radrad, &driver_radradj, nullptr};
static const game_driver *const s_13[] = {&driver_rjammer, nullptr};
static const game_driver *const s_14[] = {&driver_seicross, &driver_seicrossa, &driver_sectrzon, &driver_sectrzont, &driver_sectrzona, nullptr};
static const game_driver *const s_15[] = {&driver_amazon, &driver_amazont, &driver_amatelas, nullptr};
static const game_driver *const s_16[] = {&driver_terracre, &driver_terracreo, &driver_terracrea, &driver_terracren, nullptr};
static const game_driver *const s_17[] = {&driver_terraf, &driver_terrafu, &driver_terrafua, &driver_terrafj, &driver_terrafjb, &driver_terrafb, nullptr};
static const game_driver *const s_18[] = {&driver_tubep, &driver_tubepb, nullptr};
static const game_driver *const s_19[] = {&driver_dangar, &driver_dangara, &driver_dangarj, &driver_dangarb, &driver_dangarbt, nullptr};
const mm_title_t mm_titles[] = {
	{"Armed F", "ARMEDF", nullptr, s_0},
	{"Cop 01", "COP01", nullptr, s_1},
	{"Cosmo Police Galivan", "GALIVAN", nullptr, s_2},
	{"Crazy Climber 2", "CCLIMBR2", nullptr, s_3},
	{"Dynamic Ski", "DYNAMSKI", nullptr, s_4},
	{"Frisky Tom", "FRISKYT", nullptr, s_5},
	{"Kid no Hore Hore Daisakusen", "HOREKID", nullptr, s_6},
	{"Kozure Ookami", "KOZURE", nullptr, s_7},
	{"Legion", "LEGION", nullptr, s_8},
	{"Mag Max", "MAGMAX", nullptr, s_9},
	{"Mighty Guy", "MIGHTGUY", nullptr, s_10},
	{"Ninja Emaki", "NINJEMAK", nullptr, s_11},
	{"Radical Radial", "RADRAD", nullptr, s_12},
	{"Roller Jammer", "RJAMMER", nullptr, s_13},
	{"Seicross", "SEICROSS", nullptr, s_14},
	{"Soldier Girl Amazon", "AMAZON", nullptr, s_15},
	{"Terra Cresta", "TERRACRE", nullptr, s_16},
	{"Terra Force", "TERRAF", nullptr, s_17},
	{"Tube Panic", "TUBEP", nullptr, s_18},
	{"Ufo Robo Dangar", "DANGAR", nullptr, s_19}};
const int mm_ntitles = int(sizeof(mm_titles) / sizeof(mm_titles[0]));
