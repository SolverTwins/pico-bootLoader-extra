/* Seta, Allumer and Athena, 1987 to 1992. Made by tools/programs.py from tools/programs.txt */
#include "emu.h"
#include "mm_internal.h"
#define D(n) extern const game_driver driver_##n;
D(arbalest) D(downtown) D(downtown2) D(downtownj) D(downtownp) D(drgnunit) D(metafox) D(rezon) D(rezono) D(stg) D(thunderl) D(thunderla) D(thunderlbl) D(thunderlbl2) D(tndrcade) D(tndrcadej) D(twineagl) D(wits)
const char *const mm_program = "picoSeta";
static const game_driver *const s_0[] = {&driver_arbalest, nullptr};
static const game_driver *const s_1[] = {&driver_downtown, &driver_downtown2, &driver_downtownj, &driver_downtownp, nullptr};
static const game_driver *const s_2[] = {&driver_drgnunit, nullptr};
static const game_driver *const s_3[] = {&driver_metafox, nullptr};
static const game_driver *const s_4[] = {&driver_rezon, &driver_rezono, nullptr};
static const game_driver *const s_5[] = {&driver_stg, nullptr};
static const game_driver *const s_6[] = {&driver_thunderl, &driver_thunderla, &driver_thunderlbl, &driver_thunderlbl2, nullptr};
static const game_driver *const s_7[] = {&driver_tndrcade, &driver_tndrcadej, nullptr};
static const game_driver *const s_8[] = {&driver_twineagl, nullptr};
static const game_driver *const s_9[] = {&driver_wits, nullptr};
const mm_title_t mm_titles[] = {
	{"Arbalester", "ARBALEST", nullptr, s_0},
	{"DownTown / Mokugeki", "DOWNTOWN", nullptr, s_1},
	{"Dragon Unit / Castle of Dragon", "DRGNUNIT", nullptr, s_2},
	{"Meta Fox", "METAFOX", nullptr, s_3},
	{"Rezon", "REZON", nullptr, s_4},
	{"Strike Gunner S.T.G", "STG", nullptr, s_5},
	{"Thunder & Lightning", "THUNDERL", nullptr, s_6},
	{"Thundercade / Twin Formation", "TNDRCADE", nullptr, s_7},
	{"Twin Eagle - Revenge Joe's Brother", "TWINEAGL", nullptr, s_8},
	{"Wit's", "WITS", nullptr, s_9}};
const int mm_ntitles = int(sizeof(mm_titles) / sizeof(mm_titles[0]));
