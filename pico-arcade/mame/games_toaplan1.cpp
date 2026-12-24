/* Toaplan, 1985 to 1987 */
#include "emu.h"
#include "mm_internal.h"
#define D(n) extern const game_driver driver_##n;
D(fshark) D(skyshark) D(skysharka) D(hishouza) D(fsharkb) D(hishouzab) D(fnshark) D(skysharkb) D(twincobr) D(twincobru) D(ktiger) D(ktigera) D(gulfwar2) D(gulfwar2a) D(wardner) D(wardnerb) D(pyros) D(wardnerj) D(wardnerjb) D(tigerh) D(tigerhj) D(tigerhb1) D(tigerhb2) D(tigerhb3) D(alcon) D(slapfigh) D(slapfigha) D(slapfighb1) D(slapfighb2) D(slapfighb3) D(grdian) D(getstarj) D(getstarb1) D(getstarb2) D(perfrman) D(perfrmanu)
const char *const mm_program = "picoToaplan1";
static const game_driver *const s_0[] = {&driver_fshark, &driver_skyshark, &driver_skysharka, &driver_hishouza, &driver_fsharkb, &driver_hishouzab, &driver_fnshark, &driver_skysharkb, nullptr};
static const game_driver *const s_1[] = {&driver_twincobr, &driver_twincobru, &driver_ktiger, &driver_ktigera, nullptr};
static const game_driver *const s_2[] = {&driver_gulfwar2, &driver_gulfwar2a, nullptr};
static const game_driver *const s_3[] = {&driver_wardner, &driver_wardnerb, &driver_pyros, &driver_wardnerj, &driver_wardnerjb, nullptr};
static const game_driver *const s_4[] = {&driver_tigerh, &driver_tigerhj, &driver_tigerhb1, &driver_tigerhb2, &driver_tigerhb3, nullptr};
static const game_driver *const s_5[] = {&driver_alcon, &driver_slapfigh, &driver_slapfigha, &driver_slapfighb1, &driver_slapfighb2, &driver_slapfighb3, nullptr};
static const game_driver *const s_6[] = {&driver_grdian, &driver_getstarj, &driver_getstarb1, &driver_getstarb2, nullptr};
static const game_driver *const s_7[] = {&driver_perfrman, &driver_perfrmanu, nullptr};
const mm_title_t mm_titles[] = {
	{"Flying Shark", "FSHARK", nullptr, s_0},
	{"Twin Cobra", "TWINCOBR", nullptr, s_1},
	{"Gulf War II", "GULFWAR2", nullptr, s_2},
	{"Wardner", "WARDNER", nullptr, s_3},
	{"Tiger-Heli", "TIGERH", nullptr, s_4},
	{"Slap Fight / Alcon", "ALCON", nullptr, s_5},
	{"Guardian", "GRDIAN", nullptr, s_6},
	{"Performan", "PERFRMAN", nullptr, s_7}};
const int mm_ntitles = int(sizeof(mm_titles) / sizeof(mm_titles[0]));
