/* Technos Japan, 1985 to 1990. Made by tools/programs.py from tools/programs.txt */
#include "emu.h"
#include "mm_internal.h"
#define D(n) extern const game_driver driver_##n;
D(agress) D(agressb) D(battlane) D(battlane2) D(battlane3) D(blockout) D(blockout2) D(blockout3) D(blockoutj) D(chinagat) D(saiyugou) D(saiyugoub1) D(saiyugoub2) D(ddragon3) D(ddragon3j) D(ddragon3p) D(ddragon3b) D(maniach) D(maniach2) D(matmania) D(excthour) D(renegade) D(renegadeb) D(kuniokun) D(kuniokunb) D(spdodgeb) D(nkdodge) D(nkdodgeb) D(vball) D(vball2pj) D(vballb) D(vball2pjb) D(wwfsstar) D(wwfsstaru7) D(wwfsstaru6) D(wwfsstaru4) D(wwfsstarj) D(wwfsstarc) D(wwfsstarb) D(wwfsstarb2) D(xsleena) D(xsleenaj) D(solrwarr) D(xsleenab) D(xsleenaba) D(xsleenabb)
const char *const mm_program = "picoTechnos";
static const game_driver *const s_0[] = {&driver_agress, &driver_agressb, nullptr};
static const game_driver *const s_1[] = {&driver_battlane, &driver_battlane2, &driver_battlane3, nullptr};
static const game_driver *const s_2[] = {&driver_blockout, &driver_blockout2, &driver_blockout3, &driver_blockoutj, nullptr};
static const game_driver *const s_3[] = {&driver_chinagat, &driver_saiyugou, &driver_saiyugoub1, &driver_saiyugoub2, nullptr};
static const game_driver *const s_4[] = {&driver_ddragon3, &driver_ddragon3j, &driver_ddragon3p, &driver_ddragon3b, nullptr};
static const game_driver *const s_5[] = {&driver_maniach, &driver_maniach2, nullptr};
static const game_driver *const s_6[] = {&driver_matmania, &driver_excthour, nullptr};
static const game_driver *const s_7[] = {&driver_renegade, &driver_renegadeb, &driver_kuniokun, &driver_kuniokunb, nullptr};
static const game_driver *const s_8[] = {&driver_spdodgeb, &driver_nkdodge, &driver_nkdodgeb, nullptr};
static const game_driver *const s_9[] = {&driver_vball, &driver_vball2pj, &driver_vballb, &driver_vball2pjb, nullptr};
static const game_driver *const s_10[] = {&driver_wwfsstar, &driver_wwfsstaru7, &driver_wwfsstaru6, &driver_wwfsstaru4, &driver_wwfsstarj, &driver_wwfsstarc, &driver_wwfsstarb, &driver_wwfsstarb2, nullptr};
static const game_driver *const s_11[] = {&driver_xsleena, &driver_xsleenaj, &driver_solrwarr, &driver_xsleenab, &driver_xsleenaba, &driver_xsleenabb, nullptr};
const mm_title_t mm_titles[] = {
	{"Agress - Missile Daisenryaku", "AGRESS", nullptr, s_0},
	{"Battle Lane! Vol. 5", "BATTLANE", nullptr, s_1},
	{"Block Out", "BLOCKOUT", nullptr, s_2},
	{"China Gate", "CHINAGAT", nullptr, s_3},
	{"Double Dragon 3", "DDRAGON3", nullptr, s_4},
	{"Mania Challenge", "MANIACH", nullptr, s_5},
	{"Mat Mania", "MATMANIA", nullptr, s_6},
	{"Renegade", "RENEGADE", nullptr, s_7},
	{"Super Dodge Ball", "SPDODGEB", nullptr, s_8},
	{"V'Ball", "VBALL", nullptr, s_9},
	{"WWF Superstars", "WWFSSTAR", nullptr, s_10},
	{"Xain'd Sleena", "XSLEENA", nullptr, s_11}};
const int mm_ntitles = int(sizeof(mm_titles) / sizeof(mm_titles[0]));
