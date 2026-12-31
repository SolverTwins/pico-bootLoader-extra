/* Jaleco and NMK, 1983 to 1988. Made by tools/programs.py from tools/programs.txt */
#include "emu.h"
#include "mm_internal.h"
#define D(n) extern const game_driver driver_##n;
D(argus) D(bombsa) D(butasan) D(butasanj) D(citycon) D(citycona) D(cruisin) D(exerion) D(exeriont) D(exerionb) D(exerionb2) D(exerionba) D(irion) D(formatz) D(aeroboto) D(momoko) D(momokoe) D(momokob) D(psychic5) D(psychic5j) D(skyfox) D(exerizer) D(exerizerb) D(valtric)
const char *const mm_program = "picoJaleco";
static const game_driver *const s_0[] = {&driver_argus, nullptr};
static const game_driver *const s_1[] = {&driver_bombsa, nullptr};
static const game_driver *const s_2[] = {&driver_butasan, &driver_butasanj, nullptr};
static const game_driver *const s_3[] = {&driver_citycon, &driver_citycona, &driver_cruisin, nullptr};
static const game_driver *const s_4[] = {&driver_exerion, &driver_exeriont, &driver_exerionb, &driver_exerionb2, &driver_exerionba, &driver_irion, nullptr};
static const game_driver *const s_5[] = {&driver_formatz, &driver_aeroboto, nullptr};
static const game_driver *const s_6[] = {&driver_momoko, &driver_momokoe, &driver_momokob, nullptr};
static const game_driver *const s_7[] = {&driver_psychic5, &driver_psychic5j, nullptr};
static const game_driver *const s_8[] = {&driver_skyfox, &driver_exerizer, &driver_exerizerb, nullptr};
static const game_driver *const s_9[] = {&driver_valtric, nullptr};
const mm_title_t mm_titles[] = {
	{"Argus", "ARGUS", nullptr, s_0},
	{"Bombs Away", "BOMBSA", nullptr, s_1},
	{"Butasan", "BUTASAN", nullptr, s_2},
	{"City Connection", "CITYCON", nullptr, s_3},
	{"Exerion", "EXERION", nullptr, s_4},
	{"Formation Z", "FORMATZ", nullptr, s_5},
	{"Momoko 120%", "MOMOKO", nullptr, s_6},
	{"Psychic 5", "PSYCHIC5", nullptr, s_7},
	{"Sky Fox", "SKYFOX", nullptr, s_8},
	{"Valtric", "VALTRIC", nullptr, s_9}};
const int mm_ntitles = int(sizeof(mm_titles) / sizeof(mm_titles[0]));
