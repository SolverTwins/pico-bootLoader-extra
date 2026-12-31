/* Namco, 1982 to 1986: Super Pac-Man and Mappy boards. Made by tools/programs.py from tools/programs.txt */
#include "emu.h"
#include "mm_internal.h"
#define D(n) extern const game_driver driver_##n;
D(digdug2) D(digdug2o) D(grobda) D(grobda2) D(grobda3) D(liblrabl) D(motos) D(pacnpal) D(pacnpal2) D(pacnchmp) D(phozon) D(phozons) D(superpac) D(superpacm) D(toypop)
const char *const mm_program = "picoNamco83";
static const game_driver *const s_0[] = {&driver_digdug2, &driver_digdug2o, nullptr};
static const game_driver *const s_1[] = {&driver_grobda, &driver_grobda2, &driver_grobda3, nullptr};
static const game_driver *const s_2[] = {&driver_liblrabl, nullptr};
static const game_driver *const s_3[] = {&driver_motos, nullptr};
static const game_driver *const s_4[] = {&driver_pacnpal, &driver_pacnpal2, &driver_pacnchmp, nullptr};
static const game_driver *const s_5[] = {&driver_phozon, &driver_phozons, nullptr};
static const game_driver *const s_6[] = {&driver_superpac, &driver_superpacm, nullptr};
static const game_driver *const s_7[] = {&driver_toypop, nullptr};
const mm_title_t mm_titles[] = {
	{"Dig Dug II", "DIGDUG2", nullptr, s_0},
	{"Grobda", "GROBDA", nullptr, s_1},
	{"Libble Rabble", "LIBLRABL", nullptr, s_2},
	{"Motos", "MOTOS", nullptr, s_3},
	{"Pac & Pal", "PACNPAL", nullptr, s_4},
	{"Phozon", "PHOZON", nullptr, s_5},
	{"Super Pac-Man", "SUPERPAC", nullptr, s_6},
	{"Toypop", "TOYPOP", nullptr, s_7}};
const int mm_ntitles = int(sizeof(mm_titles) / sizeof(mm_titles[0]));
