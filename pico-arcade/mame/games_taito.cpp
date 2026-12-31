/* Taito, 1986 to 1990: Arkanoid, The NewZealand Story, L system. Made by tools/programs.py from tools/programs.txt */
#include "emu.h"
#include "mm_internal.h"
#define D(n) extern const game_driver driver_##n;
D(arkanoid) D(arkanoidu) D(arkanoiduo) D(arkanoidj) D(arkanoidja) D(arkanoidjb) D(arkanoidpe) D(arkanoidjbl) D(arkanoidjbl2) D(ark1ball) D(arkangc) D(arkangc2) D(arkblock) D(arkbloc2) D(arkbloc3) D(block2) D(arkgcbl) D(arkgcbla) D(paddle2) D(arkatayt) D(arktayt2) D(arknoid2) D(arknoid2u) D(arknoid2j) D(arknoid2b) D(champwr) D(champwru) D(champwrj) D(extrmatn) D(extrmatnu) D(extrmatnur) D(extrmatnj) D(fhawk) D(fhawkj) D(insectx) D(insectxj) D(insectxbl) D(kicknrun) D(kicknrunu) D(mexico86) D(kikikai) D(knightb) D(kurikint) D(kurikintw) D(kurikintu) D(kurikintj) D(kurikinta) D(tnzs) D(tnzsj) D(tnzso) D(tnzsjo) D(tnzsuo) D(tnzsoa) D(tnzsop) D(palamed) D(palamedj) D(plotting) D(plottinga) D(plottingb) D(plottingu) D(flipull) D(plumppop) D(puzznic) D(puzznicu) D(puzznicj) D(puzznici) D(puzznicb) D(puzznicba) D(raimais) D(raimaisj) D(raimaisjo) D(rbisland) D(rbislando) D(jumping) D(jumpinga) D(jumpingi) D(rbislande) D(volfied) D(volfiedu) D(volfiedj) D(volfiedo) D(volfieduo) D(volfiedjo)
const char *const mm_program = "picoTaito";
static const game_driver *const s_0[] = {&driver_arkanoid, &driver_arkanoidu, &driver_arkanoiduo, &driver_arkanoidj, &driver_arkanoidja, &driver_arkanoidjb, &driver_arkanoidpe, &driver_arkanoidjbl, &driver_arkanoidjbl2, &driver_ark1ball, &driver_arkangc, &driver_arkangc2, &driver_arkblock, &driver_arkbloc2, &driver_arkbloc3, &driver_block2, &driver_arkgcbl, &driver_arkgcbla, &driver_paddle2, &driver_arkatayt, &driver_arktayt2, nullptr};
static const game_driver *const s_1[] = {&driver_arknoid2, &driver_arknoid2u, &driver_arknoid2j, &driver_arknoid2b, nullptr};
static const game_driver *const s_2[] = {&driver_champwr, &driver_champwru, &driver_champwrj, nullptr};
static const game_driver *const s_3[] = {&driver_extrmatn, &driver_extrmatnu, &driver_extrmatnur, &driver_extrmatnj, nullptr};
static const game_driver *const s_4[] = {&driver_fhawk, &driver_fhawkj, nullptr};
static const game_driver *const s_5[] = {&driver_insectx, &driver_insectxj, &driver_insectxbl, nullptr};
static const game_driver *const s_6[] = {&driver_kicknrun, &driver_kicknrunu, &driver_mexico86, nullptr};
static const game_driver *const s_7[] = {&driver_kikikai, &driver_knightb, nullptr};
static const game_driver *const s_8[] = {&driver_kurikint, &driver_kurikintw, &driver_kurikintu, &driver_kurikintj, &driver_kurikinta, nullptr};
static const game_driver *const s_9[] = {&driver_tnzs, &driver_tnzsj, &driver_tnzso, &driver_tnzsjo, &driver_tnzsuo, &driver_tnzsoa, &driver_tnzsop, nullptr};
static const game_driver *const s_10[] = {&driver_palamed, &driver_palamedj, nullptr};
static const game_driver *const s_11[] = {&driver_plotting, &driver_plottinga, &driver_plottingb, &driver_plottingu, &driver_flipull, nullptr};
static const game_driver *const s_12[] = {&driver_plumppop, nullptr};
static const game_driver *const s_13[] = {&driver_puzznic, &driver_puzznicu, &driver_puzznicj, &driver_puzznici, &driver_puzznicb, &driver_puzznicba, nullptr};
static const game_driver *const s_14[] = {&driver_raimais, &driver_raimaisj, &driver_raimaisjo, nullptr};
static const game_driver *const s_15[] = {&driver_rbisland, &driver_rbislando, &driver_jumping, &driver_jumpinga, &driver_jumpingi, nullptr};
static const game_driver *const s_16[] = {&driver_rbislande, nullptr};
static const game_driver *const s_17[] = {&driver_volfied, &driver_volfiedu, &driver_volfiedj, &driver_volfiedo, &driver_volfieduo, &driver_volfiedjo, nullptr};
const mm_title_t mm_titles[] = {
	{"Arkanoid", "ARKANOID", nullptr, s_0},
	{"Arkanoid: Revenge of Doh", "ARKNOID2", nullptr, s_1},
	{"Champion Wrestler", "CHAMPWR", nullptr, s_2},
	{"Extermination", "EXTRMATN", nullptr, s_3},
	{"Fighting Hawk", "FHAWK", nullptr, s_4},
	{"Insector X", "INSECTX", nullptr, s_5},
	{"Kick and Run", "KICKNRUN", nullptr, s_6},
	{"KiKi KaiKai", "KIKIKAI", nullptr, s_7},
	{"Kuri Kinton", "KURIKINT", nullptr, s_8},
	{"The NewZealand Story", "TNZS", nullptr, s_9},
	{"Palamedes", "PALAMED", nullptr, s_10},
	{"Plotting", "PLOTTING", nullptr, s_11},
	{"Plump Pop", "PLUMPPOP", nullptr, s_12},
	{"Puzznic", "PUZZNIC", nullptr, s_13},
	{"Raimais", "RAIMAIS", nullptr, s_14},
	{"Rainbow Islands", "RBISLAND", nullptr, s_15},
	{"Rainbow Islands Extra", "RBISLNDE", nullptr, s_16},
	{"Volfied", "VOLFIED", nullptr, s_17}};
const int mm_ntitles = int(sizeof(mm_titles) / sizeof(mm_titles[0]));
