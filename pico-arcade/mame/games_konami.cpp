/* Konami, 1983 to 1986: the second batch */
#include "emu.h"
#include "mm_internal.h"
#define D(n) extern const game_driver driver_##n;
D(jackal) D(jackalr) D(topgunr) D(jackalj) D(ironhors) D(ironhorsh) D(dairesya) D(finalizr) D(finalizra) D(finalizrb) D(finalizro) D(scotrsht) D(megazone) D(megazonea) D(megazoneb) D(megazonej) D(megazoneh) D(megazonei) D(junofrst) D(junofrstg) D(ddribble) D(ddribblep)
const char *const mm_program = "picoKonami2";
#define S(n, ...) static const game_driver *const s_##n[] = {__VA_ARGS__, nullptr};
S(jackal, &driver_jackal, &driver_jackalr, &driver_topgunr, &driver_jackalj) S(iron, &driver_ironhors, &driver_ironhorsh, &driver_dairesya) S(fin, &driver_finalizr, &driver_finalizra, &driver_finalizro, &driver_finalizrb) S(scot, &driver_scotrsht)
S(mega, &driver_megazone, &driver_megazonea, &driver_megazoneb, &driver_megazonej, &driver_megazoneh, &driver_megazonei) S(juno, &driver_junofrst, &driver_junofrstg) S(ddr, &driver_ddribble, &driver_ddribblep)
const mm_title_t mm_titles[] = {
	{"Jackal", "JACKAL", nullptr, s_jackal}, {"Iron Horse", "IRONHORS", nullptr, s_iron}, {"Finalizer", "FINALIZR", nullptr, s_fin}, {"Double Dribble", "DDRIBBLE", nullptr, s_ddr}, {"Juno First", "JUNOFRST", nullptr, s_juno}, {"Mega Zone", "MEGAZONE", nullptr, s_mega}, {"Scooter Shooter", "SCOTRSHT", nullptr, s_scot}};
const int mm_ntitles = int(sizeof(mm_titles) / sizeof(mm_titles[0]));
