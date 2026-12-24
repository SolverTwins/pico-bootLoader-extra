/* Capcom, 1984 to 1987 */
#include "emu.h"
#include "mm_internal.h"
#define D(n) extern const game_driver driver_##n;
D(gng) D(gngt) D(gnga) D(gngc) D(makaimur) D(makaimurc) D(makaimurg) D(gngbl) D(commando) D(commandou) D(commandoj) D(sinvasn) D(gunsmoke) D(gunsmokej) D(gunsmokeu) D(gunsmokeua) D(gunsmokeub)
D(blktiger) D(blktigera) D(blktigerb1) D(blktigerb2) D(blkdrgon) D(blkdrgonb) D(sectionz) D(sectionza) D(lwings) D(lwings2) D(lwingsj) D(trojan) D(trojanr) D(trojanj) D(trojana) D(sidearms) D(sidearmsu) D(sidearmsj)
D(srumbler) D(srumbler2) D(srumbler3) D(rushcrsh) D(sonson) D(sonsonj) D(vulgus) D(vulgusa) D(vulgusj) D(exedexes) D(savgbees)
const char *const mm_program = "picoCapcom";
static const game_driver *const s_gng[] = {&driver_gng, &driver_gngt, &driver_gnga, &driver_gngc, &driver_makaimur, &driver_makaimurc, &driver_makaimurg, &driver_gngbl, nullptr};
static const game_driver *const s_com[] = {&driver_commando, &driver_commandou, &driver_commandoj, &driver_sinvasn, nullptr};
static const game_driver *const s_gun[] = {&driver_gunsmoke, &driver_gunsmokeu, &driver_gunsmokeua, &driver_gunsmokeub, &driver_gunsmokej, nullptr};
static const game_driver *const s_blk[] = {&driver_blktiger, &driver_blktigera, &driver_blkdrgon, &driver_blktigerb1, &driver_blktigerb2, &driver_blkdrgonb, nullptr};
static const game_driver *const s_lw[] = {&driver_lwings, &driver_lwings2, &driver_lwingsj, nullptr}, *const s_sz[] = {&driver_sectionz, &driver_sectionza, nullptr}, *const s_tr[] = {&driver_trojan, &driver_trojana, &driver_trojanr, &driver_trojanj, nullptr};
static const game_driver *const s_sa[] = {&driver_sidearms, &driver_sidearmsu, &driver_sidearmsj, nullptr}, *const s_sr[] = {&driver_srumbler, &driver_srumbler2, &driver_srumbler3, &driver_rushcrsh, nullptr};
static const game_driver *const s_ss[] = {&driver_sonson, &driver_sonsonj, nullptr}, *const s_vu[] = {&driver_vulgus, &driver_vulgusa, &driver_vulgusj, nullptr}, *const s_ex[] = {&driver_exedexes, &driver_savgbees, nullptr};
const mm_title_t mm_titles[] = {
	{"Ghosts'n Goblins", "GNG", nullptr, s_gng}, {"Commando", "COMMANDO", nullptr, s_com}, {"Gun.Smoke", "GUNSMOKE", nullptr, s_gun}, {"Black Tiger", "BLKTIGER", nullptr, s_blk},
	{"Trojan", "TROJAN", nullptr, s_tr}, {"Legendary Wings", "LWINGS", nullptr, s_lw}, {"Section Z", "SECTIONZ", nullptr, s_sz}, {"Side Arms", "SIDEARMS", nullptr, s_sa},
	{"The Speed Rumbler", "SRUMBLER", nullptr, s_sr}, {"Son Son", "SONSON", nullptr, s_ss}, {"Vulgus", "VULGUS", nullptr, s_vu}, {"Exed Exes", "EXEDEXES", nullptr, s_ex}};
const int mm_ntitles = int(sizeof(mm_titles) / sizeof(mm_titles[0]));
