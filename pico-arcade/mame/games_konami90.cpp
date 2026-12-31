/* Konami, the 68000 boards of 1989 to 1991. Made by tools/programs.py from tools/programs.txt */
#include "emu.h"
#include "mm_internal.h"
#define D(n) extern const game_driver driver_##n;
D(blswhstl) D(blswhstla) D(detatwin) D(cuebrick) D(lgtnfght) D(lgtnfghta) D(lgtnfghtu) D(trigon) D(mia) D(mia2) D(punkshot) D(punkshot2) D(punkshot2e) D(punkshotj) D(ssriders) D(ssriderseaa) D(ssridersebd) D(ssridersebc) D(ssridersuda) D(ssridersuac) D(ssridersuab) D(ssridersubc) D(ssridersadd) D(ssridersabd) D(ssridersjad) D(ssridersjac) D(ssridersjbd) D(tmnt) D(tmntu) D(tmntua) D(tmntub) D(tmntuc) D(tmht) D(tmhta) D(tmhtb) D(tmntj) D(tmnta) D(tmht2p) D(tmht2pa) D(tmnt2pj) D(tmnt2po) D(thndrx2) D(thndrx2a) D(thndrx2j) D(tmnt2) D(tmnt2a) D(tmht22pe) D(tmht24pe) D(tmnt22pu) D(tmnt24pu) D(ultraman)
const char *const mm_program = "picoKonami90";
static const game_driver *const s_0[] = {&driver_blswhstl, &driver_blswhstla, &driver_detatwin, nullptr};
static const game_driver *const s_1[] = {&driver_cuebrick, nullptr};
static const game_driver *const s_2[] = {&driver_lgtnfght, &driver_lgtnfghta, &driver_lgtnfghtu, &driver_trigon, nullptr};
static const game_driver *const s_3[] = {&driver_mia, &driver_mia2, nullptr};
static const game_driver *const s_4[] = {&driver_punkshot, &driver_punkshot2, &driver_punkshot2e, &driver_punkshotj, nullptr};
static const game_driver *const s_5[] = {&driver_ssriders, &driver_ssriderseaa, &driver_ssridersebd, &driver_ssridersebc, &driver_ssridersuda, &driver_ssridersuac, &driver_ssridersuab, &driver_ssridersubc, &driver_ssridersadd, &driver_ssridersabd, &driver_ssridersjad, &driver_ssridersjac, &driver_ssridersjbd, nullptr};
static const game_driver *const s_6[] = {&driver_tmnt, &driver_tmntu, &driver_tmntua, &driver_tmntub, &driver_tmntuc, &driver_tmht, &driver_tmhta, &driver_tmhtb, &driver_tmntj, &driver_tmnta, &driver_tmht2p, &driver_tmht2pa, &driver_tmnt2pj, &driver_tmnt2po, nullptr};
static const game_driver *const s_7[] = {&driver_thndrx2, &driver_thndrx2a, &driver_thndrx2j, nullptr};
static const game_driver *const s_8[] = {&driver_tmnt2, &driver_tmnt2a, &driver_tmht22pe, &driver_tmht24pe, &driver_tmnt22pu, &driver_tmnt24pu, nullptr};
static const game_driver *const s_9[] = {&driver_ultraman, nullptr};
const mm_title_t mm_titles[] = {
	{"Bells & Whistles", "BLSWHSTL", nullptr, s_0},
	{"Cue Brick", "CUEBRICK", nullptr, s_1},
	{"Lightning Fighters", "LGTNFGHT", nullptr, s_2},
	{"M.I.A.", "MIA", nullptr, s_3},
	{"Punk Shot", "PUNKSHOT", nullptr, s_4},
	{"Sunset Riders", "SSRIDERS", nullptr, s_5},
	{"Teenage Mutant Ninja Turtles", "TMNT", nullptr, s_6},
	{"Thunder Cross II", "THNDRX2", nullptr, s_7},
	{"TMNT: Turtles in Time", "TMNT2", nullptr, s_8},
	{"Ultraman", "ULTRAMAN", nullptr, s_9}};
const int mm_ntitles = int(sizeof(mm_titles) / sizeof(mm_titles[0]));
