/* Taito and Irem, 1982 to 1986 */
#include "emu.h"
#include "mm_internal.h"
#define D(n) extern const game_driver driver_##n;
D(elevator) D(elevatora) D(elevatorb) D(junglek) D(junglekas) D(junglekj2) D(junglekj2a) D(jungleh) D(piratpet) D(jungleby) D(frontlin) D(frontlina) D(alpine) D(alpinea) D(wwestern) D(wwestern1) D(lkage) D(lkageo) D(lkageo2) D(lkagem) D(lkageb) D(lkageb2) D(lkageb3) D(lkageb4) D(flstory) D(flstoryo) D(onna34ro) D(onna34roa) D(retofinv) D(retofinvb) D(retofinvb1) D(retofinvb2) D(retofinvb3) D(chaknpop) D(mpatrol) D(mpatrolw) D(mranger) D(travrusa) D(travrusab) D(travrusab2) D(mototour) D(motorace) D(troangel) D(newtangl) D(10yard) D(10yardj) D(vs10yard) D(vs10yardj) D(vs10yardu) D(10yard85)
const char *const mm_program = "picoTaito2";
static const game_driver *const s_0[] = {&driver_elevator, &driver_elevatora, &driver_elevatorb, nullptr};
static const game_driver *const s_1[] = {&driver_junglek, &driver_junglekas, &driver_junglekj2, &driver_junglekj2a, &driver_jungleh, &driver_piratpet, &driver_jungleby, nullptr};
static const game_driver *const s_2[] = {&driver_frontlin, &driver_frontlina, nullptr};
static const game_driver *const s_3[] = {&driver_alpine, &driver_alpinea, nullptr};
static const game_driver *const s_4[] = {&driver_wwestern, &driver_wwestern1, nullptr};
static const game_driver *const s_5[] = {&driver_lkage, &driver_lkageo, &driver_lkageo2, &driver_lkagem, &driver_lkageb, &driver_lkageb2, &driver_lkageb3, &driver_lkageb4, nullptr};
static const game_driver *const s_6[] = {&driver_flstory, &driver_flstoryo, nullptr};
static const game_driver *const s_7[] = {&driver_onna34ro, &driver_onna34roa, nullptr};
static const game_driver *const s_8[] = {&driver_retofinv, &driver_retofinvb, &driver_retofinvb1, &driver_retofinvb2, &driver_retofinvb3, nullptr};
static const game_driver *const s_9[] = {&driver_chaknpop, nullptr};
static const game_driver *const s_10[] = {&driver_mpatrol, &driver_mpatrolw, &driver_mranger, nullptr};
static const game_driver *const s_11[] = {&driver_travrusa, &driver_travrusab, &driver_travrusab2, &driver_mototour, &driver_motorace, nullptr};
static const game_driver *const s_12[] = {&driver_troangel, &driver_newtangl, nullptr};
static const game_driver *const s_13[] = {&driver_10yard, &driver_10yardj, &driver_vs10yard, &driver_vs10yardj, &driver_vs10yardu, &driver_10yard85, nullptr};
const mm_title_t mm_titles[] = {
	{"Elevator Action", "ELEVATOR", nullptr, s_0},
	{"Jungle King / Jungle Hunt", "JUNGLEK", nullptr, s_1},
	{"Front Line", "FRONTLIN", nullptr, s_2},
	{"Alpine Ski", "ALPINE", nullptr, s_3},
	{"Wild Western", "WWESTERN", nullptr, s_4},
	{"The Legend of Kage", "LKAGE", nullptr, s_5},
	{"The FairyLand Story", "FLSTORY", nullptr, s_6},
	{"Onna Sanshirou", "ONNA34RO", nullptr, s_7},
	{"Return of the Invaders", "RETOFINV", nullptr, s_8},
	{"Chack'n Pop", "CHAKNPOP", nullptr, s_9},
	{"Moon Patrol", "MPATROL", nullptr, s_10},
	{"Traverse USA", "TRAVRUSA", nullptr, s_11},
	{"Tropical Angel", "TROANGEL", nullptr, s_12},
	{"10-Yard Fight", "TENYARD", nullptr, s_13}};
const int mm_ntitles = int(sizeof(mm_titles) / sizeof(mm_titles[0]));
