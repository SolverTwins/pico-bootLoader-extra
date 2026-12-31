/* Capcom, 1984 to 1987: Z80 and 6809. Made by tools/programs.py from tools/programs.txt */
#include "emu.h"
#include "mm_internal.h"
#define D(n) extern const game_driver driver_##n;
D(blktiger) D(blktigera) D(blkdrgon) D(blktigerb1) D(blktigerb2) D(blkdrgonb) D(commando) D(commandou) D(commandoj) D(sinvasn) D(exedexes) D(savgbees) D(gng) D(gngt) D(gnga) D(gngc) D(makaimur) D(makaimurc) D(makaimurg) D(gngbl) D(gunsmoke) D(gunsmokeu) D(gunsmokeua) D(gunsmokeub) D(gunsmokej) D(lwings) D(lwings2) D(lwingsj) D(higemaru) D(sectionz) D(sectionza) D(sidearms) D(sidearmsu) D(sidearmsj) D(sonson) D(sonsonj) D(srumbler) D(srumbler2) D(srumbler3) D(rushcrsh) D(trojan) D(trojana) D(trojanr) D(trojanj) D(vulgus) D(vulgusa) D(vulgusj)
const char *const mm_program = "picoCapcom";
static const game_driver *const s_0[] = {&driver_blktiger, &driver_blktigera, &driver_blkdrgon, &driver_blktigerb1, &driver_blktigerb2, &driver_blkdrgonb, nullptr};
static const game_driver *const s_1[] = {&driver_commando, &driver_commandou, &driver_commandoj, &driver_sinvasn, nullptr};
static const game_driver *const s_2[] = {&driver_exedexes, &driver_savgbees, nullptr};
static const game_driver *const s_3[] = {&driver_gng, &driver_gngt, &driver_gnga, &driver_gngc, &driver_makaimur, &driver_makaimurc, &driver_makaimurg, &driver_gngbl, nullptr};
static const game_driver *const s_4[] = {&driver_gunsmoke, &driver_gunsmokeu, &driver_gunsmokeua, &driver_gunsmokeub, &driver_gunsmokej, nullptr};
static const game_driver *const s_5[] = {&driver_lwings, &driver_lwings2, &driver_lwingsj, nullptr};
static const game_driver *const s_6[] = {&driver_higemaru, nullptr};
static const game_driver *const s_7[] = {&driver_sectionz, &driver_sectionza, nullptr};
static const game_driver *const s_8[] = {&driver_sidearms, &driver_sidearmsu, &driver_sidearmsj, nullptr};
static const game_driver *const s_9[] = {&driver_sonson, &driver_sonsonj, nullptr};
static const game_driver *const s_10[] = {&driver_srumbler, &driver_srumbler2, &driver_srumbler3, &driver_rushcrsh, nullptr};
static const game_driver *const s_11[] = {&driver_trojan, &driver_trojana, &driver_trojanr, &driver_trojanj, nullptr};
static const game_driver *const s_12[] = {&driver_vulgus, &driver_vulgusa, &driver_vulgusj, nullptr};
const mm_title_t mm_titles[] = {
	{"Black Tiger", "BLKTIGER", nullptr, s_0},
	{"Commando", "COMMANDO", nullptr, s_1},
	{"Exed Exes", "EXEDEXES", nullptr, s_2},
	{"Ghosts'n Goblins", "GNG", nullptr, s_3},
	{"Gun.Smoke", "GUNSMOKE", nullptr, s_4},
	{"Legendary Wings", "LWINGS", nullptr, s_5},
	{"Pirate Ship Higemaru", "HIGEMARU", nullptr, s_6},
	{"Section Z", "SECTIONZ", nullptr, s_7},
	{"Side Arms", "SIDEARMS", nullptr, s_8},
	{"Son Son", "SONSON", nullptr, s_9},
	{"The Speed Rumbler", "SRUMBLER", nullptr, s_10},
	{"Trojan", "TROJAN", nullptr, s_11},
	{"Vulgus", "VULGUS", nullptr, s_12}};
const int mm_ntitles = int(sizeof(mm_titles) / sizeof(mm_titles[0]));
