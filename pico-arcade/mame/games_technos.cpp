/* Tecmo and Technos, 1985 to 1991 */
#include "emu.h"
#include "mm_internal.h"
#define D(n) extern const game_driver driver_##n;
D(shadoww) D(shadowwa) D(gaiden) D(ryukendn) D(ryukendna) D(wildfang) D(wildfangs) D(tknight) D(wildfangh) D(stratof) D(raiga) D(renegade) D(renegadeb) D(kuniokun) D(kuniokunb) D(xsleena) D(xsleenaj) D(solrwarr) D(xsleenab) D(xsleenaba) D(xsleenabb) D(chinagat) D(saiyugou) D(saiyugoub1) D(saiyugoub2) D(ddragon3) D(ddragon3j) D(ddragon3p) D(ddragon3b) D(wwfsstar) D(wwfsstaru7) D(wwfsstaru6) D(wwfsstaru4) D(wwfsstarj) D(wwfsstarc) D(wwfsstarb) D(wwfsstarb2) D(vball) D(vball2pj) D(vballb) D(vball2pjb) D(spdodgeb) D(nkdodge) D(nkdodgeb) D(tehkanwc) D(tehkanwcb) D(tehkanwcd) D(tehkanwch) D(solomon) D(solomonj)
const char *const mm_program = "picoTechnos";
static const game_driver *const s_0[] = {&driver_shadoww, &driver_shadowwa, &driver_gaiden, &driver_ryukendn, &driver_ryukendna, nullptr};
static const game_driver *const s_1[] = {&driver_wildfang, &driver_wildfangs, &driver_tknight, &driver_wildfangh, nullptr};
static const game_driver *const s_2[] = {&driver_stratof, &driver_raiga, nullptr};
static const game_driver *const s_3[] = {&driver_renegade, &driver_renegadeb, &driver_kuniokun, &driver_kuniokunb, nullptr};
static const game_driver *const s_4[] = {&driver_xsleena, &driver_xsleenaj, &driver_solrwarr, &driver_xsleenab, &driver_xsleenaba, &driver_xsleenabb, nullptr};
static const game_driver *const s_5[] = {&driver_chinagat, &driver_saiyugou, &driver_saiyugoub1, &driver_saiyugoub2, nullptr};
static const game_driver *const s_6[] = {&driver_ddragon3, &driver_ddragon3j, &driver_ddragon3p, &driver_ddragon3b, nullptr};
static const game_driver *const s_7[] = {&driver_wwfsstar, &driver_wwfsstaru7, &driver_wwfsstaru6, &driver_wwfsstaru4, &driver_wwfsstarj, &driver_wwfsstarc, &driver_wwfsstarb, &driver_wwfsstarb2, nullptr};
static const game_driver *const s_8[] = {&driver_vball, &driver_vball2pj, &driver_vballb, &driver_vball2pjb, nullptr};
static const game_driver *const s_9[] = {&driver_spdodgeb, &driver_nkdodge, &driver_nkdodgeb, nullptr};
static const game_driver *const s_10[] = {&driver_tehkanwc, &driver_tehkanwcb, &driver_tehkanwcd, &driver_tehkanwch, nullptr};
static const game_driver *const s_11[] = {&driver_solomon, &driver_solomonj, nullptr};
const mm_title_t mm_titles[] = {
	{"Ninja Gaiden", "NGAIDEN", nullptr, s_0},
	{"Tecmo Knight", "WILDFANG", nullptr, s_1},
	{"Raiga: Strato Fighter", "STRATOF", nullptr, s_2},
	{"Renegade", "RENEGADE", nullptr, s_3},
	{"Xain'd Sleena", "XSLEENA", nullptr, s_4},
	{"China Gate", "CHINAGAT", nullptr, s_5},
	{"Double Dragon 3", "DDRAGON3", nullptr, s_6},
	{"WWF Superstars", "WWFSSTAR", nullptr, s_7},
	{"V'Ball", "VBALL", nullptr, s_8},
	{"Super Dodge Ball", "SPDODGEB", nullptr, s_9},
	{"Tehkan World Cup", "TEHKANWC", nullptr, s_10},
	{"Solomon's Key", "SOLOMON", nullptr, s_11}};
const int mm_ntitles = int(sizeof(mm_titles) / sizeof(mm_titles[0]));
