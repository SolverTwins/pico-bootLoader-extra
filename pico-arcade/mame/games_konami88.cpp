/* Konami, 1987 to 1991: its own CPU. Made by tools/programs.py from tools/programs.txt */
#include "emu.h"
#include "mm_internal.h"
#define D(n) extern const game_driver driver_##n;
D(88games) D(konami88) D(hypsptsp) D(ajax) D(typhoon) D(ajaxj) D(aliens) D(aliens2) D(aliens3) D(aliens4) D(aliensu) D(aliensj) D(aliensj2) D(aliensa) D(blockhl) D(quarth) D(bottom9) D(bottom9n) D(mstadium) D(crimfght) D(crimfghtu) D(crimfghtj) D(esckids) D(esckidsj) D(gbusters) D(gbustersa) D(crazycop) D(parodius) D(parodiuse) D(parodiusj) D(parodiusa) D(rollerg) D(rollergj) D(spy) D(spyu) D(simpsons) D(simpsons4pe) D(simpsons4pe2) D(simpsons4pa) D(simpsons2p) D(simpsons2p2) D(simpsons2p3) D(simpsons2pa) D(simpsons2pj) D(scontra) D(scontraa) D(scontraj) D(suratk) D(suratka) D(suratkj) D(thunderx) D(thunderxa) D(thunderxb) D(thunderxj) D(vendetta) D(vendettar) D(vendettaz) D(vendettaun) D(vendetta2pw) D(vendetta2peba) D(vendetta2pun) D(vendetta2pu) D(vendetta2pd) D(vendettan) D(vendetta2pp)
const char *const mm_program = "picoKonami88";
static const game_driver *const s_0[] = {&driver_88games, &driver_konami88, &driver_hypsptsp, nullptr};
static const game_driver *const s_1[] = {&driver_ajax, &driver_typhoon, &driver_ajaxj, nullptr};
static const game_driver *const s_2[] = {&driver_aliens, &driver_aliens2, &driver_aliens3, &driver_aliens4, &driver_aliensu, &driver_aliensj, &driver_aliensj2, &driver_aliensa, nullptr};
static const game_driver *const s_3[] = {&driver_blockhl, &driver_quarth, nullptr};
static const game_driver *const s_4[] = {&driver_bottom9, &driver_bottom9n, &driver_mstadium, nullptr};
static const game_driver *const s_5[] = {&driver_crimfght, &driver_crimfghtu, &driver_crimfghtj, nullptr};
static const game_driver *const s_6[] = {&driver_esckids, &driver_esckidsj, nullptr};
static const game_driver *const s_7[] = {&driver_gbusters, &driver_gbustersa, &driver_crazycop, nullptr};
static const game_driver *const s_8[] = {&driver_parodius, &driver_parodiuse, &driver_parodiusj, &driver_parodiusa, nullptr};
static const game_driver *const s_9[] = {&driver_rollerg, &driver_rollergj, nullptr};
static const game_driver *const s_10[] = {&driver_spy, &driver_spyu, nullptr};
static const game_driver *const s_11[] = {&driver_simpsons, &driver_simpsons4pe, &driver_simpsons4pe2, &driver_simpsons4pa, &driver_simpsons2p, &driver_simpsons2p2, &driver_simpsons2p3, &driver_simpsons2pa, &driver_simpsons2pj, nullptr};
static const game_driver *const s_12[] = {&driver_scontra, &driver_scontraa, &driver_scontraj, nullptr};
static const game_driver *const s_13[] = {&driver_suratk, &driver_suratka, &driver_suratkj, nullptr};
static const game_driver *const s_14[] = {&driver_thunderx, &driver_thunderxa, &driver_thunderxb, &driver_thunderxj, nullptr};
static const game_driver *const s_15[] = {&driver_vendetta, &driver_vendettar, &driver_vendettaz, &driver_vendettaun, &driver_vendetta2pw, &driver_vendetta2peba, &driver_vendetta2pun, &driver_vendetta2pu, &driver_vendetta2pd, &driver_vendettan, &driver_vendetta2pp, nullptr};
const mm_title_t mm_titles[] = {
	{"88 Games", "88GAMES", nullptr, s_0},
	{"Ajax", "AJAX", nullptr, s_1},
	{"Aliens", "ALIENS", nullptr, s_2},
	{"Block Hole", "BLOCKHL", nullptr, s_3},
	{"Bottom of the Ninth", "BOTTOM9", nullptr, s_4},
	{"Crime Fighters", "CRIMFGHT", nullptr, s_5},
	{"Escape Kids", "ESCKIDS", nullptr, s_6},
	{"Gang Busters", "GBUSTERS", nullptr, s_7},
	{"Parodius DA!", "PARODIUS", nullptr, s_8},
	{"Rollergames", "ROLLERG", nullptr, s_9},
	{"S.P.Y.", "SPY", nullptr, s_10},
	{"The Simpsons", "SIMPSONS", nullptr, s_11},
	{"Super Contra", "SCONTRA", nullptr, s_12},
	{"Surprise Attack", "SURATK", nullptr, s_13},
	{"Thunder Cross", "THUNDERX", nullptr, s_14},
	{"Vendetta", "VENDETTA", nullptr, s_15}};
const int mm_ntitles = int(sizeof(mm_titles) / sizeof(mm_titles[0]));
