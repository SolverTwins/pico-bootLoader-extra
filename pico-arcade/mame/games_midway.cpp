/* Williams and Bally Midway, 1980 to 1986. Made by tools/programs.py from tools/programs.txt */
#include "emu.h"
#include "mm_internal.h"
#define D(n) extern const game_driver driver_##n;
D(bubbles) D(bubblesr) D(bubblesp) D(defender) D(defenderg) D(defenderb) D(defenderw) D(defenderj) D(tornado1) D(zero) D(zero2) D(defenderom) D(defcmnd) D(defence) D(defenseb) D(startrkd) D(attackf) D(galwars2) D(domino) D(dominoa) D(journey) D(joust) D(joustr) D(jousty) D(kick) D(kickman) D(rampage) D(rampage2) D(robotron) D(robotronyo) D(robotronun) D(robotron87) D(robotron12) D(robotrontd) D(shollow) D(shollow2) D(sinistar) D(sinistarc) D(sinistar2) D(sinistarc2) D(sinistarp) D(splat) D(spyhunt) D(spyhuntp) D(stargate) D(tapper) D(tapperg) D(tappera) D(tapperb) D(sutapper) D(rbtapper) D(timber) D(tron) D(wacko)
const char *const mm_program = "picoMidway";
static const game_driver *const s_0[] = {&driver_bubbles, &driver_bubblesr, &driver_bubblesp, nullptr};
static const game_driver *const s_1[] = {&driver_defender, &driver_defenderg, &driver_defenderb, &driver_defenderw, &driver_defenderj, &driver_tornado1, &driver_zero, &driver_zero2, &driver_defenderom, &driver_defcmnd, &driver_defence, &driver_defenseb, &driver_startrkd, &driver_attackf, &driver_galwars2, nullptr};
static const game_driver *const s_2[] = {&driver_domino, &driver_dominoa, nullptr};
static const game_driver *const s_3[] = {&driver_journey, nullptr};
static const game_driver *const s_4[] = {&driver_joust, &driver_joustr, &driver_jousty, nullptr};
static const game_driver *const s_5[] = {&driver_kick, &driver_kickman, nullptr};
static const game_driver *const s_6[] = {&driver_rampage, &driver_rampage2, nullptr};
static const game_driver *const s_7[] = {&driver_robotron, &driver_robotronyo, &driver_robotronun, &driver_robotron87, &driver_robotron12, &driver_robotrontd, nullptr};
static const game_driver *const s_8[] = {&driver_shollow, &driver_shollow2, nullptr};
static const game_driver *const s_9[] = {&driver_sinistar, &driver_sinistarc, &driver_sinistar2, &driver_sinistarc2, &driver_sinistarp, nullptr};
static const game_driver *const s_10[] = {&driver_splat, nullptr};
static const game_driver *const s_11[] = {&driver_spyhunt, &driver_spyhuntp, nullptr};
static const game_driver *const s_12[] = {&driver_stargate, nullptr};
static const game_driver *const s_13[] = {&driver_tapper, &driver_tapperg, &driver_tappera, &driver_tapperb, &driver_sutapper, &driver_rbtapper, nullptr};
static const game_driver *const s_14[] = {&driver_timber, nullptr};
static const game_driver *const s_15[] = {&driver_tron, nullptr};
static const game_driver *const s_16[] = {&driver_wacko, nullptr};
const mm_title_t mm_titles[] = {
	{"Bubbles", "BUBBLES", nullptr, s_0},
	{"Defender", "DEFENDER", nullptr, s_1},
	{"Domino Man", "DOMINO", nullptr, s_2},
	{"Journey", "JOURNEY", nullptr, s_3},
	{"Joust", "JOUST", nullptr, s_4},
	{"Kick", "KICK", nullptr, s_5},
	{"Rampage", "RAMPAGE", nullptr, s_6},
	{"Robotron 2084", "ROBOTRON", nullptr, s_7},
	{"Satan's Hollow", "SHOLLOW", nullptr, s_8},
	{"Sinistar", "SINISTAR", nullptr, s_9},
	{"Splat!", "SPLAT", nullptr, s_10},
	{"Spy Hunter", "SPYHUNT", nullptr, s_11},
	{"Stargate", "STARGATE", nullptr, s_12},
	{"Tapper", "TAPPER", nullptr, s_13},
	{"Timber", "TIMBER", nullptr, s_14},
	{"Tron", "TRON", nullptr, s_15},
	{"Wacko", "WACKO", nullptr, s_16}};
const int mm_ntitles = int(sizeof(mm_titles) / sizeof(mm_titles[0]));
