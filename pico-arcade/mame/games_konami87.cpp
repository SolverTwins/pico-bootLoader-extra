/* Konami, 1986 to 1992: HD6309. Made by tools/programs.py from tools/programs.txt */
#include "emu.h"
#include "mm_internal.h"
#define D(n) extern const game_driver driver_##n;
D(battlnts) D(battlntsa) D(battlntsj) D(bladestl) D(bladestll) D(bladestle) D(combatsc) D(combatscb) D(devstors) D(devstorsx) D(devstorsv) D(devstors2) D(garuka) D(fastlane) D(hcastle) D(hcastlek) D(hcastlee) D(akumajou) D(akumajoun) D(hexion) D(hexionb) D(tricktrp) D(labyrunr) D(labyrunrk) D(mainevt) D(mainevto) D(mainevt2p) D(ringohja) D(mx5000) D(flkatck) D(flkatcka) D(rockrage) D(rockragea) D(rockragej)
const char *const mm_program = "picoKonami87";
static const game_driver *const s_0[] = {&driver_battlnts, &driver_battlntsa, &driver_battlntsj, nullptr};
static const game_driver *const s_1[] = {&driver_bladestl, &driver_bladestll, &driver_bladestle, nullptr};
static const game_driver *const s_2[] = {&driver_combatsc, &driver_combatscb, nullptr};
static const game_driver *const s_3[] = {&driver_devstors, &driver_devstorsx, &driver_devstorsv, &driver_devstors2, &driver_garuka, nullptr};
static const game_driver *const s_4[] = {&driver_fastlane, nullptr};
static const game_driver *const s_5[] = {&driver_hcastle, &driver_hcastlek, &driver_hcastlee, &driver_akumajou, &driver_akumajoun, nullptr};
static const game_driver *const s_6[] = {&driver_hexion, &driver_hexionb, nullptr};
static const game_driver *const s_7[] = {&driver_tricktrp, &driver_labyrunr, &driver_labyrunrk, nullptr};
static const game_driver *const s_8[] = {&driver_mainevt, &driver_mainevto, &driver_mainevt2p, &driver_ringohja, nullptr};
static const game_driver *const s_9[] = {&driver_mx5000, &driver_flkatck, &driver_flkatcka, nullptr};
static const game_driver *const s_10[] = {&driver_rockrage, &driver_rockragea, &driver_rockragej, nullptr};
const mm_title_t mm_titles[] = {
	{"Battlantis", "BATTLNTS", nullptr, s_0},
	{"Blades of Steel", "BLADESTL", nullptr, s_1},
	{"Combat School", "COMBATSC", nullptr, s_2},
	{"Devastators", "DEVSTORS", nullptr, s_3},
	{"Fast Lane", "FASTLANE", nullptr, s_4},
	{"Haunted Castle", "HCASTLE", nullptr, s_5},
	{"Hexion", "HEXION", nullptr, s_6},
	{"Labyrinth Runner", "TRICKTRP", nullptr, s_7},
	{"The Main Event", "MAINEVT", nullptr, s_8},
	{"MX5000", "MX5000", nullptr, s_9},
	{"Rock'n Rage", "ROCKRAGE", nullptr, s_10}};
const int mm_ntitles = int(sizeof(mm_titles) / sizeof(mm_titles[0]));
