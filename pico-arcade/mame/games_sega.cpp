/* Sega System 1 and System 2, 1983 to 1987 */
#include "emu.h"
#include "mm_internal.h"
#define D(n) extern const game_driver driver_##n;
D(wboy) D(wboyo) D(wboy3) D(wboy4) D(wboyu) D(wboy5) D(wboyub) D(wboyblt) D(wboy2) D(wboy2u) D(wboy6) D(wbdeluxe) D(wboysys2) D(wboysys2a)
D(wbmlb) D(wbmlbg) D(wbmlbge) D(wbml) D(wbmljo) D(wbmljb) D(wbmlvc) D(wbmlvcd) D(wbmld) D(wbmljod) D(wbmlh)
D(flicky) D(flickya) D(flickyb) D(flickys2) D(flickyo) D(flickys1) D(flickyup) D(flickyupa)
D(pitfall2) D(pitfall2a) D(pitfall2u)
D(seganinj) D(seganinju) D(seganinja) D(ninja) D(nprinceso) D(nprincesb) D(nprinces) D(nprincesu)
D(myhero) D(sscandal) D(myherobl) D(myherok)
D(teddybb) D(teddybbo) D(teddybboa) D(teddybbobl)
D(upndown) D(upndownu)
D(choplift) D(chopliftu) D(chopliftbl)
D(mrviking) D(mrvikingj)
D(regulus) D(reguluso) D(regulusu)
D(spatter) D(spattera) D(ssanchan)
D(4dwarrio)
D(hvymetal)
const char *const mm_program = "picoSegaSys1";
#define S(n, ...) static const game_driver *const s_##n[] = {__VA_ARGS__, nullptr};
S(wboy, &driver_wboy, &driver_wboyo, &driver_wboy3, &driver_wboy4, &driver_wboyu, &driver_wboy5, &driver_wboyub, &driver_wboyblt, &driver_wboy2, &driver_wboy2u, &driver_wboy6, &driver_wbdeluxe, &driver_wboysys2, &driver_wboysys2a)
S(wbml, &driver_wbmlb, &driver_wbmlbg, &driver_wbmlbge, &driver_wbml, &driver_wbmljo, &driver_wbmljb, &driver_wbmlvc, &driver_wbmlvcd, &driver_wbmld, &driver_wbmljod, &driver_wbmlh)
S(flicky, &driver_flicky, &driver_flickya, &driver_flickyb, &driver_flickys2, &driver_flickyo, &driver_flickys1, &driver_flickyup, &driver_flickyupa)
S(pitfall2, &driver_pitfall2, &driver_pitfall2a, &driver_pitfall2u)
S(seganinj, &driver_seganinj, &driver_seganinju, &driver_seganinja, &driver_ninja, &driver_nprinceso, &driver_nprincesb, &driver_nprinces, &driver_nprincesu)
S(myhero, &driver_myhero, &driver_sscandal, &driver_myherobl, &driver_myherok)
S(teddybb, &driver_teddybb, &driver_teddybbo, &driver_teddybboa, &driver_teddybbobl)
S(upndown, &driver_upndown, &driver_upndownu)
S(choplift, &driver_choplift, &driver_chopliftu, &driver_chopliftbl)
S(mrviking, &driver_mrviking, &driver_mrvikingj)
S(regulus, &driver_regulus, &driver_reguluso, &driver_regulusu)
S(spatter, &driver_spatter, &driver_spattera, &driver_ssanchan)
S(4dwarrio, &driver_4dwarrio)
S(hvymetal, &driver_hvymetal)
const mm_title_t mm_titles[] = {
	{"Wonder Boy", "WBOY", nullptr, s_wboy},
	{"Wonder Boy in Monster Land", "WBML", nullptr, s_wbml},
	{"Flicky", "FLICKY", nullptr, s_flicky},
	{"Pitfall II", "PITFALL2", nullptr, s_pitfall2},
	{"Sega Ninja", "SEGANINJ", nullptr, s_seganinj},
	{"My Hero", "MYHERO", nullptr, s_myhero},
	{"Teddy Boy Blues", "TEDDYBB", nullptr, s_teddybb},
	{"Up'n Down", "UPNDOWN", nullptr, s_upndown},
	{"Choplifter", "CHOPLIFT", nullptr, s_choplift},
	{"Mister Viking", "MRVIKING", nullptr, s_mrviking},
	{"Regulus", "REGULUS", nullptr, s_regulus},
	{"Spatter", "SPATTER", nullptr, s_spatter},
	{"4-D Warriors", "4DWARRIO", nullptr, s_4dwarrio},
	{"Heavy Metal", "HVYMETAL", nullptr, s_hvymetal}};
const int mm_ntitles = sizeof mm_titles / sizeof *mm_titles;
