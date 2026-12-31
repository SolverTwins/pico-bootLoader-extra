/* Classics of many makers, 1982 to 1987: Universal, Gottlieb, Kyugo, Taiyo, Nihon System. Made by tools/programs.py from tools/programs.txt */
#include "emu.h"
#include "mm_internal.h"
#define D(n) extern const game_driver driver_##n;
D(airwolf) D(airwolfa) D(skywolf) D(skywolf2) D(skywolf3) D(chinhero) D(chinhero2) D(chinhero3) D(chinherot) D(dorunrun) D(dorunrun2) D(dorunrunc) D(dorunrunca) D(runrun) D(spiero) D(fghtbskt) D(flashgal) D(flashgalk) D(flashgala) D(freekick) D(freekicka) D(freekickb1) D(freekickb2) D(freekickb3) D(gyrodine) D(gyrodinet) D(buzzard) D(idsoccer) D(jjack) D(kickridr) D(krull) D(legend) D(legendb) D(mplanets) D(mplanetsuk) D(mirax) D(miraxa) D(docastle) D(docastle2) D(docastleo) D(douni) D(dowild) D(pbillrd) D(pbillrds) D(pbillrdsa) D(pbillrdbl) D(pprobe) D(qbert) D(qberta) D(qbertj) D(myqbert) D(qberttst) D(qbtrktst) D(qbertqub) D(reactor) D(repulse) D(99lstwar) D(99lstwara) D(99lstwark) D(99lstwarb) D(sonofphx) D(srdmissn) D(fx) D(shangkid) D(hiryuken) D(vastar) D(vastar2) D(vastar3) D(vastar4)
const char *const mm_program = "picoClasicos";
static const game_driver *const s_0[] = {&driver_airwolf, &driver_airwolfa, &driver_skywolf, &driver_skywolf2, &driver_skywolf3, nullptr};
static const game_driver *const s_1[] = {&driver_chinhero, &driver_chinhero2, &driver_chinhero3, &driver_chinherot, nullptr};
static const game_driver *const s_2[] = {&driver_dorunrun, &driver_dorunrun2, &driver_dorunrunc, &driver_dorunrunca, &driver_runrun, &driver_spiero, nullptr};
static const game_driver *const s_3[] = {&driver_fghtbskt, nullptr};
static const game_driver *const s_4[] = {&driver_flashgal, &driver_flashgalk, &driver_flashgala, nullptr};
static const game_driver *const s_5[] = {&driver_freekick, &driver_freekicka, &driver_freekickb1, &driver_freekickb2, &driver_freekickb3, nullptr};
static const game_driver *const s_6[] = {&driver_gyrodine, &driver_gyrodinet, &driver_buzzard, nullptr};
static const game_driver *const s_7[] = {&driver_idsoccer, nullptr};
static const game_driver *const s_8[] = {&driver_jjack, nullptr};
static const game_driver *const s_9[] = {&driver_kickridr, nullptr};
static const game_driver *const s_10[] = {&driver_krull, nullptr};
static const game_driver *const s_11[] = {&driver_legend, &driver_legendb, nullptr};
static const game_driver *const s_12[] = {&driver_mplanets, &driver_mplanetsuk, nullptr};
static const game_driver *const s_13[] = {&driver_mirax, &driver_miraxa, nullptr};
static const game_driver *const s_14[] = {&driver_docastle, &driver_docastle2, &driver_docastleo, &driver_douni, nullptr};
static const game_driver *const s_15[] = {&driver_dowild, nullptr};
static const game_driver *const s_16[] = {&driver_pbillrd, &driver_pbillrds, &driver_pbillrdsa, &driver_pbillrdbl, nullptr};
static const game_driver *const s_17[] = {&driver_pprobe, nullptr};
static const game_driver *const s_18[] = {&driver_qbert, &driver_qberta, &driver_qbertj, &driver_myqbert, &driver_qberttst, &driver_qbtrktst, nullptr};
static const game_driver *const s_19[] = {&driver_qbertqub, nullptr};
static const game_driver *const s_20[] = {&driver_reactor, nullptr};
static const game_driver *const s_21[] = {&driver_repulse, &driver_99lstwar, &driver_99lstwara, &driver_99lstwark, &driver_99lstwarb, &driver_sonofphx, nullptr};
static const game_driver *const s_22[] = {&driver_srdmissn, &driver_fx, nullptr};
static const game_driver *const s_23[] = {&driver_shangkid, &driver_hiryuken, nullptr};
static const game_driver *const s_24[] = {&driver_vastar, &driver_vastar2, &driver_vastar3, &driver_vastar4, nullptr};
const mm_title_t mm_titles[] = {
	{"Airwolf", "AIRWOLF", nullptr, s_0},
	{"Chinese Hero", "CHINHERO", nullptr, s_1},
	{"Do! Run Run", "DORUNRUN", nullptr, s_2},
	{"Fighting Basketball", "FGHTBSKT", nullptr, s_3},
	{"Flashgal", "FLASHGAL", nullptr, s_4},
	{"Free Kick", "FREEKICK", nullptr, s_5},
	{"Gyrodine", "GYRODINE", nullptr, s_6},
	{"Indoor Soccer", "IDSOCCER", nullptr, s_7},
	{"Jumping Jack", "JJACK", nullptr, s_8},
	{"Kick Rider", "KICKRIDR", nullptr, s_9},
	{"Krull", "KRULL", nullptr, s_10},
	{"Legend", "LEGEND", nullptr, s_11},
	{"Mad Planets", "MPLANETS", nullptr, s_12},
	{"Mirax", "MIRAX", nullptr, s_13},
	{"Mr. Do's Castle", "DOCASTLE", nullptr, s_14},
	{"Mr. Do's Wild Ride", "DOWILD", nullptr, s_15},
	{"Perfect Billiard", "PBILLRD", nullptr, s_16},
	{"Planet Probe", "PPROBE", nullptr, s_17},
	{"Q*bert", "QBERT", nullptr, s_18},
	{"Q*bert's Qubes", "QBERTQUB", nullptr, s_19},
	{"Reactor", "REACTOR", nullptr, s_20},
	{"Repulse", "REPULSE", nullptr, s_21},
	{"S.R.D. Mission", "SRDMISSN", nullptr, s_22},
	{"Shanghai Kid", "SHANGKID", nullptr, s_23},
	{"Vastar", "VASTAR", nullptr, s_24}};
const int mm_ntitles = int(sizeof(mm_titles) / sizeof(mm_titles[0]));
