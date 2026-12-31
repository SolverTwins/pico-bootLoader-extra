/*
 * picoLaserdisc - laserdisc arcade games for RP2350 boards. Grown out of
 * picoDragonsLair, whose laserdisc player, screen, sound and pads these are.
 *
 * Boots the pico_shared framework and looks for the games in core/games.c on
 * the SD card. With more than one of them there, a carousel of them comes
 * first. A game is two things in /roms/arcade/<FOLDER>:
 *   - MAME's set of it, as it is, or its files unzipped;
 *   - its disc (<name>.pld), converted once on a PC from Daphne's files (the
 *     framefile, the videos and the sound) by ld2pico (tools/ld2pico).
 *
 * Everything runs on core0; core1 belongs to the display driver. Each display
 * frame the loop shows the disc's picture that is due with the board's own
 * graphics over it, runs one field of the board and the player, and mixes the
 * sound. The rest of the frame is spent waiting for the next one, and that
 * wait is filled with reading the disc and decoding the next picture
 * (ldstream_step), one small step at a time, until shortly before the next
 * frame begins.
 */

#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "pico/stdlib.h"
#include "hardware/vreg.h"
#include "hardware/watchdog.h"

#include "ff.h"
#include "tusb.h"
#if DL_SD_FAST_HZ
#include "hardware/spi.h"
#endif

#include "FrensHelpers.h"
#include "launch.h" // started by the finder (picoBuscador) with a game, and back to it
#if FRENS_LCD_AUTO
#include "drivers/lcd_auto/lcd_touch.h"
#endif
// pico-bootLoader attract mode may start this application when one of its games
// is on the card (bootloader builds only, see pico_shared/attract.h).
FRENS_ATTRACT_DIRS("/roms/arcade/CLIFFHGR|/roms/arcade/COBRAM3|/roms/arcade/DLAIR2|/roms/arcade/MACH3|/roms/arcade/SUPERDQ|/roms/arcade/USVSTHEM");
#include "FrensFonts.h"
#include "gamepad.h"
#include "carousel.h"
#include "carousel_art.h"
#include "menu.h"
#include "menu_settings.h"
#include "nespad.h"
#include "settings.h"
#include "vumeter.h"
#include "wiipad.h"

#include "game.h"
#include "ldstream.h"
#include "romload.h"

// The emulated boards are light; the work is in reading the
// laserdisc pictures from the SD card. The clock stays at 252 MHz, which is
// what PicoDVI needs for 640x480 at 60 Hz.
#define LD_CLOCKFREQ_KHZ 252000

// Must be a power of two (util::RingBuffer asserts it). It holds the audio
// cushion (see pushAudio()) plus a whole frame of 735 samples. The I2S ring of
// pico_shared is given the same size in CMakeLists.txt.
#define AUDIOBUFFERSIZE 2048

#define SAMPLERATE 44100
#define SAMPLES_PER_FIELD (SAMPLERATE / 60) // 735

#define PROGRAM "picoLaserdisc"
#define ROMROOT "/roms/arcade"
#define SAVEDIR "/SAVES/" PROGRAM

// The laserdisc decoder's buffers: the picture records it reads ahead, and the
// sound track (8 KB, 0.37 s). With PSRAM the read-ahead buffer is 1 MB there,
// several seconds of pictures, so that light scenes fill it ahead of heavy
// ones. Without PSRAM it is what SRAM has left.
#define DISC_BUFFER_PSRAM (1024 * 1024)
#define DISC_BUFFER (32 * 1024)
#define DISC_AUDIO_BUFFER (8 * 1024)
#define DISC_READ_CHUNK 8192

// Decoding stops this long before the next display frame is due. Each read is
// sized to the time left, at the speed the card has shown so far.
#define FRAME_US 16667
#define STREAM_MARGIN_US 1500

// Output gains in Q8 (256 = unity). The converter brings the laserdisc sound
// to full level, so HDMI plays it as it is; the I2S DAC drives the amplifier
// or headphones directly, with no volume stage after it, and gets half.
#ifndef DVI_AUDIO_GAIN_Q8
#define DVI_AUDIO_GAIN_Q8 256
#endif
#ifndef EXT_AUDIO_GAIN_Q8
#define EXT_AUDIO_GAIN_Q8 128
#endif

// Optional: raise the SD card's SPI clock after mounting (hardware SPI only).
// 0 keeps pico_shared's clock. The SD driver does not check CRCs, so a too
// fast clock would show up as checksum errors in the laserdisc records; after
// a few of them the original clock is restored.
#ifndef DL_SD_FAST_HZ
#define DL_SD_FAST_HZ 0
#endif

static uint32_t CPUFreqKHz = LD_CLOCKFREQ_KHZ;

static const ld_game_t *game; // the one running, or that could not be started
static uint8_t __attribute__((aligned(4))) gameMem[LD_MEM];
static uint8_t dips[LD_MAX_DIPS];
static ldstream_t disc;
static FIL discFile;
static FIL discAudio; // a second handle on the same file, for the sound track
static uint8_t __attribute__((aligned(4))) picture[PLD_WIDTH * PLD_HEIGHT];
static int16_t audioBuf[SAMPLES_PER_FIELD];

enum class State
{
    NoGames, // nothing on the card
    Chooser,
    Game,
    Failed,
};
static State state = State::NoGames;
static bool sdOk = false;
static bool available[8]; // the disc of the game is on the card
static int navailable = 0;
static int running = -1;
static int discError = 0; // ldstream_open() error, or -1 when the file is missing
static uint32_t romsFound = 0;
static bool showSettings = false;
static uint32_t fps = 0;          // laserdisc pictures shown per second
static uint32_t picturesShown = 0;
static uint64_t fpsStartUs = 0;
static uint32_t lastVsyncUs = 0;

// ---------------------------------------------------------------------------
// Settings menu wiring.
//
// Positional, indexed by MenuSettingsIndex - append only, never reorder.
// 1 = shown, 0 = hidden, -1 = never shown. 0 and -1 differ only for Exit, Save/
// Restore state and Reset, which the in-game menu shows unless they are -1.
// C++ designated initializers may not skip members, so every entry up to the
// last one used is listed.
//
// Two tables: with several games on the card "Quit game" returns to the
// carousel; with one there is nothing to quit to.
// ---------------------------------------------------------------------------
#define LD_VISIBILITY(canQuit) { \
    [MOPT_EXIT_GAME] = (canQuit) ? 1 : -1, \
    [MOPT_RESET_GAME] = 1, \
    [MOPT_REBOOT_TO_LOADER] = BOOTLOADER_BUILD, \
    [MOPT_SAVE_RESTORE_STATE] = -1, \
    [MOPT_SCREENMODE] = 1, \
    [MOPT_SCANLINES] = 0, \
    [MOPT_SCANLINE_TYPE] = HSTX, \
    [MOPT_FPS_OVERLAY] = 1, \
    [MOPT_AUDIO_ENABLE] = 1, \
    [MOPT_FRAMESKIP] = 0, \
    [MOPT_DISPLAY_MODE] = HSTX && ENABLEDVI, \
    [MOPT_EXTERNAL_AUDIO] = EXT_AUDIO_IS_ENABLED, \
    [MOPT_FONT_COLOR] = 0, \
    [MOPT_FONT_BACK_COLOR] = 0, \
    [MOPT_FRUITJAM_VUMETER] = ENABLE_VU_METER, \
    [MOPT_VOLUME_CONTROL] = FRENS_VOLUME_CONTROL, \
    [MOPT_DMG_PALETTE] = 0, \
    [MOPT_BORDER_MODE] = 0, \
    [MOPT_RAPID_FIRE_ON_A] = 0, \
    [MOPT_RAPID_FIRE_ON_B] = 0, \
    [MOPT_AUTO_INSERT_FDS_DISK_A] = 0, \
    [MOPT_AUTO_SWAP_FDS_DISK] = 0, \
    [MOPT_FDS_DISK_SWAP] = 0, \
    [MOPT_OVERCLOCK] = 0, \
    [MOPT_FM_AUDIO] = 0, \
    [MOPT_ENTER_BOOTSEL_MODE] = 1, \
    [MOPT_CONTROLLER_TEST] = 1, \
    [MOPT_RECENT_GAMES] = 0, \
    [MOPT_USB_DRIVE_MODE] = 0, \
    [MOPT_CASSETTE] = 0, \
    [MOPT_DISK] = 0, \
    [MOPT_SERIAL_KEYBOARD] = 0, \
    [MOPT_SPRITE_LIMIT] = 0, \
    [MOPT_MENU_OVERSCAN] = 0, \
    [MOPT_GENESIS_PAD] = 0, \
    [MOPT_NES_PALETTE] = 0, \
    [MOPT_BUTTON_LAYOUT] = 0, \
    [MOPT_TATE_MODE] = 0, \
    }
int8_t g_settings_visibility_quit[MOPT_COUNT] = LD_VISIBILITY(1);
int8_t g_settings_visibility_one[MOPT_COUNT] = LD_VISIBILITY(0);

// The 8:7 modes stretch NES pixels; the laserdisc picture is 4:3 at 320x240,
// so only the 1:1 modes are offered.
const uint8_t g_available_screen_modes_ld[] = {
    0, // SCANLINE_8_7
    0, // NOSCANLINE_8_7
    1, // SCANLINE_1_1
    1, // NOSCANLINE_1_1
};

// ---------------------------------------------------------------------------
// Framebuffer access: the one place the two video back-ends differ.
// Both are a contiguous 320x240 16-bit buffer, RGB555 on HSTX and RGB444 on
// PicoDVI.
// ---------------------------------------------------------------------------
static inline uint16_t *fbLine(int line)
{
#if HSTX
    return hstx_getlineFromFramebuffer(line);
#else
    return &Frens::framebuffer[line * SCREENWIDTH];
#endif
}

static inline uint16_t rgb(uint8_t r, uint8_t g, uint8_t b)
{
    return FRENS_RGB(r, g, b); // RGB555 (HDMI, LCD) or RGB444 (PicoDVI)
}

static inline uint32_t frameCounter()
{
    return Frens::Video::frameCount();
}

// ---------------------------------------------------------------------------
// Text on the framebuffer, for the error screen and the FPS overlay. pico_shared's
// putText() only works inside its own menus, but the 8x8 font is exported.
// ---------------------------------------------------------------------------
static void screenClear(uint16_t bg)
{
    for (int y = 0; y < SCREENHEIGHT; y++)
    {
        uint16_t *dst = fbLine(y);
        for (int x = 0; x < SCREENWIDTH; x++)
            dst[x] = bg;
    }
}

// col/row in 8x8 cells of the 40x30 screen; col < 0 centres the text.
static void screenText(int col, int row, const char *s, uint16_t fg, uint16_t bg)
{
    const int cols = SCREENWIDTH / FONT_CHAR_WIDTH;
    const int len = (int)strlen(s);
    if (row < 0 || row >= SCREENHEIGHT / FONT_CHAR_HEIGHT)
        return;
    if (col < 0)
        col = (len < cols) ? (cols - len) / 2 : 0;
    for (int i = 0; i < len && col + i < cols; i++)
    {
        char c = s[i];
        if (c < FONT_FIRST_ASCII || c >= FONT_FIRST_ASCII + FONT_N_CHARS)
            c = ' ';
        for (int line = 0; line < FONT_CHAR_HEIGHT; line++)
        {
            uint16_t *dst = fbLine(row * FONT_CHAR_HEIGHT + line) + (col + i) * FONT_CHAR_WIDTH;
            // leftmost pixel in the low bit
            char slice = getcharslicefrom8x8font(c, line);
            for (int bit = 0; bit < FONT_CHAR_WIDTH; bit++, slice >>= 1)
                *dst++ = (slice & 1) ? fg : bg;
        }
    }
}

#define SCR_BG rgb(0, 0, 0)
#define SCR_FG rgb(200, 200, 200)
#define SCR_HI rgb(255, 64, 64)
#define SCR_FILE rgb(255, 255, 255)

// What to put on the card. With g: that game could not be started.
static void drawErrorScreen(const ld_game_t *g)
{
    char buf[48];
    int row = 1;

    screenClear(SCR_BG);
    screenText(-1, row++, PROGRAM, SCR_HI, SCR_BG);
    row++;
    if (!sdOk)
    {
        screenText(1, row, "No SD card found.", SCR_HI, SCR_BG);
        screenText(1, 27, "SELECT+START opens settings.", SCR_HI, SCR_BG);
        return;
    }
    if (g)
    {
        screenText(1, row++, g->title, SCR_FILE, SCR_BG);
        row++;
        const uint32_t all = ld_rom_mask(g, g->nsets > 1 ? dips[0] : 0);
        if (g->ext && !ld_ext)
        {
            screenText(1, row++, "This game needs a board with PSRAM", SCR_HI, SCR_BG);
            screenText(1, row++, "(2 MB or more).", SCR_HI, SCR_BG);
            screenText(1, 27, "Press START to continue.", SCR_HI, SCR_BG);
            return;
        }
        if (all & ~romsFound)
        {
            screenText(1, row++, "Its ROMs are missing:", SCR_HI, SCR_BG);
            for (int i = 0; i < g->nroms; i++)
                if (all & ~romsFound & (1u << i))
                {
                    snprintf(buf, sizeof(buf), "  %s", g->roms[i].name);
                    screenText(1, row++, buf, SCR_FILE, SCR_BG);
                }
            snprintf(buf, sizeof(buf), "Copy MAME's %s unchanged to", g->zip);
            screenText(1, row++, buf, SCR_FG, SCR_BG);
        }
        else if (discError)
        {
            if (discError < 0)
                snprintf(buf, sizeof(buf), "Its disc is missing:");
            else if (discError == 4)
                snprintf(buf, sizeof(buf), "Old disc file, convert it again:");
            else
                snprintf(buf, sizeof(buf), "Its disc cannot be used (%d):", discError);
            screenText(1, row++, buf, SCR_HI, SCR_BG);
        }
        snprintf(buf, sizeof(buf), "  " ROMROOT "/%s", g->folder);
        screenText(1, row++, buf, SCR_FILE, SCR_BG);
        screenText(1, 27, "Press START to continue.", SCR_HI, SCR_BG);
        return;
    }
    screenText(1, row++, "No game found on the card.", SCR_HI, SCR_BG);
    screenText(1, row++, "Each in its folder of " ROMROOT ":", SCR_FG, SCR_BG);
    row++;
    for (int i = 0; i < ld_ngames; i++)
    {
        // one line each: with three they ran off the bottom of the screen, over other data
        snprintf(buf, sizeof(buf), "%-8s %s + %s", ld_games[i]->folder, ld_games[i]->zip, ld_games[i]->disc);
        screenText(1, row++, buf, SCR_FILE, SCR_BG);
    }
    row++;
    screenText(1, row++, "The .pld is made on a PC by ld2pico", SCR_FG, SCR_BG);
    screenText(1, row++, "from the videos of Daphne.", SCR_FG, SCR_BG);
    screenText(1, 27, "SELECT+START opens settings.", SCR_HI, SCR_BG);
}

// ---------------------------------------------------------------------------
// ROM loading through FatFs
// ---------------------------------------------------------------------------
static int ffListDir(void *ctx, const char *dir, dl_dir_cb cb, void *arg)
{
    (void)ctx;
    DIR *d = (DIR *)Frens::f_malloc(sizeof(DIR));
    FILINFO *fno = (FILINFO *)Frens::f_malloc(sizeof(FILINFO));
    int ok = 0;
    if (d && fno && f_opendir(d, dir) == FR_OK)
    {
        ok = 1;
        while (f_readdir(d, fno) == FR_OK && fno->fname[0])
            cb(arg, fno->fname, (uint32_t)fno->fsize, (fno->fattrib & AM_DIR) ? 1 : 0);
        f_closedir(d);
    }
    Frens::f_free(fno);
    Frens::f_free(d);
    return ok;
}

static void *ffOpen(void *ctx, const char *path)
{
    (void)ctx;
    FIL *fil = (FIL *)Frens::f_malloc(sizeof(FIL));
    if (fil && f_open(fil, path, FA_READ) == FR_OK)
        return fil;
    Frens::f_free(fil);
    return nullptr;
}

static uint32_t ffSize(void *ctx, void *file)
{
    (void)ctx;
    return (uint32_t)f_size((FIL *)file);
}

static int ffReadAt(void *ctx, void *file, uint32_t ofs, void *buf, uint32_t len)
{
    (void)ctx;
    UINT br = 0;
    if (f_lseek((FIL *)file, ofs) != FR_OK || f_read((FIL *)file, buf, len, &br) != FR_OK)
        return -1;
    return (int)br;
}

static void ffClose(void *ctx, void *file)
{
    (void)ctx;
    f_close((FIL *)file);
    Frens::f_free(file);
}

static void gamePath(char *buf, size_t n, const ld_game_t *g, const char *file)
{
    snprintf(buf, n, ROMROOT "/%s%s%s", g->folder, file ? "/" : "", file ? file : "");
}

static bool loadRoms(const ld_game_t *g)
{
    const dl_io_t io = {nullptr, ffListDir, ffOpen, ffSize, ffReadAt, ffClose};
    const int set = g->nsets > 1 ? dips[0] : 0;
    char dir[64];
    gamePath(dir, sizeof(dir), g, nullptr);
#if PICO_RP2350 && PSRAM_CS_PIN
    if (g->ext && !ld_ext && Frens::isPsramEnabled())
        ld_ext = (uint8_t *)Frens::f_malloc(LD_EXT_MAX); // kept from game to game
#endif
    if (g->ext && ld_ext)
        memset(ld_ext, 0, g->ext);
    romsFound = ld_romload(g, set, gameMem, &io, dir, 0);
    const uint32_t all = ld_rom_mask(g, set);
    return !(all & ~romsFound);
}

// ---------------------------------------------------------------------------
// The laserdisc file. The decoder reads whole sectors at sector offsets; FatFs
// reads those straight into the buffer, several sectors per command. The
// pictures and the sound are read through two handles, so that each moves
// forward on its own and f_lseek is rarely more than a check.
// ---------------------------------------------------------------------------
static int discRead(void *ctx, uint32_t ofs, void *dst, uint32_t len)
{
    FIL *f = (FIL *)ctx;
    if (f_tell(f) != ofs && f_lseek(f, ofs) != FR_OK)
        return -1;
    UINT br = 0;
    if (f_read(f, dst, len, &br) != FR_OK)
        return -1;
    return (int)br;
}

static uint8_t *discRing = nullptr; // in PSRAM; kept from game to game
static bool discOpen = false;

static void closeDisc()
{
    if (!discOpen)
        return;
    ldstream_close(&disc);
    f_close(&discAudio);
    f_close(&discFile);
    discOpen = false;
}

static bool openDisc(const ld_game_t *g)
{
    char path[64];
    closeDisc();
    gamePath(path, sizeof(path), g, g->disc);
    if (f_open(&discFile, path, FA_READ) != FR_OK)
    {
        discError = -1;
        printf("%s: not found\n", path);
        return false;
    }
    if (f_open(&discAudio, path, FA_READ) != FR_OK)
    {
        discError = 1;
        f_close(&discFile);
        return false;
    }
    // where the file's clusters are; a badly scattered file does without
    static DWORD map[256];
    map[0] = sizeof(map) / sizeof(map[0]);
    discFile.cltbl = map;
    discFile.cltbl = f_lseek(&discFile, CREATE_LINKMAP) == FR_OK ? map : nullptr;
    discAudio.cltbl = discFile.cltbl;
    const ldstream_io_t io = {discRead, &discFile, &discAudio};
    uint32_t ringSize = DISC_BUFFER;
#if PICO_RP2350 && PSRAM_CS_PIN
    if (Frens::isPsramEnabled())
    {
        ringSize = DISC_BUFFER_PSRAM;
        if (!discRing)
            discRing = (uint8_t *)Frens::f_malloc(ringSize);
    }
#endif
    discError = ldstream_open(&disc, &io, (uint32_t)f_size(&discFile), discRing, ringSize, DISC_AUDIO_BUFFER, picture,
                              SAMPLES_PER_FIELD);
    if (discError)
    {
        printf("%s: cannot use it (error %d)\n", path, discError);
        ldstream_close(&disc);
        f_close(&discAudio);
        f_close(&discFile);
        return false;
    }
    discOpen = true;
    disc.read_chunk = DISC_READ_CHUNK;
    printf("%s: pictures %lu-%lu, %lu keys, %s, read-ahead %lu KB%s\n", path,
           (unsigned long)ldstream_first_frame(&disc), (unsigned long)ldstream_last_frame(&disc),
           (unsigned long)disc.hdr.key_count, disc.hdr.tool, (unsigned long)(ringSize >> 10),
           discRing ? " in PSRAM" : "");
    return true;
}

#if DL_SD_FAST_HZ
static uint32_t sdSlowHz = 0;
static void sdClockFast()
{
#if defined(SDCARD_SPI)
    // only when the card is on the SPI block; boards with PIO SPI leave it off
    if (spi_get_hw(SDCARD_SPI)->cr1 & SPI_SSPCR1_SSE_BITS)
    {
        sdSlowHz = spi_get_baudrate(SDCARD_SPI);
        spi_set_baudrate(SDCARD_SPI, DL_SD_FAST_HZ);
        printf("SD clock %lu -> %lu Hz\n", (unsigned long)sdSlowHz, (unsigned long)spi_get_baudrate(SDCARD_SPI));
    }
#endif
}

// back to the original clock after repeated checksum errors
static void sdClockCheck()
{
    static uint32_t errors = 0;
    if (sdSlowHz && disc.checksum_errors != errors)
    {
        errors = disc.checksum_errors;
        if (errors >= 3)
        {
            spi_set_baudrate(SDCARD_SPI, sdSlowHz);
            printf("SD: %lu checksum errors, clock back to %lu Hz\n", (unsigned long)errors, (unsigned long)sdSlowHz);
            sdSlowHz = 0;
        }
    }
}
#endif

// ---------------------------------------------------------------------------
// Audio: one field of mono samples to whichever sink is active.
//
// The field's 735 samples are made in one go, after the field has run. Pushed
// as a burst into a sink with nothing queued in front of it, the sink would
// run dry just before the next burst arrives: a buzz at the frame rate. So
// the PicoDVI and I2S rings keep a cushion of AUDIO_CUSHION samples queued in
// front of each burst, refilled with silence once when the sink has drained,
// and trimmed by one sample per field when the level drifts more than
// AUDIO_TRIM_BAND away from it. The HSTX data-island queue manages its own
// level and is fed as it is. (As in pico-mooncresta.)
// ---------------------------------------------------------------------------
#define AUDIO_CUSHION 512   // ~12 ms
#define AUDIO_TRIM_BAND 192 // drift tolerated before a field is trimmed

static inline int16_t applyGain(int x, int gainQ8)
{
    int32_t v = (x * gainQ8) >> 8;
    if (v > 32767)
        v = 32767;
    else if (v < -32768)
        v = -32768;
    return (int16_t)v;
}

// The two ring sinks: the I2S DAC (ext) or, on PicoDVI, the HDMI audio ring.
static inline int ringQueued(bool ext)
{
#if EXT_AUDIO_IS_ENABLED
    if (ext)
        return I2S_AUDIO_RING_SIZE - 1 - EXT_AUDIO_GET_FREE();
#endif
#if !HSTX
    return (int)dvi_->getAudioRingBuffer().getFullReadableSize();
#else
    return 0;
#endif
}

static inline void ringPut(bool ext, int16_t s)
{
#if EXT_AUDIO_IS_ENABLED
    if (ext)
    {
        EXT_AUDIO_ENQUEUE_SAMPLE(s, s);
        return;
    }
#endif
#if !HSTX
    auto &ring = dvi_->getAudioRingBuffer();
    if (ring.getWritableSize() == 0)
        return; // full: dropped
    *ring.getWritePointer() = {s, s};
    ring.advanceWritePointer(1);
#endif
}

static void __noinline __not_in_flash_func(pushAudio)(const int16_t *buf, int n)
{
    const bool mute = !settings.flags.audioEnabled;

#if EXT_AUDIO_IS_ENABLED
#if HSTX
    const bool ext = settings.flags.useExtAudio || Frens::isHeadPhoneJackConnected();
#else
    const bool ext = settings.flags.useExtAudio;
#endif
#else
    const bool ext = false;
#endif

#if HSTX
    if (!ext)
    {
        for (int i = 0; i < n; i++)
        {
            int16_t s = mute ? 0 : buf[i];
#if ENABLE_VU_METER
            if (settings.flags.enableVUMeter)
                addSampleToVUMeter(s);
#endif
            int16_t g = applyGain(s, DVI_AUDIO_GAIN_Q8);
            hstx_push_audio_sample(g, g);
        }
        return;
    }
#endif

    // the cushion and the drift trim, see above
    const int queued = ringQueued(ext);
    int repeat = 0;
    if (queued < AUDIO_CUSHION / 4)
    {
        for (int i = queued; i < AUDIO_CUSHION; i++)
            ringPut(ext, 0);
    }
    else if (queued > AUDIO_CUSHION + AUDIO_TRIM_BAND)
    {
        n--;
    }
    else if (queued < AUDIO_CUSHION - AUDIO_TRIM_BAND)
    {
        repeat = 1;
    }

    int16_t s = 0;
    for (int i = 0; i < n; i++)
    {
        s = mute ? 0 : buf[i];
#if ENABLE_VU_METER
        if (settings.flags.enableVUMeter)
            addSampleToVUMeter(s);
#endif
        ringPut(ext, applyGain(s, ext ? EXT_AUDIO_GAIN_Q8 : DVI_AUDIO_GAIN_Q8));
    }
    if (repeat)
        ringPut(ext, applyGain(s, ext ? EXT_AUDIO_GAIN_Q8 : DVI_AUDIO_GAIN_Q8));
}

// ---------------------------------------------------------------------------
// Video: the laserdisc picture is a 320x240 buffer of palette indices; it is
// copied to the framebuffer through a 256-entry table of display colours when
// the player shows a new picture. That happens right after the frame pace
// returns, at the start of output VBLANK, so the single-buffered framebuffer
// is rewritten ahead of scan-out (the copy takes well under a millisecond).
//
// What the board draws goes over it, row by row. It may change while the buffer
// already holds a part of the next picture: then what is new is drawn at once,
// and what is gone goes with the next picture, a thirtieth of a second later.
// ---------------------------------------------------------------------------
static uint16_t lut[256];
#if !HSTX
// PicoDVI shows 4 bits per colour, the palette has 5. The fifth is shown by
// mixing the two nearest shades in a checkerboard: lut2 is the other half.
static uint16_t lut2[256];
#endif
static uint32_t lutSerial = 0xffffffff;
static uint32_t shownSerial = 0xffffffff;
static uint32_t overlaySerial = 0; // what is on the screen
static uint16_t overlayLut[32];
static bool screenBlank = false;
static bool repaint = false; // the screen was drawn over (settings menu)
static bool fpsShown = false;

static inline void overlayLine(int y)
{
    uint8_t row[PLD_WIDTH];
    if (!game->overlay(y, row))
        return;
    uint16_t *dst = fbLine(y);
    for (int x = 0; x < PLD_WIDTH; x++)
        if (row[x])
            dst[x] = overlayLut[row[x]];
}

// The picture, or black, with the overlay
static void __noinline __not_in_flash_func(blit)(bool black)
{
    for (int y = 0; y < PLD_HEIGHT; y++)
    {
        const uint32_t *src = (const uint32_t *)(picture + y * PLD_WIDTH);
        uint16_t *dst = fbLine(y);
#if HSTX
        const uint16_t *a = lut, *b = lut;
#else
        const uint16_t *a = y & 1 ? lut2 : lut, *b = y & 1 ? lut : lut2;
#endif
        if (black)
            for (int x = 0; x < PLD_WIDTH; x++)
                dst[x] = 0;
        else
            for (int x = 0; x < PLD_WIDTH / 4; x++)
            {
                const uint32_t p = src[x];
                dst[0] = a[p & 0xff];
                dst[1] = b[(p >> 8) & 0xff];
                dst[2] = a[(p >> 16) & 0xff];
                dst[3] = b[p >> 24];
                dst += 4;
            }
        overlayLine(y);
    }
}

static void buildLut()
{
    for (int i = 0; i < 256; i++)
    {
        const uint16_t v = disc.palette[i]; // RGB555
#if HSTX
        lut[i] = v;
#else
        lut[i] = (uint16_t)((((v >> 11) & 0x0f) << 8) | (((v >> 6) & 0x0f) << 4) | ((v >> 1) & 0x0f));
        // each channel rounded up instead, 15 at most
        auto up = [](unsigned c) { const unsigned u = ((c & 31) + 1) >> 1; return u > 15 ? 15u : u; };
        lut2[i] = (uint16_t)((up(v >> 10) << 8) | (up(v >> 5) << 4) | up(v));
#endif
    }
    lutSerial = disc.palette_serial;
}

static void buildOverlayLut()
{
    for (int i = 0; i < 32; i++)
    {
        auto up = [](unsigned c) { return (uint8_t)(c > 247 ? 255 : c + 8); }; // to the nearest of 16
        const uint8_t *c = ld_overlay_rgb[i];
        overlayLut[i] = HSTX ? rgb(c[0], c[1], c[2]) : rgb(up(c[0]), up(c[1]), up(c[2]));
    }
}

// The picture buffer still holds what is on the screen.
static inline bool pictureOnScreen()
{
    return disc.buf_frame != LDS_NONE && disc.pic_serial == shownSerial && lutSerial == disc.palette_serial;
}

static int overlayWaits = 0; // fields that what lies over the picture has waited for the next one

static void __noinline __not_in_flash_func(presentFrame)()
{
    const uint32_t serial = ld_overlay_serial;
    const bool newOverlay = serial != overlaySerial;
    const bool due = ldstream_picture_due(&disc, ldp_display_frame(&ld_player));
    if (due)
        overlayWaits = 0;

    if (due && lutSerial != disc.palette_serial)
        buildLut();
    if (newOverlay)
        buildOverlayLut();
    if (ld_player.state == LDP_PARKED || ld_blank)
    {
        // every other field is enough for what changes all the time
        static uint32_t blankAt = 0;
        const uint32_t field = frameCounter();
        if (!screenBlank || repaint || (newOverlay && (!game->with_picture || field - blankAt >= 2)))
        {
            blankAt = field;
            blit(true);
            overlaySerial = serial;
            screenBlank = true;
        }
        if (due)
            shownSerial = disc.pic_serial;
    }
    else if (due)
    {
        if (disc.pic_serial != shownSerial || repaint || screenBlank || newOverlay)
        {
            blit(false);
            overlaySerial = serial;
            shownSerial = disc.pic_serial;
            screenBlank = false;
        }
    }
    else if (repaint || screenBlank || newOverlay)
    {
        if (pictureOnScreen())
        {
            blit(false);
            overlaySerial = serial;
            screenBlank = false;
        }
        else if (game->with_picture && !repaint && !screenBlank && ld_player.state == LDP_PLAYING && ++overlayWaits < 4)
            return; // the next picture brings it along
        else if (repaint)
            blit(true); // after the menu, until the next picture
        else
        {
            static uint32_t added = 0;
            if (added != serial)
                for (int y = 0; y < PLD_HEIGHT; y++)
                    overlayLine(y);
            added = serial;
        }
    }
    if (due)
    {
        ldstream_picture_shown(&disc);
        picturesShown++;
    }
    repaint = false;

    const bool showFps = settings.flags.displayFrameRate;
    if (showFps)
    {
        char s[3] = {(char)('0' + (fps / 10) % 10), (char)('0' + fps % 10), 0};
        screenText(38, 0, s, rgb(255, 255, 255), rgb(0, 0, 0));
        fpsShown = true;
    }
    else if (fpsShown)
    {
        repaint = true; // the next frame paints over the counter
        fpsShown = false;
    }
}

// ---------------------------------------------------------------------------
// Input
// ---------------------------------------------------------------------------

// One GPIO port's pad in io::GamePadState button bits; see pico-outrun's
// nespadGameBits() for why the pad type is read as "SNES or not".
static uint32_t nespadGameBits(uint16_t n, uint8_t type)
{
    typedef io::GamePadState::Button B;
    uint32_t b = 0;
    if (n & (1u << 2)) b |= B::SELECT;
    if (n & (1u << 3)) b |= B::START;
    if (n & (1u << 4)) b |= B::UP;
    if (n & (1u << 5)) b |= B::DOWN;
    if (n & (1u << 6)) b |= B::LEFT;
    if (n & (1u << 7)) b |= B::RIGHT;
    if (type != NESPAD_TYPE_SNES)
    {
        if (n & (1u << 0)) b |= B::A;
        if (n & (1u << 1)) b |= B::B;
    }
    else
    {
        if (n & (1u << 0)) b |= B::B;
        if (n & (1u << 1)) b |= B::Y;
        if (n & (1u << 8)) b |= B::A;
        if (n & (1u << 9)) b |= B::X;
    }
    return b;
}

// Every pad source merged into one: two players take turns on the same controls.
static uint32_t readPads(uint16_t wii, uint32_t *pad2)
{
    typedef io::GamePadState::Button B;
    uint32_t b = 0;
    auto &gp = io::getCurrentGamePadState(0);
    if (gp.connected)
        b |= gp.buttons;
    auto &gp2 = io::getCurrentGamePadState(1);
    *pad2 = gp2.connected ? gp2.buttons : 0;
#if NES_PIN_CLK != -1
    b |= nespadGameBits(nespad_states_ext[0], nespad_padtype[0]);
#endif
#if NES_PIN_CLK_1 != -1
    b |= nespadGameBits(nespad_states_ext[1], nespad_padtype[1]);
#endif
    if (wii & (1u << 0)) b |= B::A;
    if (wii & (1u << 1)) b |= B::B;
    if (wii & (1u << 2)) b |= B::SELECT;
    if (wii & (1u << 3)) b |= B::START;
    if (wii & (1u << 4)) b |= B::UP;
    if (wii & (1u << 5)) b |= B::DOWN;
    if (wii & (1u << 6)) b |= B::LEFT;
    if (wii & (1u << 7)) b |= B::RIGHT;
    if (wii & (1u << 8)) b |= B::X;
    if (wii & (1u << 9)) b |= B::Y;
    return b;
}

// Maps the pad onto the cabinet:
//   d-pad       joystick        A, X         button 1
//   SELECT      coin            B, Y         button 2, or 1 in games with one
//   START       1 player        SELECT+UP    2 players, or START on a second pad
//   SELECT+DOWN the service switch
//   START+A     frame rate display on/off
//
// SELECT doubles as the modifier of SELECT+START (settings menu) and the other
// combinations, so the coin is inserted when SELECT is released, and only if
// no other button was pressed while it was held; as many coins as a credit
// takes. Each is held for 14 fields and released for 20.
static bool selectUsedAsModifier = false;
static uint32_t prevButtons = 0;
static int coinFields = 0;

#define COIN_ON 14
#define COIN_PERIOD 34

// Forget the buttons seen before the settings menu opened: its SELECT+START
// never reaches mapInputs(), so the SELECT release afterwards would otherwise
// insert a coin.
static void resetInputs()
{
    selectUsedAsModifier = false;
    prevButtons = 0;
    coinFields = 0;
}

static uint16_t mapInputs(uint32_t buttons, uint32_t pad2)
{
    typedef io::GamePadState::Button B;
    const uint32_t pushed = buttons & ~prevButtons;

    if ((buttons & B::START) && (pushed & B::A))
        settings.flags.displayFrameRate = !settings.flags.displayFrameRate;

    if (buttons & B::SELECT)
    {
        if (buttons & ~(uint32_t)B::SELECT)
            selectUsedAsModifier = true;
    }
    else if (prevButtons & B::SELECT)
    {
        if (!selectUsedAsModifier && coinFields < 4 * COIN_PERIOD * game->coins)
            coinFields += COIN_PERIOD * game->coins;
        selectUsedAsModifier = false;
    }
    prevButtons = buttons;

    uint16_t in = 0;
    if (coinFields > 0)
    {
        if ((coinFields - 1) % COIN_PERIOD >= COIN_PERIOD - COIN_ON)
            in |= LD_COIN;
        coinFields--;
    }
    if (pad2 & B::START)
        in |= LD_START2;
    if (buttons & B::SELECT)
    {
        if (buttons & B::UP)
            in |= LD_START2;
        if (buttons & B::DOWN)
            in |= LD_SERVICE;
        return in; // a modifier combination, not game input
    }

    if (buttons & B::START)
        in |= LD_START1;
    if (buttons & B::UP)
        in |= LD_UP;
    if (buttons & B::DOWN)
        in |= LD_DOWN;
    if (buttons & B::LEFT)
        in |= LD_LEFT;
    if (buttons & B::RIGHT)
        in |= LD_RIGHT;
    if ((buttons & B::X) || ((buttons & B::A) && !(buttons & B::START)))
        in |= LD_B1;
    if (buttons & (B::B | B::Y))
        in |= LD_B2;
    return in;
}

// ---------------------------------------------------------------------------
// Wii Classic controller (I2C), as in pico-mooncresta: started before the
// game and retried about once a second while no pad answers.
// ---------------------------------------------------------------------------
#if WII_PIN_SDA >= 0 and WII_PIN_SCL >= 0
static void wiipadPoll()
{
    static int frames = 0;
    if (wiipad_is_connected() || ++frames < 60)
        return;
    frames = 0;
    wiipad_begin();
}
#endif

// ---------------------------------------------------------------------------
// Frame pacing, on the display's frame counter (both back-ends; see
// pico-mooncresta for why PicoDVI cannot use PaceFrames60fps()). The wait is
// spent on the laserdisc: reading and decoding pictures and sound, one step at
// a time, while there is time left before the next frame.
//
// SD reads are polled, so a read takes as long as the transfer. Each read is
// given only as many bytes as fit in the time left, at the speed the card has
// shown in the reads so far (bytes per microsecond, Q8, smoothed).
// ---------------------------------------------------------------------------
static uint32_t sdRateQ8 = 256;   // 1 byte/us to start with
static uint32_t missedFrames = 0; // frames the loop was too late for

static void __noinline __not_in_flash_func(paceFrame)(bool init)
{
    static uint32_t last = 0;
    uint32_t now = frameCounter();
    if (!init)
    {
        const bool playing = ld_player.state == LDP_PLAYING;
        const bool stream = state == State::Game;
        while (now == last)
        {
            const uint32_t t0 = time_us_32();
            const int32_t left = (int32_t)(FRAME_US - STREAM_MARGIN_US) - (int32_t)(t0 - lastVsyncUs);
            if (stream && left > 300)
            {
                uint32_t allow = (uint32_t)(((uint64_t)left * sdRateQ8) >> 8);
                const uint32_t before = disc.bytes_read;
                if (ldstream_step(&disc, ldp_display_frame(&ld_player), playing, allow))
                {
                    const uint32_t bytes = disc.bytes_read - before;
                    const uint32_t us = time_us_32() - t0;
                    if (bytes >= 512 && us > 0)
                    {
                        uint32_t rate = (uint32_t)(((uint64_t)bytes << 8) / us);
                        sdRateQ8 = (sdRateQ8 * 7 + rate) / 8;
                    }
                    now = frameCounter();
                    continue;
                }
            }
            __compiler_memory_barrier(); // the counter is advanced by core1
            now = frameCounter();
        }
        if (now - last > 1)
            missedFrames += now - last - 1;
    }
    last = now;
    lastVsyncUs = time_us_32();
}

// ---------------------------------------------------------------------------
// The options of a game: rows of the settings menu while it runs
// (menuSetEmulatorOptions in menu.h), kept in SAVEDIR/<folder>.DIP, a line
// each: "Lives=2", the choice counted from 0. A change restarts the game. What
// the board keeps with a battery is in <folder>.NV.
// ---------------------------------------------------------------------------
static bool dipsChanged = false;
static MenuEmulatorOption dipOptions[LD_MAX_DIPS];

static UINT saveFile(const ld_game_t *g, const char *ext, void *data, UINT n, bool write)
{
    char path[48];
    UINT done = 0;
    if (!sdOk)
        return 0;
    snprintf(path, sizeof(path), SAVEDIR "/%s.%s", g->folder, ext);
    if (write)
    {
        f_mkdir("/SAVES");
        f_mkdir(SAVEDIR);
    }
    FIL *fil = (FIL *)Frens::f_malloc(sizeof(FIL));
    if (fil && f_open(fil, path, write ? FA_WRITE | FA_CREATE_ALWAYS : FA_READ) == FR_OK)
    {
        if ((write ? f_write(fil, data, n, &done) : f_read(fil, data, n, &done)) != FR_OK)
            done = 0;
        f_close(fil);
    }
    Frens::f_free(fil);
    return done;
}

static void saveDips()
{
    char text[256];
    int n = 0;
    for (int k = 0; k < game->ndips; k++)
        n += snprintf(text + n, sizeof(text) - n, "%s=%d\n", game->dips[k].label, dips[k]);
    saveFile(game, "DIP", text, n, true);
}

static void loadDips(const ld_game_t *g)
{
    char text[256];
    for (int k = 0; k < g->ndips; k++)
        dips[k] = g->dips[k].def;
    text[saveFile(g, "DIP", text, sizeof(text) - 1, false)] = 0;
    for (char *line = strtok(text, "\r\n"); line; line = strtok(nullptr, "\r\n"))
        if (char *p = strrchr(line, '='))
        {
            *p++ = 0;
            for (int k = 0; k < g->ndips; k++)
                if (!strcmp(line, g->dips[k].label) && atoi(p) >= 0 && atoi(p) < g->dips[k].count)
                    dips[k] = (uint8_t)atoi(p);
        }
}

static void nvram(bool save)
{
    uint32_t n;
    if (!game || !game->nvram)
        return;
    uint8_t *d = game->nvram(&n);
    saveFile(game, "NV", d, n, save);
}

// Now and then, while no picture runs: what has changed since it was last
// saved, and not since the last look, so that a table being written is not
// saved half way.
static uint32_t nvSaved = 0, nvSeen = 0;

static uint32_t nvSum()
{
    uint32_t n, sum = 2166136261u;
    const uint8_t *d = game->nvram(&n);
    for (uint32_t i = 0; i < n; i++)
        sum = (sum ^ d[i]) * 16777619u;
    return sum;
}

static void nvramPoll()
{
    static int fields = 0;
    if (!game->nvram || ++fields < 120)
        return;
    fields = 0;
    const uint32_t sum = nvSum();
    if (sum != nvSaved && sum == nvSeen && ld_player.state != LDP_PLAYING)
    {
        nvram(true);
        nvSaved = sum;
    }
    nvSeen = sum;
}

template <int K>
static int dipGet()
{
    return dips[K];
}
// Called for every row on SAVE, in order; the file is written at the last one.
template <int K>
static void dipSet(int choice)
{
    if (dips[K] != choice)
    {
        dips[K] = (uint8_t)choice;
        dipsChanged = true;
    }
    if (K == game->ndips - 1 && dipsChanged)
        saveDips();
}
static int (*const dipGets[LD_MAX_DIPS])(void) = {dipGet<0>, dipGet<1>, dipGet<2>, dipGet<3>,
                                                  dipGet<4>, dipGet<5>, dipGet<6>, dipGet<7>};
static void (*const dipSets[LD_MAX_DIPS])(int) = {dipSet<0>, dipSet<1>, dipSet<2>, dipSet<3>,
                                                  dipSet<4>, dipSet<5>, dipSet<6>, dipSet<7>};

// ---------------------------------------------------------------------------
// The carousel of the games on the card (pico_shared), and starting one
// ---------------------------------------------------------------------------
static bool carouselListed(int s) { return available[s]; }
static const uint16_t *const carouselPics[] = {CAROUSEL_ART_TABLE(CAROUSEL_PIC)};
static const uint16_t *carouselPicture(int s) { return carouselPics[s]; }
static const char *carouselTitle(int s) { return ld_games[s]->title; }
static const char *carouselSubtitle(int s) { return ld_games[s]->maker; }
static CarouselPort carousel = {PROGRAM, 0, 0, carouselListed, carouselPicture, carouselTitle, carouselSubtitle, fbLine};

static uint32_t carouselButtons(uint32_t p)
{
    typedef io::GamePadState::Button B;
    uint32_t b = 0;
    if (p & B::UP) b |= CAROUSEL_UP;
    if (p & B::DOWN) b |= CAROUSEL_DOWN;
    if (p & B::LEFT) b |= CAROUSEL_LEFT;
    if (p & B::RIGHT) b |= CAROUSEL_RIGHT;
    if (p & (B::A | B::START)) b |= CAROUSEL_PLAY;
    if (p & (B::B | B::X | B::Y | B::SELECT)) b |= CAROUSEL_OTHER;
    return b;
}

static void startGame(int s)
{
    const ld_game_t *g = ld_games[s];
    screenClear(SCR_BG);
    screenText(-1, 14, g->title, SCR_HI, SCR_BG);
    screenText(-1, 16, "Loading...", SCR_FG, SCR_BG);
    game = g;
    closeDisc(); // its buffers make room for unpacking the ROMs
    loadDips(g);
    if (!loadRoms(g) || !openDisc(g))
    {
        drawErrorScreen(g);
        state = State::Failed;
        return;
    }
    running = s;
    ld_blank = false;
    ldp_init(&ld_player, &disc, 0, 0);
    g->init(gameMem, dips, SAMPLERATE);
    nvram(false);
    if (g->nvram)
        nvSaved = nvSeen = nvSum();
    g->reset();
    buildOverlayLut();
    for (int k = 0; k < g->ndips; k++)
        dipOptions[k] = {g->dips[k].label, "Restarts the game", g->dips[k].count, g->dips[k].names, g->dips[k].def, dipGets[k], dipSets[k]};
    menuSetEmulatorOptions(dipOptions, g->ndips);
    dipsChanged = false;
    lutSerial = shownSerial = 0xffffffff;
    screenClear(SCR_BG);
    screenBlank = repaint = true;
    resetInputs();
    state = State::Game;
    printf("Started %s\n", g->title);
}

// The game from the start: its ROMs are read again, a game may have written
// over them.
static void restartGame()
{
    nvram(true);
    startGame(running);
}

static void enterChooser()
{
    closeDisc();
    finderBack();
    menuSetEmulatorOptions(nullptr, 0);
    int sel = running >= 0 ? running : 0;
    running = -1;
    game = nullptr;
    screenClear(SCR_BG);
    carousel.count = ld_ngames;
    carouselBegin(carousel, sel);
    state = State::Chooser;
}

static void enterGames()
{
    navailable = 0;
    int only = 0;
    for (int i = 0; i < ld_ngames; i++)
    {
        char path[64];
        FILINFO fno;
        gamePath(path, sizeof(path), ld_games[i], ld_games[i]->disc);
        available[i] = sdOk && f_stat(path, &fno) == FR_OK;
        if (available[i])
        {
            navailable++;
            only = i;
        }
    }
    if (const char *f = finderGame())
        for (int i = 0; i < ld_ngames; i++)
            if (available[i] && !strcmp(f, ld_games[i]->folder))
            {
                startGame(i);
                return;
            }
    finderBack();
    if (!navailable)
    {
        state = State::NoGames;
        drawErrorScreen(nullptr);
    }
    else if (navailable == 1)
        startGame(only);
    else
    {
        enterChooser();
#if FRENS_ATTRACT_APP
        if (Frens::attractActive())
        {
            int pick = (int)(Frens::time_us() % (uint32_t)navailable);
            for (int i = 0; i < ld_ngames; i++)
                if (available[i] && pick-- == 0)
                    carouselAttract(carousel, i);
        }
#endif
    }
}

// ---------------------------------------------------------------------------
// Once per frame
// ---------------------------------------------------------------------------
extern "C" uint8_t ld_font(int c, int line)
{
    return c < FONT_FIRST_ASCII || c >= FONT_FIRST_ASCII + FONT_N_CHARS ? 0 : (uint8_t)getcharslicefrom8x8font((char)c, line);
}

static void processPerFrame()
{
    paceFrame(false);

    if (state == State::Game)
        presentFrame();
    else if (state == State::Chooser)
        carouselRender(carousel); // ahead of the scan-out

    Frens::pollHeadPhoneJack();

#if ENABLE_VU_METER
    // Fruit Jam Button 2 toggles the VU meter, as in the sibling emulators.
    if (isVUMeterToggleButtonPressed())
    {
        settings.flags.enableVUMeter = !settings.flags.enableVUMeter;
        FrensSettings::savesettings();
        turnOffAllLeds();
    }
#endif

    nespad_read_start();
    Frens::blinkLed((frameCounter() >> 5) & 1);
#if FRENS_LCD_AUTO
    lcd_touch_mode(state == State::Game ? LCD_TOUCH_CROSS : LCD_TOUCH_MENU);
#endif
    nespad_read_finish();

    tuh_task();
    uint16_t wii = 0;
#if WII_PIN_SDA >= 0 and WII_PIN_SCL >= 0
    wiipadPoll();
    wii = wiipad_read(); // boards without the Wii port do not link wiipad at all
#endif

    uint32_t pad2 = 0;
    uint32_t buttons = readPads(wii, &pad2);

    if ((buttons & io::GamePadState::Button::SELECT) && (buttons & io::GamePadState::Button::START))
        showSettings = true;

    if (showSettings)
    {
        showSettings = false;
        resetInputs();
        if (state == State::Game)
            nvram(true);
        g_settings_visibility = state == State::Game && (navailable > 1 || finderActive()) ? g_settings_visibility_quit : g_settings_visibility_one;
        int rval = showSettingsMenu(true);

        // menu.cpp saves only down the SAVE path; `settings` only ever holds
        // committed values, so writing again can never persist a cancelled edit.
        FrensSettings::savesettings();
        scaleMode8_7_ = Frens::applyScreenMode(settings.screenMode);
        Frens::setVolume(settings.volumeLevel);

        // Without a game there is nothing to return to. Reboot, so files just
        // copied onto the card in USB drive mode are picked up.
        if (state == State::NoGames)
        {
            printf("Rebooting to look for the games again...\n");
            watchdog_reboot(0, 0, 0);
            while (true)
                tight_loop_contents();
        }
        if (state == State::Game)
        {
            if (rval == 3 && (navailable > 1 || finderActive())) // Quit game
                enterChooser();
            else if (rval == 5 || dipsChanged) // Reset Game
                restartGame();
        }
        else if (state == State::Chooser)
            carouselRedraw();
        else
            enterGames();
        repaint = true; // the menu drew over the whole screen
        paceFrame(true);
        return;
    }

    memset(audioBuf, 0, sizeof(audioBuf));
    if (state != State::Game)
    {
        pushAudio(audioBuf, SAMPLES_PER_FIELD);
        if (state == State::Chooser)
        {
            const int s = carouselFrame(carousel, carouselButtons(buttons));
            if (s >= 0)
            {
                startGame(s);
                paceFrame(true);
            }
        }
        else if (state == State::Failed && (buttons & io::GamePadState::Button::START))
        {
            running = -1;
            if (navailable > 1 || finderActive())
                enterChooser();
        }
        return;
    }

    game->field(mapInputs(buttons, pad2), audioBuf, SAMPLES_PER_FIELD);
    nvramPoll();
    if (ldp_audio_on(&ld_player))
        ldstream_audio_render(&disc, audioBuf, SAMPLES_PER_FIELD, game->disc_gain);
    pushAudio(audioBuf, SAMPLES_PER_FIELD);

#if DL_SD_FAST_HZ
    sdClockCheck();
#endif

    const uint64_t now = Frens::time_us();
    if (now - fpsStartUs >= 1000000)
    {
        fps = picturesShown;
        picturesShown = 0;
        fpsStartUs = now;
#ifdef DL_STATS
        printf("pictures/s %lu, decoded %lu, read %lu KB, SD %lu KB/s, seeks %lu, sound gaps %lu, "
               "missed frames %lu, checksum errors %lu\n",
               (unsigned long)fps, (unsigned long)disc.frames_decoded, (unsigned long)(disc.bytes_read >> 10),
               (unsigned long)((uint64_t)sdRateQ8 * 1000000u / (256u * 1024u)), (unsigned long)disc.seeks,
               (unsigned long)disc.audio_gaps, (unsigned long)missedFrames, (unsigned long)disc.checksum_errors);
#endif
    }
}

int main()
{
    launchReadMark();
    Frens::setClocksAndStartStdio(CPUFreqKHz, VREG_VOLTAGE_1_20);

    printf("==========================================================================================\n");
    printf(PROGRAM " %s\n", SWVERSION);
    printf("Build date: %s %s\n", __DATE__, __TIME__);
    printf("HW_CONFIG=%d  HSTX=%d  CPU freq: %lu kHz\n", HW_CONFIG, HSTX, (unsigned long)(clock_get_hz(clk_sys) / 1000));
    printf("==========================================================================================\n");

    FrensSettings::initSettings(FrensSettings::ARCADE);

    // No ROM is ever selected through the browser; the set is read below.
    char dummyRom[FF_MAX_LFN];
    dummyRom[0] = 0;
    sdOk = Frens::initAll(dummyRom, CPUFreqKHz, 0, 0, AUDIOBUFFERSIZE, false, true);

    if (sdOk)
    {
        // loadsettings() inside initAll resets every setting when
        // settings.currentDir does not exist. There is no ROM browser to
        // create it, so make it (FR_EXIST later on is fine) and load again.
        // The games' folders are made too, so the user sees where they go.
        f_mkdir("/roms");
        f_mkdir(ROMROOT);
        for (int i = 0; i < ld_ngames; i++)
        {
            char dir[64];
            gamePath(dir, sizeof(dir), ld_games[i], nullptr);
            f_mkdir(dir);
        }
        FrensSettings::loadsettings();
    }
    // All arcade games share /settings_ARC.dat and with it currentDir. Keep it
    // at /roms/arcade, which every arcade game creates: a game's own folder
    // would make the next game reset its settings when that folder is missing.
    strcpy(settings.currentDir, "/roms/arcade");
    g_settings_visibility = g_settings_visibility_one;
    g_available_screen_modes = g_available_screen_modes_ld;
    if (!g_available_screen_modes[static_cast<int>(settings.screenMode)])
        settings.screenMode = ScreenMode::NOSCANLINE_1_1;
    scaleMode8_7_ = Frens::applyScreenMode(settings.screenMode);
    // The saved volume, on the DAC or the PWM output (initAll() sets it as well).
    Frens::setVolume(settings.volumeLevel);

#if WII_PIN_SDA >= 0 and WII_PIN_SCL >= 0
    // after initAll(), so after the DAC: see wiipadPoll()
    if (!wiipad_is_connected())
        wiipad_begin();
#endif

#if DL_SD_FAST_HZ
    if (sdOk)
        sdClockFast();
#endif
    enterGames();
    paceFrame(true);
    fpsStartUs = Frens::time_us();
    while (true)
        processPerFrame();
}
