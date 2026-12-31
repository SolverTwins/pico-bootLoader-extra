/* Nintendo, 1981 to 1985. Made by tools/programs.py from tools/programs.txt */
#include "emu.h"
#include "mm_internal.h"
#define D(n) extern const game_driver driver_##n;
D(armwrest) D(mario) D(mariof) D(marioe) D(marioj) D(popeye) D(popeyeu) D(popeyef) D(popeyebl) D(popeyeb2) D(popeyeb3) D(popeyej) D(popeyejo) D(popeyehs) D(punchout) D(punchouta) D(punchoutj) D(punchita) D(skyskipr) D(spnchout) D(spnchouta) D(spnchoutj)
const char *const mm_program = "picoNintendo";
static const game_driver *const s_0[] = {&driver_armwrest, nullptr};
static const game_driver *const s_1[] = {&driver_mario, &driver_mariof, &driver_marioe, &driver_marioj, nullptr};
static const game_driver *const s_2[] = {&driver_popeye, &driver_popeyeu, &driver_popeyef, &driver_popeyebl, &driver_popeyeb2, &driver_popeyeb3, &driver_popeyej, &driver_popeyejo, &driver_popeyehs, nullptr};
static const game_driver *const s_3[] = {&driver_punchout, &driver_punchouta, &driver_punchoutj, &driver_punchita, nullptr};
static const game_driver *const s_4[] = {&driver_skyskipr, nullptr};
static const game_driver *const s_5[] = {&driver_spnchout, &driver_spnchouta, &driver_spnchoutj, nullptr};
const mm_title_t mm_titles[] = {
	{"Arm Wrestling", "ARMWREST", nullptr, s_0},
	{"Mario Bros.", "MARIO", nullptr, s_1},
	{"Popeye", "POPEYE", nullptr, s_2},
	{"Punch-Out!!", "PUNCHOUT", nullptr, s_3},
	{"Sky Skipper", "SKYSKIPR", nullptr, s_4},
	{"Super Punch-Out!!", "SPNCHOUT", nullptr, s_5}};
const int mm_ntitles = int(sizeof(mm_titles) / sizeof(mm_titles[0]));
