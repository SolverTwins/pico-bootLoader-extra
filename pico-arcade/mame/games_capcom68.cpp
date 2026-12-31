/* Capcom before CPS, and Mitchell, 1987 to 1991. Made by tools/programs.py from tools/programs.txt */
#include "emu.h"
#include "mm_internal.h"
#define D(n) extern const game_driver driver_##n;
D(bionicc) D(bionicc1) D(bionicc2) D(topsecrt) D(topsecrt2) D(bioniccbl) D(bioniccbl2) D(block) D(blockr1) D(blockr2) D(blockj) D(blockbl) D(lastduel) D(lastduelo) D(lastduelj) D(lastduelb) D(leds2011) D(leds2011u) D(leds2011p) D(madgear) D(madgearj) D(ledstorm) D(pang) D(bbros) D(pompingw) D(pangb) D(pangbold) D(pangba) D(pangb2) D(pangbb) D(pangbc) D(sf) D(sfua) D(sfj) D(sfjan) D(sfjbl) D(sfan) D(sfp) D(sfw) D(spang) D(sbbros) D(spangj) D(spangbl) D(tigeroad) D(tigeroadu) D(toramich) D(tigeroadb)
const char *const mm_program = "picoCapcom68";
static const game_driver *const s_0[] = {&driver_bionicc, &driver_bionicc1, &driver_bionicc2, &driver_topsecrt, &driver_topsecrt2, &driver_bioniccbl, &driver_bioniccbl2, nullptr};
static const game_driver *const s_1[] = {&driver_block, &driver_blockr1, &driver_blockr2, &driver_blockj, &driver_blockbl, nullptr};
static const game_driver *const s_2[] = {&driver_lastduel, &driver_lastduelo, &driver_lastduelj, &driver_lastduelb, nullptr};
static const game_driver *const s_3[] = {&driver_leds2011, &driver_leds2011u, &driver_leds2011p, nullptr};
static const game_driver *const s_4[] = {&driver_madgear, &driver_madgearj, &driver_ledstorm, nullptr};
static const game_driver *const s_5[] = {&driver_pang, &driver_bbros, &driver_pompingw, &driver_pangb, &driver_pangbold, &driver_pangba, &driver_pangb2, &driver_pangbb, &driver_pangbc, nullptr};
static const game_driver *const s_6[] = {&driver_sf, &driver_sfua, &driver_sfj, &driver_sfjan, &driver_sfjbl, &driver_sfan, &driver_sfp, &driver_sfw, nullptr};
static const game_driver *const s_7[] = {&driver_spang, &driver_sbbros, &driver_spangj, &driver_spangbl, nullptr};
static const game_driver *const s_8[] = {&driver_tigeroad, &driver_tigeroadu, &driver_toramich, &driver_tigeroadb, nullptr};
const mm_title_t mm_titles[] = {
	{"Bionic Commando", "BIONICC", nullptr, s_0},
	{"Block Block", "BLOCK", nullptr, s_1},
	{"Last Duel", "LASTDUEL", nullptr, s_2},
	{"Led Storm Rally 2011", "LEDS2011", nullptr, s_3},
	{"Mad Gear", "MADGEAR", nullptr, s_4},
	{"Pang", "PANG", nullptr, s_5},
	{"Street Fighter", "SF", nullptr, s_6},
	{"Super Pang", "SPANG", nullptr, s_7},
	{"Tiger Road", "TIGEROAD", nullptr, s_8}};
const int mm_ntitles = int(sizeof(mm_titles) / sizeof(mm_titles[0]));
