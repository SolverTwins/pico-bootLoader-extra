/* Seibu Kaihatsu and TAD, 1983 to 1990. Made by tools/programs.py from tools/programs.txt */
#include "emu.h"
#include "mm_internal.h"
#define D(n) extern const game_driver driver_##n;
D(bloodbro) D(bloodbroj) D(bloodbroja) D(bloodbrou) D(bloodbrok) D(cabal) D(cabala) D(cabalukj) D(cabalbl) D(cabalbl2) D(cabalus) D(cabalus2) D(cabaluk) D(deadang) D(leadang) D(ghunter) D(ghunters) D(dynduke) D(dyndukea) D(dyndukej) D(dyndukeja) D(dyndukeu) D(empcity) D(empcityu) D(empcityj) D(empcityi) D(empcityfr) D(stfight) D(stfighta) D(stfightgb) D(kungfut) D(kungfuta) D(matchit) D(shisen) D(sichuan2) D(sichuan2a) D(raiden) D(raidenj) D(raidenu) D(raident) D(raidenk) D(raidenkb) D(raidenua) D(raidenb) D(raidenub) D(scion) D(scionc) D(skysmash) D(stinger) D(stinger2) D(finger) D(toki) D(tokiu) D(tokip) D(tokia) D(tokiua) D(juju) D(tokib) D(jujub) D(jujuba) D(wiz) D(wizt) D(wizta)
const char *const mm_program = "picoSeibu";
static const game_driver *const s_0[] = {&driver_bloodbro, &driver_bloodbroj, &driver_bloodbroja, &driver_bloodbrou, &driver_bloodbrok, nullptr};
static const game_driver *const s_1[] = {&driver_cabal, &driver_cabala, &driver_cabalukj, &driver_cabalbl, &driver_cabalbl2, &driver_cabalus, &driver_cabalus2, &driver_cabaluk, nullptr};
static const game_driver *const s_2[] = {&driver_deadang, &driver_leadang, &driver_ghunter, &driver_ghunters, nullptr};
static const game_driver *const s_3[] = {&driver_dynduke, &driver_dyndukea, &driver_dyndukej, &driver_dyndukeja, &driver_dyndukeu, nullptr};
static const game_driver *const s_4[] = {&driver_empcity, &driver_empcityu, &driver_empcityj, &driver_empcityi, &driver_empcityfr, &driver_stfight, &driver_stfighta, &driver_stfightgb, nullptr};
static const game_driver *const s_5[] = {&driver_kungfut, &driver_kungfuta, nullptr};
static const game_driver *const s_6[] = {&driver_matchit, &driver_shisen, &driver_sichuan2, &driver_sichuan2a, nullptr};
static const game_driver *const s_7[] = {&driver_raiden, &driver_raidenj, &driver_raidenu, &driver_raident, &driver_raidenk, &driver_raidenkb, &driver_raidenua, &driver_raidenb, &driver_raidenub, nullptr};
static const game_driver *const s_8[] = {&driver_scion, &driver_scionc, nullptr};
static const game_driver *const s_9[] = {&driver_skysmash, nullptr};
static const game_driver *const s_10[] = {&driver_stinger, &driver_stinger2, &driver_finger, nullptr};
static const game_driver *const s_11[] = {&driver_toki, &driver_tokiu, &driver_tokip, &driver_tokia, &driver_tokiua, &driver_juju, &driver_tokib, &driver_jujub, &driver_jujuba, nullptr};
static const game_driver *const s_12[] = {&driver_wiz, &driver_wizt, &driver_wizta, nullptr};
const mm_title_t mm_titles[] = {
	{"Blood Bros.", "BLOODBRO", nullptr, s_0},
	{"Cabal", "CABAL", nullptr, s_1},
	{"Dead Angle", "DEADANG", nullptr, s_2},
	{"Dynamite Duke", "DYNDUKE", nullptr, s_3},
	{"Empire City: 1931", "EMPCITY", nullptr, s_4},
	{"Kung-Fu Taikun", "KUNGFUT", nullptr, s_5},
	{"Match It", "MATCHIT", nullptr, s_6},
	{"Raiden", "RAIDEN", nullptr, s_7},
	{"Scion", "SCION", nullptr, s_8},
	{"Sky Smasher", "SKYSMASH", nullptr, s_9},
	{"Stinger", "STINGER", nullptr, s_10},
	{"Toki", "TOKI", nullptr, s_11},
	{"Wiz", "WIZ", nullptr, s_12}};
const int mm_ntitles = int(sizeof(mm_titles) / sizeof(mm_titles[0]));
