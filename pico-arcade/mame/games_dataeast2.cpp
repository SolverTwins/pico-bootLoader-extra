/* Data East, 1984 to 1988. Made by tools/programs.py from tools/programs.txt */
#include "emu.h"
#include "mm_internal.h"
#define D(n) extern const game_driver driver_##n;
D(brkthru) D(brkthruj) D(brkthrut) D(forcebrk) D(brkthrubl) D(csilver) D(csilverj) D(csilverja) D(chelnov) D(chelnovu) D(chelnovj) D(cobracom) D(cobracoma) D(cobracomb) D(cobracomj) D(cobracomjb) D(darwin) D(exprraid) D(exprraidu) D(exprraidi) D(wexpress) D(wexpressb1) D(wexpressb2) D(wexpressb3) D(firetrap) D(firetrapa) D(firetrapj) D(firetrapbl) D(garyoret) D(gondo) D(gondou) D(makyosen) D(kchamp) D(kchamp2p) D(karatedo) D(kchamptec) D(karateda) D(kchampvs) D(kchampvs2) D(kchampvs3) D(kchampvs4) D(karatevs) D(karnov) D(karnova) D(karnovj) D(lastmisn) D(lastmisnu6) D(lastmisnu5) D(lastmisnj) D(oscar) D(oscarbl) D(oscaru) D(oscarj1) D(oscarj2) D(ghostb) D(ghostb2a) D(ghostb3) D(meikyuh) D(meikyuhbl) D(shackled) D(breywood) D(shootout) D(shootoutj) D(shootoutb) D(sidepckt) D(sidepcktj) D(sidepcktb) D(srdarwin) D(srdarwinj) D(wndrplnt)
const char *const mm_program = "picoDataEast84";
static const game_driver *const s_0[] = {&driver_brkthru, &driver_brkthruj, &driver_brkthrut, &driver_forcebrk, &driver_brkthrubl, nullptr};
static const game_driver *const s_1[] = {&driver_csilver, &driver_csilverj, &driver_csilverja, nullptr};
static const game_driver *const s_2[] = {&driver_chelnov, &driver_chelnovu, &driver_chelnovj, nullptr};
static const game_driver *const s_3[] = {&driver_cobracom, &driver_cobracoma, &driver_cobracomb, &driver_cobracomj, &driver_cobracomjb, nullptr};
static const game_driver *const s_4[] = {&driver_darwin, nullptr};
static const game_driver *const s_5[] = {&driver_exprraid, &driver_exprraidu, &driver_exprraidi, &driver_wexpress, &driver_wexpressb1, &driver_wexpressb2, &driver_wexpressb3, nullptr};
static const game_driver *const s_6[] = {&driver_firetrap, &driver_firetrapa, &driver_firetrapj, &driver_firetrapbl, nullptr};
static const game_driver *const s_7[] = {&driver_garyoret, nullptr};
static const game_driver *const s_8[] = {&driver_gondo, &driver_gondou, &driver_makyosen, nullptr};
static const game_driver *const s_9[] = {&driver_kchamp, &driver_kchamp2p, &driver_karatedo, &driver_kchamptec, &driver_karateda, nullptr};
static const game_driver *const s_10[] = {&driver_kchampvs, &driver_kchampvs2, &driver_kchampvs3, &driver_kchampvs4, &driver_karatevs, nullptr};
static const game_driver *const s_11[] = {&driver_karnov, &driver_karnova, &driver_karnovj, nullptr};
static const game_driver *const s_12[] = {&driver_lastmisn, &driver_lastmisnu6, &driver_lastmisnu5, &driver_lastmisnj, nullptr};
static const game_driver *const s_13[] = {&driver_oscar, &driver_oscarbl, &driver_oscaru, &driver_oscarj1, &driver_oscarj2, nullptr};
static const game_driver *const s_14[] = {&driver_ghostb, &driver_ghostb2a, &driver_ghostb3, &driver_meikyuh, &driver_meikyuhbl, nullptr};
static const game_driver *const s_15[] = {&driver_shackled, &driver_breywood, nullptr};
static const game_driver *const s_16[] = {&driver_shootout, &driver_shootoutj, &driver_shootoutb, nullptr};
static const game_driver *const s_17[] = {&driver_sidepckt, &driver_sidepcktj, &driver_sidepcktb, nullptr};
static const game_driver *const s_18[] = {&driver_srdarwin, &driver_srdarwinj, nullptr};
static const game_driver *const s_19[] = {&driver_wndrplnt, nullptr};
const mm_title_t mm_titles[] = {
	{"Break Thru", "BRKTHRU", nullptr, s_0},
	{"Captain Silver", "CSILVER", nullptr, s_1},
	{"Chelnov: Atomic Runner", "CHELNOV", nullptr, s_2},
	{"Cobra-Command", "COBRACOM", nullptr, s_3},
	{"Darwin 4078", "DARWIN", nullptr, s_4},
	{"Express Raider", "EXPRRAID", nullptr, s_5},
	{"Fire Trap", "FIRETRAP", nullptr, s_6},
	{"Garyo Retsuden", "GARYORET", nullptr, s_7},
	{"Gondomania", "GONDO", nullptr, s_8},
	{"Karate Champ", "KCHAMP", nullptr, s_9},
	{"Karate Champ VS", "KCHAMPVS", nullptr, s_10},
	{"Karnov", "KARNOV", nullptr, s_11},
	{"Last Mission", "LASTMISN", nullptr, s_12},
	{"Psycho-Nics Oscar", "OSCAR", nullptr, s_13},
	{"The Real Ghostbusters", "GHOSTB", nullptr, s_14},
	{"Shackled", "SHACKLED", nullptr, s_15},
	{"Shoot Out", "SHOOTOUT", nullptr, s_16},
	{"Side Pocket", "SIDEPCKT", nullptr, s_17},
	{"Super Real Darwin", "SRDARWIN", nullptr, s_18},
	{"Wonder Planet", "WNDRPLNT", nullptr, s_19}};
const int mm_ntitles = int(sizeof(mm_titles) / sizeof(mm_titles[0]));
