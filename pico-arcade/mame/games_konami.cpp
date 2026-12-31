/* Konami, 1983 to 1986. Made by tools/programs.py from tools/programs.txt */
#include "emu.h"
#include "mm_internal.h"
#define D(n) extern const game_driver driver_##n;
D(ddribble) D(ddribblep) D(finalizr) D(finalizra) D(finalizro) D(finalizrb) D(ironhors) D(ironhorsh) D(dairesya) D(jackal) D(jackalr) D(topgunr) D(jackalj) D(junofrst) D(junofrstg) D(megazone) D(megazonea) D(megazoneb) D(megazonej) D(megazoneh) D(megazonei) D(pandoras) D(scotrsht)
const char *const mm_program = "picoKonami2";
static const game_driver *const s_0[] = {&driver_ddribble, &driver_ddribblep, nullptr};
static const game_driver *const s_1[] = {&driver_finalizr, &driver_finalizra, &driver_finalizro, &driver_finalizrb, nullptr};
static const game_driver *const s_2[] = {&driver_ironhors, &driver_ironhorsh, &driver_dairesya, nullptr};
static const game_driver *const s_3[] = {&driver_jackal, &driver_jackalr, &driver_topgunr, &driver_jackalj, nullptr};
static const game_driver *const s_4[] = {&driver_junofrst, &driver_junofrstg, nullptr};
static const game_driver *const s_5[] = {&driver_megazone, &driver_megazonea, &driver_megazoneb, &driver_megazonej, &driver_megazoneh, &driver_megazonei, nullptr};
static const game_driver *const s_6[] = {&driver_pandoras, nullptr};
static const game_driver *const s_7[] = {&driver_scotrsht, nullptr};
const mm_title_t mm_titles[] = {
	{"Double Dribble", "DDRIBBLE", nullptr, s_0},
	{"Finalizer", "FINALIZR", nullptr, s_1},
	{"Iron Horse", "IRONHORS", nullptr, s_2},
	{"Jackal", "JACKAL", nullptr, s_3},
	{"Juno First", "JUNOFRST", nullptr, s_4},
	{"Mega Zone", "MEGAZONE", nullptr, s_5},
	{"Pandora's Palace", "PANDORAS", nullptr, s_6},
	{"Scooter Shooter", "SCOTRSHT", nullptr, s_7}};
const int mm_ntitles = int(sizeof(mm_titles) / sizeof(mm_titles[0]));
