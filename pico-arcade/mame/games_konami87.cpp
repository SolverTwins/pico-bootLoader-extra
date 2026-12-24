/* Konami, 1986 to 1988: 007121 and 007342 */
#include "emu.h"
#include "mm_internal.h"
#define D(n) extern const game_driver driver_##n;
D(hcastle) D(hcastlek) D(hcastlee) D(akumajou) D(akumajoun) D(combatsc) D(combatscb) D(mx5000) D(flkatck) D(flkatcka) D(fastlane) D(rockrage) D(rockragea) D(rockragej) D(battlnts) D(battlntsa) D(battlntsj) D(tricktrp) D(labyrunr) D(labyrunrk)
const char *const mm_program = "picoKonami87";
static const game_driver *const s_0[] = {&driver_hcastle, &driver_hcastlek, &driver_hcastlee, &driver_akumajou, &driver_akumajoun, nullptr};
static const game_driver *const s_1[] = {&driver_combatsc, &driver_combatscb, nullptr};
static const game_driver *const s_2[] = {&driver_mx5000, &driver_flkatck, &driver_flkatcka, nullptr};
static const game_driver *const s_3[] = {&driver_fastlane, nullptr};
static const game_driver *const s_4[] = {&driver_rockrage, &driver_rockragea, &driver_rockragej, nullptr};
static const game_driver *const s_5[] = {&driver_battlnts, &driver_battlntsa, &driver_battlntsj, nullptr};
static const game_driver *const s_6[] = {&driver_tricktrp, &driver_labyrunr, &driver_labyrunrk, nullptr};
const mm_title_t mm_titles[] = {
	{"Haunted Castle", "HCASTLE", nullptr, s_0},
	{"Combat School", "COMBATSC", nullptr, s_1},
	{"MX5000", "MX5000", nullptr, s_2},
	{"Fast Lane", "FASTLANE", nullptr, s_3},
	{"Rock'n Rage", "ROCKRAGE", nullptr, s_4},
	{"Battlantis", "BATTLNTS", nullptr, s_5},
	{"Labyrinth Runner", "TRICKTRP", nullptr, s_6}};
const int mm_ntitles = int(sizeof(mm_titles) / sizeof(mm_titles[0]));
