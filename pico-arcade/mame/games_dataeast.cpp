/* Data East, 1987 to 1990: the boards of Bad Dudes and Sly Spy */
#include "emu.h"
#include "mm_internal.h"
#define D(n) extern const game_driver driver_##n;
D(baddudes) D(drgninja) D(hippodrm) D(ffantasy) D(ffantasyj) D(ffantasya) D(ffantasyb) D(secretag) D(secretagj) D(slyspy) D(slyspy3) D(slyspy2) D(midres) D(midres2) D(midresu) D(midresj) D(hbarrel) D(hbarrelu) D(bouldash) D(bouldashj)
const char *const mm_program = "picoDataEast";
#define S(n, ...) static const game_driver *const s_##n[] = {__VA_ARGS__, nullptr};
S(bd, &driver_baddudes, &driver_drgninja) S(hi, &driver_hippodrm, &driver_ffantasy, &driver_ffantasyj, &driver_ffantasya, &driver_ffantasyb)
S(ss, &driver_slyspy, &driver_secretag, &driver_slyspy3, &driver_slyspy2, &driver_secretagj) S(mr, &driver_midres, &driver_midresu, &driver_midres2, &driver_midresj)
S(hb, &driver_hbarrel, &driver_hbarrelu) S(bo, &driver_bouldash, &driver_bouldashj)
const mm_title_t mm_titles[] = {
	{"Bad Dudes vs. DragonNinja", "BADDUDES", nullptr, s_bd}, {"Hippodrome", "HIPPODRM", nullptr, s_hi}, {"Sly Spy", "SLYSPY", nullptr, s_ss}, {"Midnight Resistance", "MIDRES", nullptr, s_mr},
	{"Heavy Barrel", "HBARREL", nullptr, s_hb}, {"Boulder Dash", "BOULDASH", nullptr, s_bo}};
const int mm_ntitles = sizeof mm_titles / sizeof *mm_titles;
