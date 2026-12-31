/* Namco System 86 and its forerunners, 1984 to 1987. Made by tools/programs.py from tools/programs.txt */
#include "emu.h"
#include "mm_internal.h"
#define D(n) extern const game_driver driver_##n;
D(baraduke) D(aliensec) D(drgnbstr) D(genpeitd) D(hopmappy) D(metrocrs) D(metrocrsa) D(pacland) D(paclandm) D(paclandm2) D(paclandj) D(paclandjo) D(paclandjo2) D(roishtar) D(rthunder) D(rthunder2) D(rthunder1) D(rthunder0) D(rthundera) D(skykid) D(skykido) D(skykidd) D(skykids) D(skykiddx) D(skykiddxo) D(wndrmomo)
const char *const mm_program = "picoNamco86";
static const game_driver *const s_0[] = {&driver_baraduke, &driver_aliensec, nullptr};
static const game_driver *const s_1[] = {&driver_drgnbstr, nullptr};
static const game_driver *const s_2[] = {&driver_genpeitd, nullptr};
static const game_driver *const s_3[] = {&driver_hopmappy, nullptr};
static const game_driver *const s_4[] = {&driver_metrocrs, &driver_metrocrsa, nullptr};
static const game_driver *const s_5[] = {&driver_pacland, &driver_paclandm, &driver_paclandm2, &driver_paclandj, &driver_paclandjo, &driver_paclandjo2, nullptr};
static const game_driver *const s_6[] = {&driver_roishtar, nullptr};
static const game_driver *const s_7[] = {&driver_rthunder, &driver_rthunder2, &driver_rthunder1, &driver_rthunder0, &driver_rthundera, nullptr};
static const game_driver *const s_8[] = {&driver_skykid, &driver_skykido, &driver_skykidd, &driver_skykids, nullptr};
static const game_driver *const s_9[] = {&driver_skykiddx, &driver_skykiddxo, nullptr};
static const game_driver *const s_10[] = {&driver_wndrmomo, nullptr};
const mm_title_t mm_titles[] = {
	{"Baraduke", "BARADUKE", nullptr, s_0},
	{"Dragon Buster", "DRGNBSTR", nullptr, s_1},
	{"Genpei ToumaDen", "GENPEI", nullptr, s_2},
	{"Hopping Mappy", "HOPMAPPY", nullptr, s_3},
	{"Metro-Cross", "METROCRS", nullptr, s_4},
	{"Pac-Land", "PACLAND", nullptr, s_5},
	{"The Return of Ishtar", "ISHTAR", nullptr, s_6},
	{"Rolling Thunder", "RTHUNDER", nullptr, s_7},
	{"Sky Kid", "SKYKID", nullptr, s_8},
	{"Sky Kid Deluxe", "SKYKIDDX", nullptr, s_9},
	{"Wonder Momo", "WNDRMOMO", nullptr, s_10}};
const int mm_ntitles = int(sizeof(mm_titles) / sizeof(mm_titles[0]));
