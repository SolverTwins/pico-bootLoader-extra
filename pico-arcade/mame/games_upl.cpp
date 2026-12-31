/* UPL, 1983 to 1989. Made by tools/programs.py from tools/programs.txt */
#include "emu.h"
#include "mm_internal.h"
#define D(n) extern const game_driver driver_##n;
D(arkarea) D(robokid) D(robokidj) D(robokidj2) D(robokidj3) D(mnight) D(mnightj) D(ninjakd2) D(ninjakd2a) D(ninjakd2b) D(ninjakd2c) D(rdaction) D(jt104) D(ninjakun) D(nova2001) D(nova2001h) D(nova2001u) D(omegaf) D(omegafs) D(pkunwar) D(pkunwarj) D(pkunwarja) D(raiders5) D(raiders5t) D(raiders5ta) D(xxmissio)
const char *const mm_program = "picoUPL";
static const game_driver *const s_0[] = {&driver_arkarea, nullptr};
static const game_driver *const s_1[] = {&driver_robokid, &driver_robokidj, &driver_robokidj2, &driver_robokidj3, nullptr};
static const game_driver *const s_2[] = {&driver_mnight, &driver_mnightj, nullptr};
static const game_driver *const s_3[] = {&driver_ninjakd2, &driver_ninjakd2a, &driver_ninjakd2b, &driver_ninjakd2c, &driver_rdaction, &driver_jt104, nullptr};
static const game_driver *const s_4[] = {&driver_ninjakun, nullptr};
static const game_driver *const s_5[] = {&driver_nova2001, &driver_nova2001h, &driver_nova2001u, nullptr};
static const game_driver *const s_6[] = {&driver_omegaf, &driver_omegafs, nullptr};
static const game_driver *const s_7[] = {&driver_pkunwar, &driver_pkunwarj, &driver_pkunwarja, nullptr};
static const game_driver *const s_8[] = {&driver_raiders5, &driver_raiders5t, &driver_raiders5ta, nullptr};
static const game_driver *const s_9[] = {&driver_xxmissio, nullptr};
const mm_title_t mm_titles[] = {
	{"Ark Area", "ARKAREA", nullptr, s_0},
	{"Atomic Robo-Kid", "ROBOKID", nullptr, s_1},
	{"Mutant Night", "MNIGHT", nullptr, s_2},
	{"Ninja-Kid II", "NINJAKD2", nullptr, s_3},
	{"Ninjakun: Majou no Bouken", "NINJAKUN", nullptr, s_4},
	{"Nova 2001", "NOVA2001", nullptr, s_5},
	{"Omega Fighter", "OMEGAF", nullptr, s_6},
	{"Penguin-Kun Wars", "PKUNWAR", nullptr, s_7},
	{"Raiders5", "RAIDERS5", nullptr, s_8},
	{"XX Mission", "XXMISSIO", nullptr, s_9}};
const int mm_ntitles = int(sizeof(mm_titles) / sizeof(mm_titles[0]));
