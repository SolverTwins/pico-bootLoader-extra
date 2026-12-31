/* Sega System 16. Made by tools/programs.py from tools/programs.txt */
#include "emu.h"
#include "mm_internal.h"
#define D(n) extern const game_driver driver_##n;
D(afightera) D(alexkidd) D(aliensyn) D(bayrouted) D(bayroutejd) D(bayroute1) D(bodyslam) D(bulletd) D(cottond) D(cottonud) D(cottonjd) D(cottonjad) D(eswatd) D(eswatud) D(eswatjd) D(eswatj1d) D(fantzone) D(fantzone1) D(fantzoneta) D(fantzn2x) D(fantzn2xp) D(fpointd) D(fpoint1d) D(mvpd) D(mvpjd) D(passshtd) D(passshtad) D(passshtjd) D(quartet) D(quarteta) D(quartet2) D(quartet2a) D(riotcity) D(ryukyud) D(shinobi6) D(shinobi5) D(shinobi2d) D(shinobi) D(shinobi1d) D(sonicbomd) D(tetrisd) D(tetris3d) D(tetris2d) D(tetris1d) D(timescan) D(toryumon) D(tturf) D(tturfu) D(ultracin) D(wrestwar) D(wrestwar2d) D(wrestwar1d)
const char *const mm_program = "picoSega16";
static const game_driver *const s_0[] = {&driver_afightera, nullptr};
static const game_driver *const s_1[] = {&driver_alexkidd, nullptr};
static const game_driver *const s_2[] = {&driver_aliensyn, nullptr};
static const game_driver *const s_3[] = {&driver_bayrouted, &driver_bayroutejd, &driver_bayroute1, nullptr};
static const game_driver *const s_4[] = {&driver_bodyslam, nullptr};
static const game_driver *const s_5[] = {&driver_bulletd, nullptr};
static const game_driver *const s_6[] = {&driver_cottond, &driver_cottonud, &driver_cottonjd, &driver_cottonjad, nullptr};
static const game_driver *const s_7[] = {&driver_eswatd, &driver_eswatud, &driver_eswatjd, &driver_eswatj1d, nullptr};
static const game_driver *const s_8[] = {&driver_fantzone, &driver_fantzone1, &driver_fantzoneta, nullptr};
static const game_driver *const s_9[] = {&driver_fantzoneta, nullptr};
static const game_driver *const s_10[] = {&driver_fantzn2x, &driver_fantzn2xp, nullptr};
static const game_driver *const s_11[] = {&driver_fpointd, &driver_fpoint1d, nullptr};
static const game_driver *const s_12[] = {&driver_mvpd, &driver_mvpjd, nullptr};
static const game_driver *const s_13[] = {&driver_passshtd, &driver_passshtad, &driver_passshtjd, nullptr};
static const game_driver *const s_14[] = {&driver_quartet, &driver_quarteta, &driver_quartet2, &driver_quartet2a, nullptr};
static const game_driver *const s_15[] = {&driver_riotcity, nullptr};
static const game_driver *const s_16[] = {&driver_ryukyud, nullptr};
static const game_driver *const s_17[] = {&driver_shinobi6, &driver_shinobi5, &driver_shinobi2d, &driver_shinobi, &driver_shinobi1d, nullptr};
static const game_driver *const s_18[] = {&driver_sonicbomd, nullptr};
static const game_driver *const s_19[] = {&driver_tetrisd, &driver_tetris3d, &driver_tetris2d, &driver_tetris1d, nullptr};
static const game_driver *const s_20[] = {&driver_timescan, nullptr};
static const game_driver *const s_21[] = {&driver_toryumon, nullptr};
static const game_driver *const s_22[] = {&driver_tturf, &driver_tturfu, nullptr};
static const game_driver *const s_23[] = {&driver_ultracin, nullptr};
static const game_driver *const s_24[] = {&driver_wrestwar, &driver_wrestwar2d, &driver_wrestwar1d, nullptr};
const mm_title_t mm_titles[] = {
	{"Action Fighter", "AFIGHTER", nullptr, s_0},
	{"Alex Kidd: The Lost Stars", "ALEXKIDD", nullptr, s_1},
	{"Alien Syndrome", "ALIENSYN", nullptr, s_2},
	{"Bay Route", "BAYROUTE", nullptr, s_3},
	{"Body Slam", "BODYSLAM", nullptr, s_4},
	{"Bullet", "BULLET", nullptr, s_5},
	{"Cotton", "COTTON", nullptr, s_6},
	{"E-Swat", "ESWAT", nullptr, s_7},
	{"Fantasy Zone", "FANTZONE", nullptr, s_8},
	{"Fantasy Zone (Time Attack)", "FANTZTA", nullptr, s_9},
	{"Fantasy Zone II", "FANTZN2X", nullptr, s_10},
	{"Flash Point", "FPOINT", nullptr, s_11},
	{"MVP", "MVP", nullptr, s_12},
	{"Passing Shot", "PASSSHT", nullptr, s_13},
	{"Quartet", "QUARTET", nullptr, s_14},
	{"Riot City", "RIOTCITY", nullptr, s_15},
	{"RyuKyu", "RYUKYU", nullptr, s_16},
	{"Shinobi", "SHINOBI", nullptr, s_17},
	{"Sonic Boom", "SONICBOM", nullptr, s_18},
	{"Tetris (Sega)", "SEGATET", nullptr, s_19},
	{"Time Scanner", "TIMESCAN", nullptr, s_20},
	{"Toryumon", "TORYUMON", nullptr, s_21},
	{"Tough Turf", "TTURF", nullptr, s_22},
	{"Waku Waku Ultraman Racing", "ULTRACIN", nullptr, s_23},
	{"Wrestle War", "WRESTWAR", nullptr, s_24}};
const int mm_ntitles = int(sizeof(mm_titles) / sizeof(mm_titles[0]));
