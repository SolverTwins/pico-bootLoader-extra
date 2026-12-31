/* Atari, the 6502 boards, 1980 to 1988. Made by tools/programs.py from tools/programs.txt */
#include "emu.h"
#include "mm_internal.h"
#define D(n) extern const game_driver driver_##n;
D(centiped) D(centiped3) D(centiped2) D(centiped1) D(centipedj) D(centipdb) D(centipdb2) D(centipdd) D(caterplr) D(millpac) D(magworm) D(ccastles) D(ccastlesg) D(ccastlesp) D(ccastlesf) D(ccastles3) D(ccastles2) D(ccastles1) D(ccastlesj) D(milliped) D(millipdd) D(missile) D(missile2) D(missile1) D(suprmatk) D(suprmatkd) D(missilea) D(x80wc) D(atetris) D(atetrisa) D(atetrisb) D(atetrisb2) D(atetrisb4) D(atetb3482) D(atetrisbp) D(atetrisc) D(atetrisc2) D(warlords)
const char *const mm_program = "picoAtari8";
static const game_driver *const s_0[] = {&driver_centiped, &driver_centiped3, &driver_centiped2, &driver_centiped1, &driver_centipedj, &driver_centipdb, &driver_centipdb2, &driver_centipdd, &driver_caterplr, &driver_millpac, &driver_magworm, nullptr};
static const game_driver *const s_1[] = {&driver_ccastles, &driver_ccastlesg, &driver_ccastlesp, &driver_ccastlesf, &driver_ccastles3, &driver_ccastles2, &driver_ccastles1, &driver_ccastlesj, nullptr};
static const game_driver *const s_2[] = {&driver_milliped, &driver_millipdd, nullptr};
static const game_driver *const s_3[] = {&driver_missile, &driver_missile2, &driver_missile1, &driver_suprmatk, &driver_suprmatkd, &driver_missilea, &driver_x80wc, nullptr};
static const game_driver *const s_4[] = {&driver_atetris, &driver_atetrisa, &driver_atetrisb, &driver_atetrisb2, &driver_atetrisb4, &driver_atetb3482, &driver_atetrisbp, &driver_atetrisc, &driver_atetrisc2, nullptr};
static const game_driver *const s_5[] = {&driver_warlords, nullptr};
const mm_title_t mm_titles[] = {
	{"Centipede", "CENTIPED", nullptr, s_0},
	{"Crystal Castles", "CCASTLES", nullptr, s_1},
	{"Millipede", "MILLIPED", nullptr, s_2},
	{"Missile Command", "MISSILE", nullptr, s_3},
	{"Tetris", "ATETRIS", nullptr, s_4},
	{"Warlords", "WARLORDS", nullptr, s_5}};
const int mm_ntitles = int(sizeof(mm_titles) / sizeof(mm_titles[0]));
