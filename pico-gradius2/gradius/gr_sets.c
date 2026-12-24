/*
 * The ROM sets, from MAME's konami/twin16.cpp and konami/gradius3.cpp. The
 * files are found by size and CRC32 (romload.c), so their names are only for
 * messages. A file that versions share is listed once, for all of them. The
 * tables come from tools/mksets.py.
 *
 * Gradius II - GOFER no Yabou is a clone of vulcan in MAME: a split
 * gradius2.zip needs vulcan.zip beside it for the ROMs they share. Devil World
 * comes with its Japanese version, Majuu no Ohkoku; Dark Adventure, for three
 * players, is not offered.
 *
 * The DIP switches start at MAME's defaults. Not offered are flip screen and
 * cabinet.
 */
#include "gr.h"

#define N(a) (uint8_t)(sizeof(a) / sizeof((a)[0]))

static const gr_romfile_t files_gradius2[] = {
    {"785_x05.6n", 0x8a23a7b8, 0x10000, GR_P_MAIN, GR_L_BYTE2, 0x000000, 0x01},
    {"785_x04.4n", 0x88e466ce, 0x10000, GR_P_MAIN, GR_L_BYTE2, 0x000001, 0x01},
    {"785_x09.6r", 0x3f3d7d7a, 0x10000, GR_P_MAIN, GR_L_BYTE2, 0x020000, 0x01},
    {"785_x08.4r", 0xc39c8efd, 0x10000, GR_P_MAIN, GR_L_BYTE2, 0x020001, 0x01},
    {"785_p05.6n", 0x4db0e736, 0x10000, GR_P_MAIN, GR_L_BYTE2, 0x000000, 0x06},
    {"785_p04.4n", 0x765b99e6, 0x10000, GR_P_MAIN, GR_L_BYTE2, 0x000001, 0x06},
    {"785_t09.6r", 0x4e3f4965, 0x10000, GR_P_MAIN, GR_L_BYTE2, 0x020000, 0x02},
    {"785_j08.4r", 0x2b1c9108, 0x10000, GR_P_MAIN, GR_L_BYTE2, 0x020001, 0x06},
    {"785_j09.6r", 0x6d96a7e3, 0x10000, GR_P_MAIN, GR_L_BYTE2, 0x020000, 0x04},
    {"785_p07.10n", 0x686d549d, 0x10000, GR_P_SUB, GR_L_BYTE2, 0x000000, 0},
    {"785_p06.8n", 0x70c94bee, 0x10000, GR_P_SUB, GR_L_BYTE2, 0x000001, 0},
    {"785_p13.10s", 0x478fdb0a, 0x10000, GR_P_SUB, GR_L_BYTE2, 0x020000, 0},
    {"785_p12.8s", 0x38ea402a, 0x10000, GR_P_SUB, GR_L_BYTE2, 0x020001, 0},
    {"785_g03.10a", 0x67a3b50d, 0x8000, GR_P_SOUND, GR_L_PLAIN, 0x000000, 0},
    {"785_g14.d8", 0x9dcdad9d, 0x4000, GR_P_FIX, GR_L_PLAIN, 0x000000, 0},
    {"785f15.p13", 0x5bd239ac, 0x80000, GR_P_GFX, GR_L_WORD4, 0x000000, 0},
    {"785f17.p16", 0x4e7a7b82, 0x80000, GR_P_GFX, GR_L_WORD4, 0x000002, 0},
    {"785f16.p15", 0x95c6b8a3, 0x80000, GR_P_GFX, GR_L_WORD4, 0x100000, 0},
    {"785f18.p18", 0x3f604e9a, 0x80000, GR_P_GFX, GR_L_WORD4, 0x100002, 0},
    {"785_f01.5a", 0xa0d8d69e, 0x20000, GR_P_PCM, GR_L_PLAIN, 0x000000, 0},
    {"785_f02.7c", 0xc39f5ca4, 0x20000, GR_P_UPD, GR_L_PLAIN, 0x000000, 0},
};

static const gr_romfile_t files_vulcan[] = {
    {"785_w05.6n", 0x6e0e99cd, 0x10000, GR_P_MAIN, GR_L_BYTE2, 0x000000, 0x01},
    {"785_w04.4n", 0x23ec74ca, 0x10000, GR_P_MAIN, GR_L_BYTE2, 0x000001, 0x01},
    {"785_w09.6r", 0x377e4f28, 0x10000, GR_P_MAIN, GR_L_BYTE2, 0x020000, 0x01},
    {"785_w08.4r", 0x813d41ea, 0x10000, GR_P_MAIN, GR_L_BYTE2, 0x020001, 0x01},
    {"785_r05.6n", 0x1777a57b, 0x10000, GR_P_MAIN, GR_L_BYTE2, 0x000000, 0x02},
    {"785_r04.4n", 0x790cbdf3, 0x10000, GR_P_MAIN, GR_L_BYTE2, 0x000001, 0x02},
    {"785_u09.6r", 0x1aba7010, 0x10000, GR_P_MAIN, GR_L_BYTE2, 0x020000, 0x02},
    {"785_k08.4r", 0x36bb1be1, 0x10000, GR_P_MAIN, GR_L_BYTE2, 0x020001, 0x06},
    {"785_n05.6n", 0x6371d475, 0x10000, GR_P_MAIN, GR_L_BYTE2, 0x000000, 0x04},
    {"785_n04.4n", 0xb6f24b9e, 0x10000, GR_P_MAIN, GR_L_BYTE2, 0x000001, 0x04},
    {"785_r09.6r", 0xfbfd1543, 0x10000, GR_P_MAIN, GR_L_BYTE2, 0x020000, 0x04},
    {"785_p07.10n", 0x686d549d, 0x10000, GR_P_SUB, GR_L_BYTE2, 0x000000, 0x03},
    {"785_p06.8n", 0x70c94bee, 0x10000, GR_P_SUB, GR_L_BYTE2, 0x000001, 0x03},
    {"785_p13.10s", 0x478fdb0a, 0x10000, GR_P_SUB, GR_L_BYTE2, 0x020000, 0x03},
    {"785_p12.8s", 0x38ea402a, 0x10000, GR_P_SUB, GR_L_BYTE2, 0x020001, 0x03},
    {"785_g07.10n", 0xee09dd5d, 0x10000, GR_P_SUB, GR_L_BYTE2, 0x000000, 0x04},
    {"785_g06.8n", 0x85ab7af7, 0x10000, GR_P_SUB, GR_L_BYTE2, 0x000001, 0x04},
    {"785_g13.10s", 0x274f325d, 0x10000, GR_P_SUB, GR_L_BYTE2, 0x020000, 0x04},
    {"785_g12.8s", 0x1625f933, 0x10000, GR_P_SUB, GR_L_BYTE2, 0x020001, 0x04},
    {"785_g03.10a", 0x67a3b50d, 0x8000, GR_P_SOUND, GR_L_PLAIN, 0x000000, 0},
    {"785_h14.d8", 0x02f4b16f, 0x4000, GR_P_FIX, GR_L_PLAIN, 0x000000, 0},
    {"785f15.p13", 0x5bd239ac, 0x80000, GR_P_GFX, GR_L_WORD4, 0x000000, 0},
    {"785f17.p16", 0x4e7a7b82, 0x80000, GR_P_GFX, GR_L_WORD4, 0x000002, 0},
    {"785f16.p15", 0x95c6b8a3, 0x80000, GR_P_GFX, GR_L_WORD4, 0x100000, 0},
    {"785f18.p18", 0x3f604e9a, 0x80000, GR_P_GFX, GR_L_WORD4, 0x100002, 0},
    {"785_f01.5a", 0xa0d8d69e, 0x20000, GR_P_PCM, GR_L_PLAIN, 0x000000, 0},
    {"785_f02.7c", 0xc39f5ca4, 0x20000, GR_P_UPD, GR_L_PLAIN, 0x000000, 0},
};

static const gr_romfile_t files_gradius3[] = {
    {"945_r13.f15", 0xcffd103f, 0x20000, GR_P_MAIN, GR_L_BYTE2, 0x000000, 0x01},
    {"945_r12.e15", 0x0b968ef6, 0x20000, GR_P_MAIN, GR_L_BYTE2, 0x000001, 0x01},
    {"945_s13.f15", 0x70c240a2, 0x20000, GR_P_MAIN, GR_L_BYTE2, 0x000000, 0x06},
    {"945_s12.e15", 0xbbc300d4, 0x20000, GR_P_MAIN, GR_L_BYTE2, 0x000001, 0x06},
    {"945_13.f15", 0x9974fe6b, 0x20000, GR_P_MAIN, GR_L_BYTE2, 0x000000, 0x08},
    {"945_12.e15", 0xe9771b91, 0x20000, GR_P_MAIN, GR_L_BYTE2, 0x000001, 0x08},
    {"945_m09.r17", 0xb4a6df25, 0x20000, GR_P_SUB, GR_L_BYTE2, 0x000000, 0},
    {"945_m08.n17", 0x74e981d2, 0x20000, GR_P_SUB, GR_L_BYTE2, 0x000001, 0},
    {"945_l06b.r11", 0x83772304, 0x20000, GR_P_SUB, GR_L_BYTE2, 0x040000, 0},
    {"945_l06a.n11", 0xe1fd75b6, 0x20000, GR_P_SUB, GR_L_BYTE2, 0x040001, 0},
    {"945_l07c.r15", 0xc1e399b6, 0x20000, GR_P_SUB, GR_L_BYTE2, 0x080000, 0},
    {"945_l07a.n15", 0x96222d04, 0x20000, GR_P_SUB, GR_L_BYTE2, 0x080001, 0},
    {"945_l07d.r13", 0x4c16d4bd, 0x20000, GR_P_SUB, GR_L_BYTE2, 0x0c0000, 0},
    {"945_l07b.n13", 0x5e209d01, 0x20000, GR_P_SUB, GR_L_BYTE2, 0x0c0001, 0},
    {"945_r05.d9", 0xc8c45365, 0x10000, GR_P_SOUND, GR_L_PLAIN, 0x000000, 0},
    {"945_a02.l3", 0x4dfffd74, 0x80000, GR_P_GFX, GR_L_WORD4, 0x000000, 0x0b},
    {"945_a01.h3", 0x339d6dd2, 0x80000, GR_P_GFX, GR_L_WORD4, 0x000002, 0x0b},
    {"945_l04a.k6", 0x884e21ee, 0x20000, GR_P_GFX, GR_L_BYTE4, 0x100000, 0},
    {"945_l04c.m6", 0x45bcd921, 0x20000, GR_P_GFX, GR_L_BYTE4, 0x100001, 0},
    {"945_l03a.e6", 0xa67ef087, 0x20000, GR_P_GFX, GR_L_BYTE4, 0x100002, 0},
    {"945_l03c.h6", 0xa56be17a, 0x20000, GR_P_GFX, GR_L_BYTE4, 0x100003, 0},
    {"945_l04b.k8", 0x843bc67d, 0x20000, GR_P_GFX, GR_L_BYTE4, 0x180000, 0},
    {"945_l04d.m8", 0x0a98d08e, 0x20000, GR_P_GFX, GR_L_BYTE4, 0x180001, 0},
    {"945_l03b.e8", 0x933e68b9, 0x20000, GR_P_GFX, GR_L_BYTE4, 0x180002, 0},
    {"945_l03d.h8", 0xf375e87b, 0x20000, GR_P_GFX, GR_L_BYTE4, 0x180003, 0},
    {"945_a02a.k2", 0xfbb81511, 0x20000, GR_P_GFX, GR_L_BYTE4, 0x000000, 0x04},
    {"945_a02c.m2", 0x031b55e8, 0x20000, GR_P_GFX, GR_L_BYTE4, 0x000001, 0x04},
    {"945_a01a.e2", 0xbace5abb, 0x20000, GR_P_GFX, GR_L_BYTE4, 0x000002, 0x04},
    {"945_a01c.h2", 0xd91b29a6, 0x20000, GR_P_GFX, GR_L_BYTE4, 0x000003, 0x04},
    {"945_a02b.k4", 0xc0fed4ab, 0x20000, GR_P_GFX, GR_L_BYTE4, 0x080000, 0x04},
    {"945_a02d.m4", 0xd462817c, 0x20000, GR_P_GFX, GR_L_BYTE4, 0x080001, 0x04},
    {"945_a01b.e4", 0xb426090e, 0x20000, GR_P_GFX, GR_L_BYTE4, 0x080002, 0x04},
    {"945_a01d.h4", 0x3990c09a, 0x20000, GR_P_GFX, GR_L_BYTE4, 0x080003, 0x04},
    {"945_a10.b15", 0x1d083e10, 0x40000, GR_P_PCM, GR_L_PLAIN, 0x000000, 0x0b},
    {"945_l11a.c18", 0x6043f4eb, 0x20000, GR_P_PCM, GR_L_PLAIN, 0x040000, 0},
    {"945_l11b.c20", 0x89ea3baf, 0x20000, GR_P_PCM, GR_L_PLAIN, 0x060000, 0},
    {"945_a10a.c14", 0xec717414, 0x20000, GR_P_PCM, GR_L_BYTE2, 0x000000, 0x04},
    {"945_a10b.c16", 0x709e30e4, 0x20000, GR_P_PCM, GR_L_BYTE2, 0x000001, 0x04},
};

static const gr_romfile_t files_devilw[] = {
    {"687_t05.6n", 0x8ab7dc61, 0x10000, GR_P_MAIN, GR_L_BYTE2, 0x000000, 0x01},
    {"687_t04.4n", 0xc69924da, 0x10000, GR_P_MAIN, GR_L_BYTE2, 0x000001, 0x01},
    {"687_t09.6r", 0xfae97de0, 0x10000, GR_P_MAIN, GR_L_BYTE2, 0x020000, 0x01},
    {"687_t08.4r", 0x8c898d67, 0x10000, GR_P_MAIN, GR_L_BYTE2, 0x020001, 0x01},
    {"687_s05.6n", 0xbd99b434, 0x10000, GR_P_MAIN, GR_L_BYTE2, 0x000000, 0x02},
    {"687_s04.4n", 0x3df732e2, 0x10000, GR_P_MAIN, GR_L_BYTE2, 0x000001, 0x02},
    {"687_s09.6r", 0x1f6efec3, 0x10000, GR_P_MAIN, GR_L_BYTE2, 0x020000, 0x02},
    {"687_s08.4r", 0x8a16c8c6, 0x10000, GR_P_MAIN, GR_L_BYTE2, 0x020001, 0x02},
    {"687_q07.10n", 0x53110c0b, 0x10000, GR_P_SUB, GR_L_BYTE2, 0x000000, 0},
    {"687_q06.8n", 0x9c53a0c5, 0x10000, GR_P_SUB, GR_L_BYTE2, 0x000001, 0},
    {"687_q13.10s", 0x36ae6014, 0x10000, GR_P_SUB, GR_L_BYTE2, 0x020000, 0},
    {"687_q12.8s", 0x6d012167, 0x10000, GR_P_SUB, GR_L_BYTE2, 0x020001, 0},
    {"687_l03.10a", 0x7201983c, 0x8000, GR_P_SOUND, GR_L_PLAIN, 0x000000, 0},
    {"687_m14.d8", 0xd7338557, 0x4000, GR_P_FIX, GR_L_PLAIN, 0x000000, 0x01},
    {"687_l14.d8", 0x20ecccd6, 0x4000, GR_P_FIX, GR_L_PLAIN, 0x000000, 0x02},
    {"687i15.p13", 0xeec8c5b2, 0x80000, GR_P_GFX, GR_L_WORD4, 0x000000, 0},
    {"687i17.p16", 0x66cb3923, 0x80000, GR_P_GFX, GR_L_WORD4, 0x000002, 0},
    {"687i16.p15", 0x746cf48b, 0x80000, GR_P_GFX, GR_L_WORD4, 0x100000, 0},
    {"687i18.p18", 0xa1c7d0db, 0x80000, GR_P_GFX, GR_L_WORD4, 0x100002, 0},
    {"687_l11.10r", 0x399deee8, 0x10000, GR_P_DATA, GR_L_BYTE2, 0x000000, 0},
    {"687_l10.8r", 0x117c91ee, 0x10000, GR_P_DATA, GR_L_BYTE2, 0x000001, 0},
    {"687_i01.5a", 0xd4992dfb, 0x20000, GR_P_PCM, GR_L_PLAIN, 0x000000, 0},
    {"687_i02.7c", 0xe5947501, 0x20000, GR_P_UPD, GR_L_PLAIN, 0x000000, 0},
};

#define DIP_HELP(text) text ". Saving restarts game"
#define DIP(label, text, port, mask, names, values) {label, DIP_HELP(text), port, mask, N(values), names, values}

static const char *const coin_names[] = {
    "4 coins, 1 credit",  "3 coins, 1 credit",  "2 coins, 1 credit",  "3 coins, 2 credits", "4 coins, 3 credits",
    "1 coin, 1 credit",   "3 coins, 4 credits", "2 coins, 3 credits", "1 coin, 2 credits",  "2 coins, 5 credits",
    "1 coin, 3 credits",  "1 coin, 4 credits",  "1 coin, 5 credits",  "1 coin, 6 credits",  "1 coin, 7 credits",
};
static const uint8_t coin_a[] = {0x02, 0x05, 0x08, 0x04, 0x01, 0x0f, 0x03, 0x07,
                                 0x0e, 0x06, 0x0d, 0x0c, 0x0b, 0x0a, 0x09};
static const uint8_t coin_b[] = {0x20, 0x50, 0x80, 0x40, 0x10, 0xf0, 0x30, 0x70,
                                 0xe0, 0x60, 0xd0, 0xc0, 0xb0, 0xa0, 0x90};

static const char *const off_on_names[] = {"OFF", "ON"};
static const uint8_t demo_values[] = {0x80, 0x00};
static const uint8_t service_values[] = {0x04, 0x00};
static const char *const difficulty_names[] = {"Easy", "Normal", "Difficult", "Very difficult"};
static const uint8_t difficulty_values[] = {0x60, 0x40, 0x20, 0x00};
static const uint8_t lives_values[] = {0x03, 0x02, 0x01, 0x00};
static const char *const vulcan_lives[] = {"2", "3", "4", "7"};
static const char *const other_lives[] = {"2", "3", "5", "7"};
static const uint8_t bonus_values[] = {0x18, 0x10, 0x08, 0x00};
static const char *const vulcan_bonus[] = {"20k, every 70k", "30k, every 80k", "20k only", "70k only"};
static const char *const gradius2_bonus[] = {"20k, every 150k", "30k, every 200k", "20k only", "70k only"};
static const char *const gradius3_bonus[] = {"20k, every 70k", "100k, every 100k", "50k only", "100k only"};

#define DIPS_COIN                                                                                    \
    DIP("Coin A", "Coin slot 1", GR_DIP_DSW1, 0x0f, coin_names, coin_a),                             \
        DIP("Coin B", "Coin slot 2", GR_DIP_DSW1, 0xf0, coin_names, coin_b)
#define DIPS_REST                                                                                    \
    DIP("Difficulty", "Game difficulty", GR_DIP_DSW2, 0x60, difficulty_names, difficulty_values),    \
        DIP("Demo sounds", "Sound in attract", GR_DIP_DSW2, 0x80, off_on_names, demo_values),        \
        DIP("Service mode", "Test screens", GR_DIP_DSW3, 0x04, off_on_names, service_values)
#define DIPS_SHOOTER(name, lives, bonus)                                                             \
    static const gr_dip_t dips_##name[] = {                                                          \
        DIPS_COIN,                                                                                   \
        DIP("Lives", "Lives at start", GR_DIP_DSW2, 0x03, lives, lives_values),                      \
        DIP("Bonus life", "Extra lives", GR_DIP_DSW2, 0x18, bonus, bonus_values),                    \
        DIPS_REST,                                                                                   \
    }
DIPS_SHOOTER(vulcan, vulcan_lives, vulcan_bonus);
DIPS_SHOOTER(gradius2, vulcan_lives, gradius2_bonus);
DIPS_SHOOTER(gradius3, other_lives, gradius3_bonus);
static const gr_dip_t dips_devilw[] = {
    DIPS_COIN,
    DIP("Lives", "Lives at start", GR_DIP_DSW2, 0x03, other_lives, lives_values),
    DIPS_REST,
};

#define TWIN16_PARTS                                                                               \
    {                                                                                              \
        [GR_P_MAIN] = 0x40000, [GR_P_SUB] = 0x40000, [GR_P_SOUND] = 0x8000, [GR_P_FIX] = 0x4000,   \
        [GR_P_GFX] = 0x200000, [GR_P_PCM] = 0x20000, [GR_P_UPD] = 0x20000, [GR_P_DATA] = 0x20000,  \
    }

const gr_set_info_t gr_sets[GR_SET_COUNT] = {
    [GR_SET_GRADIUS2] =
        {
            .title = "Gradius II - GOFER no Yabou",
            .folder = "GRADIUS2",
            .mameset = "gradius2",
            .variant_set = {"gradius2", "gradius2a", "gradius2b"},
            .variant_name = {"Japan, new version", "Japan, old version", "Japan, older version"},
            .nvariants = 3,
            .gradius3 = 0,
            .slices = 1,
            .files = files_gradius2,
            .nfiles = N(files_gradius2),
            .dsw = {0xff, 0x5a, 0xfd},
            .part_size = TWIN16_PARTS,
            .tile_ram = 0x60000,
            .dips = dips_gradius2,
            .ndips = N(dips_gradius2),
        },
    [GR_SET_VULCAN] =
        {
            .title = "Vulcan Venture",
            .folder = "VULCAN",
            .mameset = "vulcan",
            .variant_set = {"vulcan", "vulcana", "vulcanb"},
            .variant_name = {"new version", "old version", "oldest version"},
            .nvariants = 3,
            .gradius3 = 0,
            .slices = 1,
            .files = files_vulcan,
            .nfiles = N(files_vulcan),
            .dsw = {0xff, 0x5a, 0xfd},
            .part_size = TWIN16_PARTS,
            .tile_ram = 0x60000,
            .dips = dips_vulcan,
            .ndips = N(dips_vulcan),
        },
    [GR_SET_GRADIUS3] =
        {
            .title = "Gradius III",
            .folder = "GRADIUS3",
            .mameset = "gradius3",
            .variant_set = {"gradius3", "gradius3j", "gradius3js", "gradius3a"},
            .variant_name = {"World, code R", "Japan, code S", "Japan, code S, split", "Asia"},
            .nvariants = 4,
            .gradius3 = 1,
            .slices = 1,
            .files = files_gradius3,
            .nfiles = N(files_gradius3),
            .dsw = {0xff, 0x5a, 0xff},
            .part_size = 
                {
                    [GR_P_MAIN] = 0x40000,
                    [GR_P_SUB] = 0x100000,
                    [GR_P_SOUND] = 0x10000,
                    [GR_P_GFX] = 0x200000,
                    [GR_P_PCM] = 0x80000,
                },
            .tile_ram = 0x20000,
            .dips = dips_gradius3,
            .ndips = N(dips_gradius3),
        },
    [GR_SET_DEVILW] =
        {
            .title = "Devil World",
            .folder = "DEVILW",
            .mameset = "devilw",
            .variant_set = {"devilw", "majuu"},
            .variant_name = {"World", "Japan, Majuu no Ohkoku"},
            .nvariants = 2,
            .gradius3 = 0,
            .slices = 4,
            .files = files_devilw,
            .nfiles = N(files_devilw),
            .dsw = {0xff, 0x5e, 0xff},
            .part_size = TWIN16_PARTS,
            .tile_ram = 0x60000,
            .dips = dips_devilw,
            .ndips = N(dips_devilw),
        },
};

void gr_dip_defaults(gr_set_id_t set, int variant, uint8_t *ports)
{
    (void)variant;
    for (int p = 0; p < GR_DIP_PORTS; p++)
        ports[p] = gr_sets[set].dsw[p];
}

int gr_dip_choice(const gr_dip_t *d, const uint8_t *ports)
{
    for (int c = 0; c < d->count; c++)
        if ((ports[d->port] & d->mask) == d->values[c])
            return c;
    return -1;
}

void gr_dip_select(const gr_dip_t *d, uint8_t *ports, int choice)
{
    ports[d->port] = (uint8_t)((ports[d->port] & ~d->mask) | d->values[choice]);
}

gr_files_t gr_variant_files(gr_set_id_t set, int v)
{
    const gr_set_info_t *s = &gr_sets[set];
    gr_files_t m = 0;
    for (int i = 0; i < s->nfiles; i++)
        if (!s->files[i].variants || (s->files[i].variants & (1u << v)))
            m |= (gr_files_t)1 << i;
    return m;
}

int gr_variant_found(gr_set_id_t set, gr_files_t found)
{
    for (int v = 0; v < gr_sets[set].nvariants; v++)
    {
        const gr_files_t need = gr_variant_files(set, v);
        if ((found & need) == need)
            return v;
    }
    return -1;
}

int gr_variant_nearest(gr_set_id_t set, gr_files_t found)
{
    int best = 0, best_missing = 1000;
    for (int v = 0; v < gr_sets[set].nvariants; v++)
    {
        const gr_files_t missing = gr_variant_files(set, v) & ~found;
        const int n = __builtin_popcountll(missing);
        if (n < best_missing)
        {
            best_missing = n;
            best = v;
        }
    }
    return best;
}
