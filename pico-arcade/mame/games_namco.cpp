/* Namco, 1984 to 1987: System 86 and the boards before it */
#include "emu.h"
#include "mm_internal.h"
#define D(n) extern const game_driver driver_##n;
D(skykiddx) D(skykiddxo) D(hopmappy) D(roishtar) D(genpeitd) D(rthunder) D(rthundera) D(rthunder2) D(rthunder1) D(rthunder0) D(wndrmomo)
D(pacland) D(paclandj) D(paclandjo) D(paclandjo2) D(paclandm) D(paclandm2)
D(drgnbstr) D(skykid) D(skykido) D(skykidd) D(skykids)
D(metrocrs) D(metrocrsa) D(aliensec) D(baraduke)
const char *const mm_program = "picoNamco86";
#define S(n, ...) static const game_driver *const s_##n[] = {__VA_ARGS__, nullptr};
S(rt, &driver_rthunder, &driver_rthunder2, &driver_rthunder1, &driver_rthunder0, &driver_rthundera)
S(ge, &driver_genpeitd) S(hm, &driver_hopmappy) S(is, &driver_roishtar) S(wm, &driver_wndrmomo) S(dx, &driver_skykiddx, &driver_skykiddxo)
S(pl, &driver_pacland, &driver_paclandm, &driver_paclandm2, &driver_paclandj, &driver_paclandjo, &driver_paclandjo2)
S(sk, &driver_skykid, &driver_skykido, &driver_skykidd, &driver_skykids) S(db, &driver_drgnbstr)
S(mc, &driver_metrocrs, &driver_metrocrsa) S(ba, &driver_baraduke, &driver_aliensec)
const mm_title_t mm_titles[] = {
	{"Rolling Thunder", "RTHUNDER", nullptr, s_rt}, {"Genpei ToumaDen", "GENPEI", nullptr, s_ge}, {"Hopping Mappy", "HOPMAPPY", nullptr, s_hm},
	{"Pac-Land", "PACLAND", nullptr, s_pl}, {"Sky Kid", "SKYKID", nullptr, s_sk}, {"Sky Kid Deluxe", "SKYKIDDX", nullptr, s_dx},
	{"Baraduke", "BARADUKE", nullptr, s_ba}, {"Metro-Cross", "METROCRS", nullptr, s_mc},
	{"Dragon Buster", "DRGNBSTR", nullptr, s_db}, {"The Return of Ishtar", "ISHTAR", nullptr, s_is}, {"Wonder Momo", "WNDRMOMO", nullptr, s_wm}};
const int mm_ntitles = sizeof mm_titles / sizeof *mm_titles;
