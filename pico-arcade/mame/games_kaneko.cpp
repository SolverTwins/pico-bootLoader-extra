/* Kaneko, 1984 to 1993. Made by tools/programs.py from tools/programs.txt */
#include "emu.h"
#include "mm_internal.h"
#define D(n) extern const game_driver driver_##n;
D(airbustr) D(airbustrj) D(airbustrb) D(berlwall) D(berlwallt) D(berlwallk) D(blazeon) D(blazeonj) D(djboy) D(djboyu) D(djboyua) D(djboyj) D(djboyja) D(drtoppel) D(drtoppelu) D(drtoppelj) D(yamagchi) D(hvyunit) D(hvyunitj) D(hvyunitja) D(hvyunitjo) D(hvyunitu) D(kageki) D(kagekiu) D(kagekij) D(kagekih) D(ladymstr) D(ladymstr2) D(nunchaku) D(mgcrystl) D(mgcrystlo) D(mgcrystlj) D(m660) D(m660j) D(m660b) D(alphaxz) D(the26thz) D(pbillian) D(tsamurai) D(tsamurai2) D(tsamuraih) D(sandscrp) D(sandscrpa) D(sandscrpb) D(vsgongf) D(ringfgt) D(ringfgt2) D(hotsmash) D(wingforc)
const char *const mm_program = "picoKaneko";
static const game_driver *const s_0[] = {&driver_airbustr, &driver_airbustrj, &driver_airbustrb, nullptr};
static const game_driver *const s_1[] = {&driver_berlwall, &driver_berlwallt, &driver_berlwallk, nullptr};
static const game_driver *const s_2[] = {&driver_blazeon, &driver_blazeonj, nullptr};
static const game_driver *const s_3[] = {&driver_djboy, &driver_djboyu, &driver_djboyua, &driver_djboyj, &driver_djboyja, nullptr};
static const game_driver *const s_4[] = {&driver_drtoppel, &driver_drtoppelu, &driver_drtoppelj, nullptr};
static const game_driver *const s_5[] = {&driver_yamagchi, nullptr};
static const game_driver *const s_6[] = {&driver_hvyunit, &driver_hvyunitj, &driver_hvyunitja, &driver_hvyunitjo, &driver_hvyunitu, nullptr};
static const game_driver *const s_7[] = {&driver_kageki, &driver_kagekiu, &driver_kagekij, &driver_kagekih, nullptr};
static const game_driver *const s_8[] = {&driver_ladymstr, &driver_ladymstr2, &driver_nunchaku, nullptr};
static const game_driver *const s_9[] = {&driver_mgcrystl, &driver_mgcrystlo, &driver_mgcrystlj, nullptr};
static const game_driver *const s_10[] = {&driver_m660, &driver_m660j, &driver_m660b, &driver_alphaxz, &driver_the26thz, nullptr};
static const game_driver *const s_11[] = {&driver_pbillian, nullptr};
static const game_driver *const s_12[] = {&driver_tsamurai, &driver_tsamurai2, &driver_tsamuraih, nullptr};
static const game_driver *const s_13[] = {&driver_sandscrp, &driver_sandscrpa, &driver_sandscrpb, nullptr};
static const game_driver *const s_14[] = {&driver_vsgongf, &driver_ringfgt, &driver_ringfgt2, nullptr};
static const game_driver *const s_15[] = {&driver_hotsmash, nullptr};
static const game_driver *const s_16[] = {&driver_wingforc, nullptr};
const mm_title_t mm_titles[] = {
	{"Air Buster: Trouble Specialty Raid Unit", "AIRBUSTR", nullptr, s_0},
	{"The Berlin Wall", "BERLWALL", nullptr, s_1},
	{"Blaze On", "BLAZEON", nullptr, s_2},
	{"DJ Boy", "DJBOY", nullptr, s_3},
	{"Dr. Toppel's Adventure", "DRTOPPEL", nullptr, s_4},
	{"Go Go Mr. Yamaguchi", "YAMAGCHI", nullptr, s_5},
	{"Heavy Unit", "HVYUNIT", nullptr, s_6},
	{"Kageki", "KAGEKI", nullptr, s_7},
	{"Lady Master of Kung Fu", "LADYMSTR", nullptr, s_8},
	{"Magical Crystals", "MGCRYSTL", nullptr, s_9},
	{"Mission 660", "M660", nullptr, s_10},
	{"Prebillian", "PBILLIAN", nullptr, s_11},
	{"Samurai Nihon-Ichi", "TSAMURAI", nullptr, s_12},
	{"Sand Scorpion", "SANDSCRP", nullptr, s_13},
	{"VS Gong Fight", "VSGONGF", nullptr, s_14},
	{"Vs. Hot Smash", "HOTSMASH", nullptr, s_15},
	{"Wing Force", "WINGFORC", nullptr, s_16}};
const int mm_ntitles = int(sizeof(mm_titles) / sizeof(mm_titles[0]));
