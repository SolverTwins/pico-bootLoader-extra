/* Atari Games, 1984 to 1989: 68000 and T11. Made by tools/programs.py from tools/programs.txt */
#include "emu.h"
#include "mm_internal.h"
#define D(n) extern const game_driver driver_##n;
D(720) D(720r3) D(720r2) D(720r1) D(720g) D(720gr1) D(gauntlet) D(gauntlets) D(gauntletj) D(gauntletg) D(gauntletj12) D(gauntletr9) D(gauntletgr8) D(gauntletr7) D(gauntletgr6) D(gauntletr5) D(gauntletr4) D(gauntletgr3) D(gauntletr2) D(gauntletr1) D(gauntlet2p) D(gauntlet2pj) D(gauntlet2pg) D(gauntlet2pr3) D(gauntlet2pj2) D(gauntlet2pg1) D(gaunt2) D(gaunt2g) D(gaunt22p) D(gaunt22p1) D(gaunt22pg) D(indytemp) D(indytemp2) D(indytemp3) D(indytemp4) D(indytempd) D(indytempc) D(klax) D(klax5) D(klax4) D(klaxj4) D(klaxj3) D(klaxd2) D(marble) D(marble2) D(marble3) D(marble4) D(marble5) D(paperboy) D(paperboyr2) D(paperboyr1) D(peterpak) D(roadblst) D(roadblstg) D(roadblst3) D(roadblstg2) D(roadblst2) D(roadblstg1) D(roadblst1) D(roadblstc) D(roadblstcg) D(roadblstc1) D(roadblstgu) D(roadrunn) D(roadrunn2) D(roadrunn1) D(vindctr2)
const char *const mm_program = "picoAtari16";
static const game_driver *const s_0[] = {&driver_720, &driver_720r3, &driver_720r2, &driver_720r1, &driver_720g, &driver_720gr1, nullptr};
static const game_driver *const s_1[] = {&driver_gauntlet, &driver_gauntlets, &driver_gauntletj, &driver_gauntletg, &driver_gauntletj12, &driver_gauntletr9, &driver_gauntletgr8, &driver_gauntletr7, &driver_gauntletgr6, &driver_gauntletr5, &driver_gauntletr4, &driver_gauntletgr3, &driver_gauntletr2, &driver_gauntletr1, &driver_gauntlet2p, &driver_gauntlet2pj, &driver_gauntlet2pg, &driver_gauntlet2pr3, &driver_gauntlet2pj2, &driver_gauntlet2pg1, nullptr};
static const game_driver *const s_2[] = {&driver_gaunt2, &driver_gaunt2g, &driver_gaunt22p, &driver_gaunt22p1, &driver_gaunt22pg, nullptr};
static const game_driver *const s_3[] = {&driver_indytemp, &driver_indytemp2, &driver_indytemp3, &driver_indytemp4, &driver_indytempd, &driver_indytempc, nullptr};
static const game_driver *const s_4[] = {&driver_klax, &driver_klax5, &driver_klax4, &driver_klaxj4, &driver_klaxj3, &driver_klaxd2, nullptr};
static const game_driver *const s_5[] = {&driver_marble, &driver_marble2, &driver_marble3, &driver_marble4, &driver_marble5, nullptr};
static const game_driver *const s_6[] = {&driver_paperboy, &driver_paperboyr2, &driver_paperboyr1, nullptr};
static const game_driver *const s_7[] = {&driver_peterpak, nullptr};
static const game_driver *const s_8[] = {&driver_roadblst, &driver_roadblstg, &driver_roadblst3, &driver_roadblstg2, &driver_roadblst2, &driver_roadblstg1, &driver_roadblst1, &driver_roadblstc, &driver_roadblstcg, &driver_roadblstc1, &driver_roadblstgu, nullptr};
static const game_driver *const s_9[] = {&driver_roadrunn, &driver_roadrunn2, &driver_roadrunn1, nullptr};
static const game_driver *const s_10[] = {&driver_vindctr2, nullptr};
const mm_title_t mm_titles[] = {
	{"720 Degrees", "720", nullptr, s_0},
	{"Gauntlet", "GAUNTLET", nullptr, s_1},
	{"Gauntlet II", "GAUNT2", nullptr, s_2},
	{"Indiana Jones and the Temple of Doom", "INDYTEMP", nullptr, s_3},
	{"Klax", "KLAX", nullptr, s_4},
	{"Marble Madness", "MARBLE", nullptr, s_5},
	{"Paperboy", "PAPERBOY", nullptr, s_6},
	{"Peter Pack Rat", "PETERPAK", nullptr, s_7},
	{"Road Blasters", "ROADBLST", nullptr, s_8},
	{"Road Runner", "ROADRUNN", nullptr, s_9},
	{"Vindicators Part II", "VINDCTR2", nullptr, s_10}};
const int mm_ntitles = int(sizeof(mm_titles) / sizeof(mm_titles[0]));
