/* Irem M72 and M75, 1987 to 1990. Made by tools/programs.py from tools/programs.txt */
#include "emu.h"
#include "mm_internal.h"
#define D(n) extern const game_driver driver_##n;
D(airduel) D(airduelm72) D(airdueljm72) D(airduelu) D(bchopper) D(mrheli) D(buccanrs) D(buccanrsa) D(buccanrsb) D(dbreed) D(dbreedm72) D(dbreedjm72) D(hharry) D(dkgensanm72) D(dkgensanm82) D(hharryu) D(dkgensan) D(hharryb) D(imgfight) D(imgfightj) D(kikcubic) D(kikcubicb) D(loht) D(lohtj) D(lohtb2) D(lohtb3) D(nspirit) D(nspiritj) D(rtype) D(rtypej) D(rtypejp) D(rtypeu) D(rtypeb) D(rtype2) D(rtype2j) D(rtype2jc) D(vigilant) D(vigilantg) D(vigilanto) D(vigilanta) D(vigilantb) D(vigilantc) D(vigilantd) D(vigilantbl) D(xmultipl) D(xmultiplm72)
const char *const mm_program = "picoIremM72";
static const game_driver *const s_0[] = {&driver_airduel, &driver_airduelm72, &driver_airdueljm72, &driver_airduelu, nullptr};
static const game_driver *const s_1[] = {&driver_bchopper, &driver_mrheli, nullptr};
static const game_driver *const s_2[] = {&driver_buccanrs, &driver_buccanrsa, &driver_buccanrsb, nullptr};
static const game_driver *const s_3[] = {&driver_dbreed, &driver_dbreedm72, &driver_dbreedjm72, nullptr};
static const game_driver *const s_4[] = {&driver_hharry, &driver_dkgensanm72, &driver_dkgensanm82, &driver_hharryu, &driver_dkgensan, &driver_hharryb, nullptr};
static const game_driver *const s_5[] = {&driver_imgfight, &driver_imgfightj, nullptr};
static const game_driver *const s_6[] = {&driver_kikcubic, &driver_kikcubicb, nullptr};
static const game_driver *const s_7[] = {&driver_loht, &driver_lohtj, &driver_lohtb2, &driver_lohtb3, nullptr};
static const game_driver *const s_8[] = {&driver_nspirit, &driver_nspiritj, nullptr};
static const game_driver *const s_9[] = {&driver_rtype, &driver_rtypej, &driver_rtypejp, &driver_rtypeu, &driver_rtypeb, nullptr};
static const game_driver *const s_10[] = {&driver_rtype2, &driver_rtype2j, &driver_rtype2jc, nullptr};
static const game_driver *const s_11[] = {&driver_vigilant, &driver_vigilantg, &driver_vigilanto, &driver_vigilanta, &driver_vigilantb, &driver_vigilantc, &driver_vigilantd, &driver_vigilantbl, nullptr};
static const game_driver *const s_12[] = {&driver_xmultipl, &driver_xmultiplm72, nullptr};
const mm_title_t mm_titles[] = {
	{"Air Duel", "AIRDUEL", nullptr, s_0},
	{"Battle Chopper", "BCHOPPER", nullptr, s_1},
	{"Buccaneers", "BUCCANRS", nullptr, s_2},
	{"Dragon Breed", "DBREED", nullptr, s_3},
	{"Hammerin' Harry", "HHARRY", nullptr, s_4},
	{"Image Fight", "IMGFIGHT", nullptr, s_5},
	{"Kickle Cubicle", "KIKCUBIC", nullptr, s_6},
	{"Legend of Hero Tonma", "LOHT", nullptr, s_7},
	{"Ninja Spirit", "NSPIRIT", nullptr, s_8},
	{"R-Type", "RTYPE", nullptr, s_9},
	{"R-Type II", "RTYPE2", nullptr, s_10},
	{"Vigilante", "VIGILANT", nullptr, s_11},
	{"X Multiply", "XMULTIPL", nullptr, s_12}};
const int mm_ntitles = int(sizeof(mm_titles) / sizeof(mm_titles[0]));
