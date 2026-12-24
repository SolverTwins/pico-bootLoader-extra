/* UPL, Jaleco and Nichibutsu, 1985 to 1989 */
#include "emu.h"
#include "mm_internal.h"
#define D(n) extern const game_driver driver_##n;
D(ninjakd2) D(ninjakd2a) D(ninjakd2b) D(ninjakd2c) D(rdaction) D(jt104) D(mnight) D(mnightj) D(arkarea) D(robokid) D(robokidj) D(robokidj2) D(robokidj3) D(omegaf) D(omegafs) D(citycon) D(citycona) D(cruisin) D(psychic5) D(psychic5j) D(bombsa) D(momoko) D(momokoe) D(momokob) D(argus) D(valtric) D(butasan) D(butasanj) D(cop01) D(cop01a) D(mightguy) D(galivan) D(galivan2) D(galivan3) D(dangar) D(dangara) D(dangarj) D(dangarb) D(dangarbt) D(ninjemak) D(youma) D(youma2)
const char *const mm_program = "picoJaleco";
static const game_driver *const s_0[] = {&driver_ninjakd2, &driver_ninjakd2a, &driver_ninjakd2b, &driver_ninjakd2c, &driver_rdaction, &driver_jt104, nullptr};
static const game_driver *const s_1[] = {&driver_mnight, &driver_mnightj, nullptr};
static const game_driver *const s_2[] = {&driver_arkarea, nullptr};
static const game_driver *const s_3[] = {&driver_robokid, &driver_robokidj, &driver_robokidj2, &driver_robokidj3, nullptr};
static const game_driver *const s_4[] = {&driver_omegaf, &driver_omegafs, nullptr};
static const game_driver *const s_5[] = {&driver_citycon, &driver_citycona, &driver_cruisin, nullptr};
static const game_driver *const s_6[] = {&driver_psychic5, &driver_psychic5j, nullptr};
static const game_driver *const s_7[] = {&driver_bombsa, nullptr};
static const game_driver *const s_8[] = {&driver_momoko, &driver_momokoe, &driver_momokob, nullptr};
static const game_driver *const s_9[] = {&driver_argus, nullptr};
static const game_driver *const s_10[] = {&driver_valtric, nullptr};
static const game_driver *const s_11[] = {&driver_butasan, &driver_butasanj, nullptr};
static const game_driver *const s_12[] = {&driver_cop01, &driver_cop01a, nullptr};
static const game_driver *const s_13[] = {&driver_mightguy, nullptr};
static const game_driver *const s_14[] = {&driver_galivan, &driver_galivan2, &driver_galivan3, nullptr};
static const game_driver *const s_15[] = {&driver_dangar, &driver_dangara, &driver_dangarj, &driver_dangarb, &driver_dangarbt, nullptr};
static const game_driver *const s_16[] = {&driver_ninjemak, &driver_youma, &driver_youma2, nullptr};
const mm_title_t mm_titles[] = {
	{"Ninja-Kid II", "NINJAKD2", nullptr, s_0},
	{"Mutant Night", "MNIGHT", nullptr, s_1},
	{"Ark Area", "ARKAREA", nullptr, s_2},
	{"Atomic Robo-Kid", "ROBOKID", nullptr, s_3},
	{"Omega Fighter", "OMEGAF", nullptr, s_4},
	{"City Connection", "CITYCON", nullptr, s_5},
	{"Psychic 5", "PSYCHIC5", nullptr, s_6},
	{"Bombs Away", "BOMBSA", nullptr, s_7},
	{"Momoko 120%", "MOMOKO", nullptr, s_8},
	{"Argus", "ARGUS", nullptr, s_9},
	{"Valtric", "VALTRIC", nullptr, s_10},
	{"Butasan", "BUTASAN", nullptr, s_11},
	{"Cop 01", "COP01", nullptr, s_12},
	{"Mighty Guy", "MIGHTGUY", nullptr, s_13},
	{"Cosmo Police Galivan", "GALIVAN", nullptr, s_14},
	{"Ufo Robo Dangar", "DANGAR", nullptr, s_15},
	{"Ninja Emaki", "NINJEMAK", nullptr, s_16}};
const int mm_ntitles = int(sizeof(mm_titles) / sizeof(mm_titles[0]));
