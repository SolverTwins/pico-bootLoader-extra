/* Williams and Midway, 1980 to 1984 */
#include "emu.h"
#include "mm_internal.h"
#define D(n) extern const game_driver driver_##n;
D(defender) D(defenderg) D(defenderb) D(defenderw) D(defenderj) D(tornado1) D(zero) D(zero2) D(defenderom) D(defcmnd) D(defence) D(defenseb) D(startrkd) D(attackf) D(galwars2) D(stargate) D(joust) D(joustr) D(jousty) D(robotron) D(robotronyo) D(robotronun) D(robotron87) D(robotron12) D(robotrontd) D(sinistar) D(sinistarc) D(sinistar2) D(sinistarc2) D(sinistarp) D(bubbles) D(bubblesr) D(bubblesp) D(splat) D(tapper) D(tapperg) D(tappera) D(tapperb) D(sutapper) D(rbtapper) D(tron) D(shollow) D(shollow2) D(spyhunt) D(spyhuntp) D(domino) D(dominoa) D(timber) D(journey) D(kick) D(kickman) D(wacko)
const char *const mm_program = "picoMidway";
static const game_driver *const s_0[] = {&driver_defender, &driver_defenderg, &driver_defenderb, &driver_defenderw, &driver_defenderj, &driver_tornado1, &driver_zero, &driver_zero2, &driver_defenderom, &driver_defcmnd, &driver_defence, &driver_defenseb, &driver_startrkd, &driver_attackf, &driver_galwars2, nullptr};
static const game_driver *const s_1[] = {&driver_stargate, nullptr};
static const game_driver *const s_2[] = {&driver_joust, &driver_joustr, &driver_jousty, nullptr};
static const game_driver *const s_3[] = {&driver_robotron, &driver_robotronyo, &driver_robotronun, &driver_robotron87, &driver_robotron12, &driver_robotrontd, nullptr};
static const game_driver *const s_4[] = {&driver_sinistar, &driver_sinistarc, &driver_sinistar2, &driver_sinistarc2, &driver_sinistarp, nullptr};
static const game_driver *const s_5[] = {&driver_bubbles, &driver_bubblesr, &driver_bubblesp, nullptr};
static const game_driver *const s_6[] = {&driver_splat, nullptr};
static const game_driver *const s_7[] = {&driver_tapper, &driver_tapperg, &driver_tappera, &driver_tapperb, &driver_sutapper, &driver_rbtapper, nullptr};
static const game_driver *const s_8[] = {&driver_tron, nullptr};
static const game_driver *const s_9[] = {&driver_shollow, &driver_shollow2, nullptr};
static const game_driver *const s_10[] = {&driver_spyhunt, &driver_spyhuntp, nullptr};
static const game_driver *const s_11[] = {&driver_domino, &driver_dominoa, nullptr};
static const game_driver *const s_12[] = {&driver_timber, nullptr};
static const game_driver *const s_13[] = {&driver_journey, nullptr};
static const game_driver *const s_14[] = {&driver_kick, &driver_kickman, nullptr};
static const game_driver *const s_15[] = {&driver_wacko, nullptr};
const mm_title_t mm_titles[] = {
	{"Defender", "DEFENDER", nullptr, s_0},
	{"Stargate", "STARGATE", nullptr, s_1},
	{"Joust", "JOUST", nullptr, s_2},
	{"Robotron 2084", "ROBOTRON", nullptr, s_3},
	{"Sinistar", "SINISTAR", nullptr, s_4},
	{"Bubbles", "BUBBLES", nullptr, s_5},
	{"Splat!", "SPLAT", nullptr, s_6},
	{"Tapper", "TAPPER", nullptr, s_7},
	{"Tron", "TRON", nullptr, s_8},
	{"Satan's Hollow", "SHOLLOW", nullptr, s_9},
	{"Spy Hunter", "SPYHUNT", nullptr, s_10},
	{"Domino Man", "DOMINO", nullptr, s_11},
	{"Timber", "TIMBER", nullptr, s_12},
	{"Journey", "JOURNEY", nullptr, s_13},
	{"Kick", "KICK", nullptr, s_14},
	{"Wacko", "WACKO", nullptr, s_15}};
const int mm_ntitles = int(sizeof(mm_titles) / sizeof(mm_titles[0]));
