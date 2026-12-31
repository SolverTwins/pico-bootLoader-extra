/* SNK, 1984 to 1988: three Z80s. Made by tools/programs.py from tools/programs.txt */
#include "emu.h"
#include "mm_internal.h"
#define D(n) extern const game_driver driver_##n;
D(aso) D(alphamis) D(arian) D(athena) D(athenab) D(sathena) D(bermudat) D(bermudatj) D(canvas) D(chopper) D(choppera) D(chopperb) D(legofair) D(fsoccer) D(fsoccerj) D(fsoccerb) D(fsoccerba) D(gwar) D(gwarj) D(gwara) D(gwarab) D(gwarb) D(ikari) D(ikaria) D(ikaria2) D(ikarinc) D(ikarijp) D(ikarijpb) D(ikariram) D(mainsnk) D(psychos) D(psychosj) D(tnk3) D(tnk3j) D(tnk3b) D(victroad) D(dogosoke) D(dogosokb)
const char *const mm_program = "picoSNK";
static const game_driver *const s_0[] = {&driver_aso, &driver_alphamis, &driver_arian, nullptr};
static const game_driver *const s_1[] = {&driver_athena, &driver_athenab, &driver_sathena, nullptr};
static const game_driver *const s_2[] = {&driver_bermudat, &driver_bermudatj, nullptr};
static const game_driver *const s_3[] = {&driver_canvas, nullptr};
static const game_driver *const s_4[] = {&driver_chopper, &driver_choppera, &driver_chopperb, &driver_legofair, nullptr};
static const game_driver *const s_5[] = {&driver_fsoccer, &driver_fsoccerj, &driver_fsoccerb, &driver_fsoccerba, nullptr};
static const game_driver *const s_6[] = {&driver_gwar, &driver_gwarj, &driver_gwara, &driver_gwarab, &driver_gwarb, nullptr};
static const game_driver *const s_7[] = {&driver_ikari, &driver_ikaria, &driver_ikaria2, &driver_ikarinc, &driver_ikarijp, &driver_ikarijpb, &driver_ikariram, nullptr};
static const game_driver *const s_8[] = {&driver_mainsnk, nullptr};
static const game_driver *const s_9[] = {&driver_psychos, &driver_psychosj, nullptr};
static const game_driver *const s_10[] = {&driver_tnk3, &driver_tnk3j, &driver_tnk3b, nullptr};
static const game_driver *const s_11[] = {&driver_victroad, &driver_dogosoke, &driver_dogosokb, nullptr};
const mm_title_t mm_titles[] = {
	{"ASO: Armored Scrum Object", "ASO", nullptr, s_0},
	{"Athena", "ATHENA", nullptr, s_1},
	{"Bermuda Triangle", "BERMUDAT", nullptr, s_2},
	{"Canvas Croquis", "CANVAS", nullptr, s_3},
	{"Chopper I", "CHOPPER", nullptr, s_4},
	{"Fighting Soccer", "FSOCCER", nullptr, s_5},
	{"Guerrilla War", "GWAR", nullptr, s_6},
	{"Ikari Warriors", "IKARI", nullptr, s_7},
	{"Main Event", "MAINSNK", nullptr, s_8},
	{"Psycho Soldier", "PSYCHOS", nullptr, s_9},
	{"T.N.K. III", "TNK3", nullptr, s_10},
	{"Victory Road", "VICTROAD", nullptr, s_11}};
const int mm_ntitles = int(sizeof(mm_titles) / sizeof(mm_titles[0]));
