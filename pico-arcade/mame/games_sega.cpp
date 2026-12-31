/* Sega System 1 and 2 and others, 1982 to 1986. Made by tools/programs.py from tools/programs.txt */
#include "emu.h"
#include "mm_internal.h"
#define D(n) extern const game_driver driver_##n;
D(4dwarrio) D(calorie) D(calorieb) D(choplift) D(chopliftu) D(chopliftbl) D(flicky) D(flickya) D(flickyb) D(flickys2) D(flickyo) D(flickys1) D(flickyup) D(flickyupa) D(gigas) D(gigasb) D(oigas) D(gigasm2) D(gigasm2b) D(hvymetal) D(mrviking) D(mrvikingj) D(myhero) D(sscandal) D(myherobl) D(myherok) D(pitfall2) D(pitfall2a) D(pitfall2u) D(regulus) D(reguluso) D(regulusu) D(seganinj) D(seganinju) D(seganinja) D(ninja) D(nprinceso) D(nprincesb) D(nprinces) D(nprincesu) D(spatter) D(spattera) D(ssanchan) D(suprloco) D(suprlocoo) D(teddybb) D(teddybbo) D(teddybboa) D(teddybbobl) D(upndown) D(upndownu) D(wboy) D(wboyo) D(wboy3) D(wboy4) D(wboyu) D(wboy5) D(wboyub) D(wboyblt) D(wboy2) D(wboy2u) D(wboy6) D(wbdeluxe) D(wboysys2) D(wboysys2a) D(wbmlb) D(wbmlbg) D(wbmlbge) D(wbml) D(wbmljo) D(wbmljb) D(wbmlvc) D(wbmlvcd) D(wbmld) D(wbmljod) D(wbmlh)
const char *const mm_program = "picoSegaSys1";
static const game_driver *const s_0[] = {&driver_4dwarrio, nullptr};
static const game_driver *const s_1[] = {&driver_calorie, &driver_calorieb, nullptr};
static const game_driver *const s_2[] = {&driver_choplift, &driver_chopliftu, &driver_chopliftbl, nullptr};
static const game_driver *const s_3[] = {&driver_flicky, &driver_flickya, &driver_flickyb, &driver_flickys2, &driver_flickyo, &driver_flickys1, &driver_flickyup, &driver_flickyupa, nullptr};
static const game_driver *const s_4[] = {&driver_gigas, &driver_gigasb, &driver_oigas, nullptr};
static const game_driver *const s_5[] = {&driver_gigasm2, &driver_gigasm2b, nullptr};
static const game_driver *const s_6[] = {&driver_hvymetal, nullptr};
static const game_driver *const s_7[] = {&driver_mrviking, &driver_mrvikingj, nullptr};
static const game_driver *const s_8[] = {&driver_myhero, &driver_sscandal, &driver_myherobl, &driver_myherok, nullptr};
static const game_driver *const s_9[] = {&driver_pitfall2, &driver_pitfall2a, &driver_pitfall2u, nullptr};
static const game_driver *const s_10[] = {&driver_regulus, &driver_reguluso, &driver_regulusu, nullptr};
static const game_driver *const s_11[] = {&driver_seganinj, &driver_seganinju, &driver_seganinja, &driver_ninja, &driver_nprinceso, &driver_nprincesb, &driver_nprinces, &driver_nprincesu, nullptr};
static const game_driver *const s_12[] = {&driver_spatter, &driver_spattera, &driver_ssanchan, nullptr};
static const game_driver *const s_13[] = {&driver_suprloco, &driver_suprlocoo, nullptr};
static const game_driver *const s_14[] = {&driver_teddybb, &driver_teddybbo, &driver_teddybboa, &driver_teddybbobl, nullptr};
static const game_driver *const s_15[] = {&driver_upndown, &driver_upndownu, nullptr};
static const game_driver *const s_16[] = {&driver_wboy, &driver_wboyo, &driver_wboy3, &driver_wboy4, &driver_wboyu, &driver_wboy5, &driver_wboyub, &driver_wboyblt, &driver_wboy2, &driver_wboy2u, &driver_wboy6, &driver_wbdeluxe, &driver_wboysys2, &driver_wboysys2a, nullptr};
static const game_driver *const s_17[] = {&driver_wbmlb, &driver_wbmlbg, &driver_wbmlbge, &driver_wbml, &driver_wbmljo, &driver_wbmljb, &driver_wbmlvc, &driver_wbmlvcd, &driver_wbmld, &driver_wbmljod, &driver_wbmlh, nullptr};
const mm_title_t mm_titles[] = {
	{"4-D Warriors", "4DWARRIO", nullptr, s_0},
	{"Calorie Kun vs Moguranian", "CALORIE", nullptr, s_1},
	{"Choplifter", "CHOPLIFT", nullptr, s_2},
	{"Flicky", "FLICKY", nullptr, s_3},
	{"Gigas", "GIGAS", nullptr, s_4},
	{"Gigas Mark II", "GIGASM2", nullptr, s_5},
	{"Heavy Metal", "HVYMETAL", nullptr, s_6},
	{"Mister Viking", "MRVIKING", nullptr, s_7},
	{"My Hero", "MYHERO", nullptr, s_8},
	{"Pitfall II", "PITFALL2", nullptr, s_9},
	{"Regulus", "REGULUS", nullptr, s_10},
	{"Sega Ninja", "SEGANINJ", nullptr, s_11},
	{"Spatter", "SPATTER", nullptr, s_12},
	{"Super Locomotive", "SUPRLOCO", nullptr, s_13},
	{"Teddy Boy Blues", "TEDDYBB", nullptr, s_14},
	{"Up'n Down", "UPNDOWN", nullptr, s_15},
	{"Wonder Boy", "WBOY", nullptr, s_16},
	{"Wonder Boy in Monster Land", "WBML", nullptr, s_17}};
const int mm_ntitles = int(sizeof(mm_titles) / sizeof(mm_titles[0]));
