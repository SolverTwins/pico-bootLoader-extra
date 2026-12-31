/* Taito, 1984 to 1987. Made by tools/programs.py from tools/programs.txt */
#include "emu.h"
#include "mm_internal.h"
#define D(n) extern const game_driver driver_##n;
D(buggychl) D(buggychlt) D(cyclshtg) D(bronx) D(exzisus) D(exzisusa) D(exzisust) D(fieldday) D(undoukai) D(40love) D(40lovej) D(40lovebl) D(gladiatr) D(ogonsiro) D(greatgur) D(gcastle) D(gsword) D(gsword2) D(lsasquad) D(storming) D(storminga) D(msisaac) D(nycaptor) D(colt) D(ppking) D(tokio) D(tokioo) D(tokiou) D(tokiob)
const char *const mm_program = "picoTaito8";
static const game_driver *const s_0[] = {&driver_buggychl, &driver_buggychlt, nullptr};
static const game_driver *const s_1[] = {&driver_cyclshtg, &driver_bronx, nullptr};
static const game_driver *const s_2[] = {&driver_exzisus, &driver_exzisusa, &driver_exzisust, nullptr};
static const game_driver *const s_3[] = {&driver_fieldday, &driver_undoukai, nullptr};
static const game_driver *const s_4[] = {&driver_40love, &driver_40lovej, &driver_40lovebl, nullptr};
static const game_driver *const s_5[] = {&driver_gladiatr, &driver_ogonsiro, &driver_greatgur, &driver_gcastle, nullptr};
static const game_driver *const s_6[] = {&driver_gsword, &driver_gsword2, nullptr};
static const game_driver *const s_7[] = {&driver_lsasquad, &driver_storming, &driver_storminga, nullptr};
static const game_driver *const s_8[] = {&driver_msisaac, nullptr};
static const game_driver *const s_9[] = {&driver_nycaptor, &driver_colt, nullptr};
static const game_driver *const s_10[] = {&driver_ppking, nullptr};
static const game_driver *const s_11[] = {&driver_tokio, &driver_tokioo, &driver_tokiou, &driver_tokiob, nullptr};
const mm_title_t mm_titles[] = {
	{"Buggy Challenge", "BUGGYCHL", nullptr, s_0},
	{"Cycle Shooting", "CYCLSHTG", nullptr, s_1},
	{"Exzisus", "EXZISUS", nullptr, s_2},
	{"Field Day", "FIELDDAY", nullptr, s_3},
	{"Forty-Love", "40LOVE", nullptr, s_4},
	{"Gladiator", "GLADIATR", nullptr, s_5},
	{"Great Swordsman", "GSWORD", nullptr, s_6},
	{"Land Sea Air Squad", "LSASQUAD", nullptr, s_7},
	{"Metal Soldier Isaac II", "MSISAAC", nullptr, s_8},
	{"N.Y. Captor", "NYCAPTOR", nullptr, s_9},
	{"Ping-Pong King", "PPKING", nullptr, s_10},
	{"Tokio", "TOKIO", nullptr, s_11}};
const int mm_ntitles = int(sizeof(mm_titles) / sizeof(mm_titles[0]));
