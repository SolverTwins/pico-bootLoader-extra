/* Taito, 1981 to 1985. Made by tools/programs.py from tools/programs.txt */
#include "emu.h"
#include "mm_internal.h"
#define D(n) extern const game_driver driver_##n;
D(alpine) D(alpinea) D(chaknpop) D(elevator) D(elevatora) D(elevatorb) D(flstory) D(flstoryo) D(frontlin) D(frontlina) D(junglek) D(junglekas) D(junglekj2) D(junglekj2a) D(jungleh) D(piratpet) D(jungleby) D(lkage) D(lkageo) D(lkageo2) D(lkagem) D(lkageb) D(lkageb2) D(lkageb3) D(lkageb4) D(onna34ro) D(onna34roa) D(qix) D(qixa) D(qixb) D(qixo) D(qix2) D(retofinv) D(retofinvb) D(retofinvb1) D(retofinvb2) D(retofinvb3) D(wwestern) D(wwestern1) D(zookeep) D(zookeep2) D(zookeep3)
const char *const mm_program = "picoTaito82";
static const game_driver *const s_0[] = {&driver_alpine, &driver_alpinea, nullptr};
static const game_driver *const s_1[] = {&driver_chaknpop, nullptr};
static const game_driver *const s_2[] = {&driver_elevator, &driver_elevatora, &driver_elevatorb, nullptr};
static const game_driver *const s_3[] = {&driver_flstory, &driver_flstoryo, nullptr};
static const game_driver *const s_4[] = {&driver_frontlin, &driver_frontlina, nullptr};
static const game_driver *const s_5[] = {&driver_junglek, &driver_junglekas, &driver_junglekj2, &driver_junglekj2a, &driver_jungleh, &driver_piratpet, &driver_jungleby, nullptr};
static const game_driver *const s_6[] = {&driver_lkage, &driver_lkageo, &driver_lkageo2, &driver_lkagem, &driver_lkageb, &driver_lkageb2, &driver_lkageb3, &driver_lkageb4, nullptr};
static const game_driver *const s_7[] = {&driver_onna34ro, &driver_onna34roa, nullptr};
static const game_driver *const s_8[] = {&driver_qix, &driver_qixa, &driver_qixb, &driver_qixo, &driver_qix2, nullptr};
static const game_driver *const s_9[] = {&driver_retofinv, &driver_retofinvb, &driver_retofinvb1, &driver_retofinvb2, &driver_retofinvb3, nullptr};
static const game_driver *const s_10[] = {&driver_wwestern, &driver_wwestern1, nullptr};
static const game_driver *const s_11[] = {&driver_zookeep, &driver_zookeep2, &driver_zookeep3, nullptr};
const mm_title_t mm_titles[] = {
	{"Alpine Ski", "ALPINE", nullptr, s_0},
	{"Chack'n Pop", "CHAKNPOP", nullptr, s_1},
	{"Elevator Action", "ELEVATOR", nullptr, s_2},
	{"The FairyLand Story", "FLSTORY", nullptr, s_3},
	{"Front Line", "FRONTLIN", nullptr, s_4},
	{"Jungle King / Jungle Hunt", "JUNGLEK", nullptr, s_5},
	{"The Legend of Kage", "LKAGE", nullptr, s_6},
	{"Onna Sanshirou", "ONNA34RO", nullptr, s_7},
	{"Qix", "QIX", nullptr, s_8},
	{"Return of the Invaders", "RETOFINV", nullptr, s_9},
	{"Wild Western", "WWESTERN", nullptr, s_10},
	{"Zoo Keeper", "ZOOKEEP", nullptr, s_11}};
const int mm_ntitles = int(sizeof(mm_titles) / sizeof(mm_titles[0]));
