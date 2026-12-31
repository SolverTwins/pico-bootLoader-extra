/* Jaleco Mega System 1, 1988 to 1993. Made by tools/programs.py from tools/programs.txt */
#include "emu.h"
#include "mm_internal.h"
#define D(n) extern const game_driver driver_##n;
D(64street) D(64streetj) D(64streetja) D(astyanax) D(astyanaxa) D(lordofk) D(lordofkb) D(lordofkbp) D(avspirit) D(phantasm) D(monkelf) D(bigstrik) D(chimerab) D(chimeraba) D(cybattlr) D(edf) D(edfp) D(edfa) D(edfu) D(edfbl) D(hachoo) D(hachooa) D(hachooj) D(jitsupro) D(kickoff) D(kickoffb) D(lomakai) D(makaiden) D(kazan) D(iganinju) D(iganinjub) D(p47) D(p47j) D(p47je) D(p47b) D(peekaboo) D(peekaboou) D(plusalph) D(rodland) D(rodlanda) D(rodlandj) D(rittam) D(rodlandjb) D(rodlandjb2) D(stdragon) D(stdragona) D(stdragonb) D(soldam) D(soldamj)
const char *const mm_program = "picoMegaSys1";
static const game_driver *const s_0[] = {&driver_64street, &driver_64streetj, &driver_64streetja, nullptr};
static const game_driver *const s_1[] = {&driver_astyanax, &driver_astyanaxa, &driver_lordofk, &driver_lordofkb, &driver_lordofkbp, nullptr};
static const game_driver *const s_2[] = {&driver_avspirit, &driver_phantasm, &driver_monkelf, nullptr};
static const game_driver *const s_3[] = {&driver_bigstrik, nullptr};
static const game_driver *const s_4[] = {&driver_chimerab, &driver_chimeraba, nullptr};
static const game_driver *const s_5[] = {&driver_cybattlr, nullptr};
static const game_driver *const s_6[] = {&driver_edf, &driver_edfp, &driver_edfa, &driver_edfu, &driver_edfbl, nullptr};
static const game_driver *const s_7[] = {&driver_hachoo, &driver_hachooa, &driver_hachooj, nullptr};
static const game_driver *const s_8[] = {&driver_jitsupro, nullptr};
static const game_driver *const s_9[] = {&driver_kickoff, &driver_kickoffb, nullptr};
static const game_driver *const s_10[] = {&driver_lomakai, &driver_makaiden, nullptr};
static const game_driver *const s_11[] = {&driver_kazan, &driver_iganinju, &driver_iganinjub, nullptr};
static const game_driver *const s_12[] = {&driver_p47, &driver_p47j, &driver_p47je, &driver_p47b, nullptr};
static const game_driver *const s_13[] = {&driver_peekaboo, &driver_peekaboou, nullptr};
static const game_driver *const s_14[] = {&driver_plusalph, nullptr};
static const game_driver *const s_15[] = {&driver_rodland, &driver_rodlanda, &driver_rodlandj, &driver_rittam, &driver_rodlandjb, &driver_rodlandjb2, nullptr};
static const game_driver *const s_16[] = {&driver_stdragon, &driver_stdragona, &driver_stdragonb, nullptr};
static const game_driver *const s_17[] = {&driver_soldam, &driver_soldamj, nullptr};
const mm_title_t mm_titles[] = {
	{"64th. Street - A Detective Story", "64STREET", nullptr, s_0},
	{"The Astyanax", "ASTYANAX", nullptr, s_1},
	{"Avenging Spirit", "AVSPIRIT", nullptr, s_2},
	{"Big Striker", "BIGSTRIK", nullptr, s_3},
	{"Chimera Beast", "CHIMERAB", nullptr, s_4},
	{"Cybattler", "CYBATTLR", nullptr, s_5},
	{"E.D.F. : Earth Defense Force", "EDF", nullptr, s_6},
	{"Hachoo!", "HACHOO", nullptr, s_7},
	{"Jitsuryoku!! Pro Yakyuu", "JITSUPRO", nullptr, s_8},
	{"Kick Off - Jaleco Cup", "KICKOFF", nullptr, s_9},
	{"Legend of Makai", "LOMAKAI", nullptr, s_10},
	{"Ninja Kazan", "KAZAN", nullptr, s_11},
	{"P-47 - The Phantom Fighter", "P47", nullptr, s_12},
	{"Peek-a-Boo!", "PEEKABOO", nullptr, s_13},
	{"Plus Alpha", "PLUSALPH", nullptr, s_14},
	{"Rod-Land", "RODLAND", nullptr, s_15},
	{"Saint Dragon", "STDRAGON", nullptr, s_16},
	{"Soldam", "SOLDAM", nullptr, s_17}};
const int mm_ntitles = int(sizeof(mm_titles) / sizeof(mm_titles[0]));
