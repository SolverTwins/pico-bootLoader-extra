/* Taito, 1986 to 1989 */
#include "emu.h"
#include "mm_internal.h"
#define D(n) extern const game_driver driver_##n;
D(arkanoid) D(arkanoidu) D(arkanoiduo) D(arkanoidj) D(arkanoidja) D(arkanoidjb) D(arkanoidpe) D(arkanoidjbl) D(arkanoidjbl2) D(ark1ball) D(arkangc) D(arkangc2) D(arkblock) D(arkbloc2) D(arkbloc3) D(block2) D(arkgcbl) D(arkgcbla) D(paddle2) D(arkatayt) D(arktayt2) D(arknoid2) D(arknoid2u) D(arknoid2j) D(arknoid2b) D(tnzs) D(tnzsj) D(tnzso) D(tnzsjo) D(tnzsuo) D(tnzsoa) D(tnzsop) D(rbisland) D(rbislando) D(jumping) D(jumpinga) D(jumpingi) D(rbislande) D(kikikai) D(knightb) D(kicknrun) D(kicknrunu) D(mexico86) D(volfied) D(volfiedu) D(volfiedj) D(volfiedo) D(volfieduo) D(volfiedjo) D(insectx) D(insectxj) D(insectxbl) D(extrmatn) D(extrmatnu) D(extrmatnur) D(extrmatnj) D(drtoppel) D(drtoppelu) D(drtoppelj) D(plumppop)
const char *const mm_program = "picoTaito";
static const game_driver *const s_0[] = {&driver_arkanoid, &driver_arkanoidu, &driver_arkanoiduo, &driver_arkanoidj, &driver_arkanoidja, &driver_arkanoidjb, &driver_arkanoidpe, &driver_arkanoidjbl, &driver_arkanoidjbl2, &driver_ark1ball, &driver_arkangc, &driver_arkangc2, &driver_arkblock, &driver_arkbloc2, &driver_arkbloc3, &driver_block2, &driver_arkgcbl, &driver_arkgcbla, &driver_paddle2, &driver_arkatayt, &driver_arktayt2, nullptr};
static const game_driver *const s_1[] = {&driver_arknoid2, &driver_arknoid2u, &driver_arknoid2j, &driver_arknoid2b, nullptr};
static const game_driver *const s_2[] = {&driver_tnzs, &driver_tnzsj, &driver_tnzso, &driver_tnzsjo, &driver_tnzsuo, &driver_tnzsoa, &driver_tnzsop, nullptr};
static const game_driver *const s_3[] = {&driver_rbisland, &driver_rbislando, &driver_jumping, &driver_jumpinga, &driver_jumpingi, nullptr};
static const game_driver *const s_4[] = {&driver_rbislande, nullptr};
static const game_driver *const s_5[] = {&driver_kikikai, &driver_knightb, nullptr};
static const game_driver *const s_6[] = {&driver_kicknrun, &driver_kicknrunu, &driver_mexico86, nullptr};
static const game_driver *const s_7[] = {&driver_volfied, &driver_volfiedu, &driver_volfiedj, &driver_volfiedo, &driver_volfieduo, &driver_volfiedjo, nullptr};
static const game_driver *const s_8[] = {&driver_insectx, &driver_insectxj, &driver_insectxbl, nullptr};
static const game_driver *const s_9[] = {&driver_extrmatn, &driver_extrmatnu, &driver_extrmatnur, &driver_extrmatnj, nullptr};
static const game_driver *const s_10[] = {&driver_drtoppel, &driver_drtoppelu, &driver_drtoppelj, nullptr};
static const game_driver *const s_11[] = {&driver_plumppop, nullptr};
const mm_title_t mm_titles[] = {
	{"Arkanoid", "ARKANOID", nullptr, s_0},
	{"Arkanoid: Revenge of Doh", "ARKNOID2", nullptr, s_1},
	{"The NewZealand Story", "TNZS", nullptr, s_2},
	{"Rainbow Islands", "RBISLAND", nullptr, s_3},
	{"Rainbow Islands Extra", "RBISLNDE", nullptr, s_4},
	{"KiKi KaiKai", "KIKIKAI", nullptr, s_5},
	{"Kick and Run", "KICKNRUN", nullptr, s_6},
	{"Volfied", "VOLFIED", nullptr, s_7},
	{"Insector X", "INSECTX", nullptr, s_8},
	{"Extermination", "EXTRMATN", nullptr, s_9},
	{"Dr. Toppel's Adventure", "DRTOPPEL", nullptr, s_10},
	{"Plump Pop", "PLUMPPOP", nullptr, s_11}};
const int mm_ntitles = int(sizeof(mm_titles) / sizeof(mm_titles[0]));
