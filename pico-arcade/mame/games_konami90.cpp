/* Konami 1989-92 with a 68000 */
#include "emu.h"
#include "mm_internal.h"
#define D(n) extern const game_driver driver_##n;
D(ssriders) D(ssriderseaa) D(ssridersebd) D(ssridersebc) D(ssridersuda) D(ssridersuac) D(ssridersuab) D(ssridersubc) D(ssridersadd) D(ssridersabd) D(ssridersjad) D(ssridersjac) D(ssridersjbd) D(tmnt2) D(tmnt2a) D(tmht22pe) D(tmht24pe) D(tmnt22pu) D(tmnt24pu) D(tmnt) D(tmntu) D(tmntua) D(tmntub) D(tmntuc) D(tmht) D(tmhta) D(tmhtb) D(tmntj) D(tmnta) D(tmht2p) D(tmht2pa) D(tmnt2pj) D(tmnt2po) D(lgtnfght) D(lgtnfghta) D(lgtnfghtu) D(trigon) D(thndrx2) D(thndrx2a) D(thndrx2j) D(punkshot) D(punkshot2) D(punkshot2e) D(punkshotj) D(blswhstl) D(blswhstla) D(detatwin) D(mia) D(mia2) D(cuebrick) D(ultraman)
const char *const mm_program = "picoKonami90";
static const game_driver *const s_0[] = {&driver_ssriders, &driver_ssriderseaa, &driver_ssridersebd, &driver_ssridersebc, &driver_ssridersuda, &driver_ssridersuac, &driver_ssridersuab, &driver_ssridersubc, &driver_ssridersadd, &driver_ssridersabd, &driver_ssridersjad, &driver_ssridersjac, &driver_ssridersjbd, nullptr};
static const game_driver *const s_1[] = {&driver_tmnt2, &driver_tmnt2a, &driver_tmht22pe, &driver_tmht24pe, &driver_tmnt22pu, &driver_tmnt24pu, nullptr};
static const game_driver *const s_2[] = {&driver_tmnt, &driver_tmntu, &driver_tmntua, &driver_tmntub, &driver_tmntuc, &driver_tmht, &driver_tmhta, &driver_tmhtb, &driver_tmntj, &driver_tmnta, &driver_tmht2p, &driver_tmht2pa, &driver_tmnt2pj, &driver_tmnt2po, nullptr};
static const game_driver *const s_3[] = {&driver_lgtnfght, &driver_lgtnfghta, &driver_lgtnfghtu, &driver_trigon, nullptr};
static const game_driver *const s_4[] = {&driver_thndrx2, &driver_thndrx2a, &driver_thndrx2j, nullptr};
static const game_driver *const s_5[] = {&driver_punkshot, &driver_punkshot2, &driver_punkshot2e, &driver_punkshotj, nullptr};
static const game_driver *const s_6[] = {&driver_blswhstl, &driver_blswhstla, &driver_detatwin, nullptr};
static const game_driver *const s_7[] = {&driver_mia, &driver_mia2, nullptr};
static const game_driver *const s_8[] = {&driver_cuebrick, nullptr};
static const game_driver *const s_9[] = {&driver_ultraman, nullptr};
const mm_title_t mm_titles[] = {
	{"Sunset Riders", "SSRIDERS", nullptr, s_0},
	{"TMNT: Turtles in Time", "TMNT2", nullptr, s_1},
	{"Teenage Mutant Ninja Turtles", "TMNT", nullptr, s_2},
	{"Lightning Fighters", "LGTNFGHT", nullptr, s_3},
	{"Thunder Cross II", "THNDRX2", nullptr, s_4},
	{"Punk Shot", "PUNKSHOT", nullptr, s_5},
	{"Bells & Whistles", "BLSWHSTL", nullptr, s_6},
	{"M.I.A.", "MIA", nullptr, s_7},
	{"Cue Brick", "CUEBRICK", nullptr, s_8},
	{"Ultraman", "ULTRAMAN", nullptr, s_9}};
const int mm_ntitles = int(sizeof(mm_titles) / sizeof(mm_titles[0]));
