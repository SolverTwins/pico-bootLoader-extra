/* Irem's M62, 1984 to 1986 */
#include "emu.h"
#include "mm_internal.h"
#define D(n) extern const game_driver driver_##n;
D(kungfum) D(kungfumd) D(spartanx) D(kungfub) D(kungfub2) D(ldrun) D(ldruna) D(ldrun2) D(ldrun3) D(ldrun4) D(spelunkr) D(spelunkrj) D(spelunk2) D(kidniki) D(kidnikiu) D(yanchamr) D(lotlot)
const char *const mm_program = "picoIremM62";
#define S(n, ...) static const game_driver *const s_##n[] = {__VA_ARGS__, nullptr};
S(ku, &driver_kungfum, &driver_kungfumd, &driver_spartanx, &driver_kungfub, &driver_kungfub2) S(l1, &driver_ldrun, &driver_ldruna) S(l2, &driver_ldrun2) S(l3, &driver_ldrun3) S(l4, &driver_ldrun4)
S(sp, &driver_spelunkr, &driver_spelunkrj) S(s2, &driver_spelunk2) S(kn, &driver_kidniki, &driver_kidnikiu, &driver_yanchamr) S(lo, &driver_lotlot)
const mm_title_t mm_titles[] = {{"Kung-Fu Master", "KUNGFUM", nullptr, s_ku}, {"Lode Runner", "LDRUN", nullptr, s_l1}, {"Lode Runner II", "LDRUN2", nullptr, s_l2}, {"Lode Runner III", "LDRUN3", nullptr, s_l3}, {"Lode Runner IV", "LDRUN4", nullptr, s_l4},
	{"Spelunker", "SPELUNKR", nullptr, s_sp}, {"Spelunker II", "SPELUNK2", nullptr, s_s2}, {"Kid Niki", "KIDNIKI", nullptr, s_kn}, {"Lot Lot", "LOTLOT", nullptr, s_lo}};
const int mm_ntitles = int(sizeof(mm_titles) / sizeof(mm_titles[0]));
