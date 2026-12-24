/* Kaneko, TAD, Seibu and Nichibutsu, 1985 to 1990 */
#include "emu.h"
#include "mm_internal.h"
#define D(n) extern const game_driver driver_##n;
D(snowbros) D(snowbrosa) D(snowbrosb) D(snowbrosc) D(snowbrosj) D(snowbrosd) D(wintbob) D(snowbroswb) D(toki) D(tokiu) D(tokip) D(tokia) D(tokiua) D(juju) D(tokib) D(jujub) D(jujuba) D(cabal) D(cabala) D(cabalukj) D(cabalbl) D(cabalbl2) D(cabalus) D(cabalus2) D(cabaluk) D(bloodbro) D(bloodbroj) D(bloodbroja) D(bloodbrou) D(bloodbrok) D(skysmash) D(terracre) D(terracreo) D(terracrea) D(terracren) D(amazon) D(amazont) D(amatelas) D(horekid) D(horekidb) D(horekidb2) D(boobhack) D(terraf) D(terrafu) D(terrafua) D(terrafj) D(terrafjb) D(terrafb) D(armedf) D(armedff) D(cclimbr2) D(cclimbr2a) D(kozure) D(legion) D(legionj) D(legionj2) D(legionjb) D(legionjb2)
const char *const mm_program = "picoToki";
static const game_driver *const s_0[] = {&driver_snowbros, &driver_snowbrosa, &driver_snowbrosb, &driver_snowbrosc, &driver_snowbrosj, &driver_snowbrosd, &driver_wintbob, &driver_snowbroswb, nullptr};
static const game_driver *const s_1[] = {&driver_toki, &driver_tokiu, &driver_tokip, &driver_tokia, &driver_tokiua, &driver_juju, &driver_tokib, &driver_jujub, &driver_jujuba, nullptr};
static const game_driver *const s_2[] = {&driver_cabal, &driver_cabala, &driver_cabalukj, &driver_cabalbl, &driver_cabalbl2, &driver_cabalus, &driver_cabalus2, &driver_cabaluk, nullptr};
static const game_driver *const s_3[] = {&driver_bloodbro, &driver_bloodbroj, &driver_bloodbroja, &driver_bloodbrou, &driver_bloodbrok, nullptr};
static const game_driver *const s_4[] = {&driver_skysmash, nullptr};
static const game_driver *const s_5[] = {&driver_terracre, &driver_terracreo, &driver_terracrea, &driver_terracren, nullptr};
static const game_driver *const s_6[] = {&driver_amazon, &driver_amazont, &driver_amatelas, nullptr};
static const game_driver *const s_7[] = {&driver_horekid, &driver_horekidb, &driver_horekidb2, &driver_boobhack, nullptr};
static const game_driver *const s_8[] = {&driver_terraf, &driver_terrafu, &driver_terrafua, &driver_terrafj, &driver_terrafjb, &driver_terrafb, nullptr};
static const game_driver *const s_9[] = {&driver_armedf, &driver_armedff, nullptr};
static const game_driver *const s_10[] = {&driver_cclimbr2, &driver_cclimbr2a, nullptr};
static const game_driver *const s_11[] = {&driver_kozure, nullptr};
static const game_driver *const s_12[] = {&driver_legion, &driver_legionj, &driver_legionj2, &driver_legionjb, &driver_legionjb2, nullptr};
const mm_title_t mm_titles[] = {
	{"Snow Bros.", "SNOWBROS", nullptr, s_0},
	{"Toki", "TOKI", nullptr, s_1},
	{"Cabal", "CABAL", nullptr, s_2},
	{"Blood Bros.", "BLOODBRO", nullptr, s_3},
	{"Sky Smasher", "SKYSMASH", nullptr, s_4},
	{"Terra Cresta", "TERRACRE", nullptr, s_5},
	{"Soldier Girl Amazon", "AMAZON", nullptr, s_6},
	{"Kid no Hore Hore Daisakusen", "HOREKID", nullptr, s_7},
	{"Terra Force", "TERRAF", nullptr, s_8},
	{"Armed F", "ARMEDF", nullptr, s_9},
	{"Crazy Climber 2", "CCLIMBR2", nullptr, s_10},
	{"Kozure Ookami", "KOZURE", nullptr, s_11},
	{"Legion", "LEGION", nullptr, s_12}};
const int mm_ntitles = int(sizeof(mm_titles) / sizeof(mm_titles[0]));
