/*
 * Starting another program of the card without going through the loader's menu.
 *
 * pico-bootLoader runs the program that is in the application partition. When
 * the board restarts by watchdog_enable() it goes straight back into it (that is
 * how pico_shared's programs restart to copy a ROM into the flash). So the .uf2
 * is read into the PSRAM, a routine in the SRAM writes it over this program, and
 * the watchdog does the rest. The first sector goes last: if the power fails on
 * the way there is no program there, and the loader shows its menu.
 */
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <malloc.h>
#include "pico/stdlib.h"
#include "pico/multicore.h"
#include "hardware/dma.h"
#include "hardware/flash.h"
#include "hardware/structs/psm.h"
#include "hardware/structs/qmi.h"
#include "hardware/sync.h"
#include "hardware/watchdog.h"
#include "hardware/xip_cache.h"
#include "ff.h"
#include "lwmem/lwmem.h"
#include "FrensHelpers.h"
#include "launch.h"

#define APP_OFFSET 0x80000u // 0x10080000, as in the .uf2 files
#define UF2_FAMILY 0xe48bff59u

#if HSTX
extern "C" uint16_t *hstx_getlineFromFramebuffer(int scanline);
static uint32_t *pictureMemory() { return (uint32_t *)hstx_getlineFromFramebuffer(0); }
#else
static uint32_t *pictureMemory() { return (uint32_t *)Frens::framebuffer; }
#endif

struct uf2_block_t
{
    uint32_t magic0, magic1, flags, addr, size, no, blocks, family;
    uint8_t data[476];
    uint32_t end;
};
static uint32_t *sector; // in the SRAM
static bool marked = false, looked = false, active = false;

void launchReadMark()
{
    marked = watchdog_enable_caused_reboot();
    watchdog_hw->scratch[4] = 0; // initAll() would take it for a ROM picked in pico_shared's browser
}

const char *finderGame()
{
    static char rom[80];
    if (looked)
        return nullptr;
    looked = true;
    if (!marked)
    {
        f_unlink(ROMINFOFILE); // of another day
        return nullptr;
    }
    FIL *fil = (FIL *)Frens::f_malloc(sizeof(FIL));
    UINT br = 0;
    if (fil && f_open(fil, ROMINFOFILE, FA_READ) == FR_OK)
    {
        if (f_read(fil, rom, sizeof(rom) - 1, &br) != FR_OK)
            br = 0;
        f_close(fil);
    }
    Frens::f_free(fil);
    rom[br] = 0;
    for (char *p = rom; *p; p++)
        if (*p == '\r' || *p == '\n')
            *p = 0;
    const char *name = strrchr(rom, '/');
    if (strncmp(rom, "/roms/", 6) || !name || !name[1])
        return nullptr;
    active = true;
    return name + 1;
}

bool finderActive() { return active; }

void finderBack()
{
    if (!active)
        return;
    active = false;
    char path[64];
    snprintf(path, sizeof(path), "%s/%s", EMU_DIR, FINDER_NAME);
    const char *why = launchProgram(path, nullptr, nullptr);
    printf("No way back to the finder: %s\n", why);
}

// pico_shared: the way out to the loader's menu leads here first
extern "C" void frensLeaving() { finderBack(); }

// Nothing of the flash can be used from here on: neither code nor constants.
static void __noinline __not_in_flash_func(burn)(const volatile uint32_t *image, uint32_t sectors, uint32_t *sector)
{
    flash_range_erase(APP_OFFSET, sectors * FLASH_SECTOR_SIZE);
    for (uint32_t k = 1; k <= sectors; k++)
    {
        const uint32_t s = k == sectors ? 0 : k; // 1, 2 ... and 0
        const volatile uint32_t *p = image + s * (FLASH_SECTOR_SIZE / 4);
        volatile uint32_t *q = sector;
        for (uint32_t i = 0; i < FLASH_SECTOR_SIZE / 4; i++)
            q[i] = p[i];
        flash_range_program(APP_OFFSET + s * FLASH_SECTOR_SIZE, (const uint8_t *)sector, FLASH_SECTOR_SIZE);
    }
    // watchdog_enable(), which is in the flash
    watchdog_hw->scratch[4] = 0x6ab73121; // WATCHDOG_NON_REBOOT_MAGIC
    hw_clear_bits(&watchdog_hw->ctrl, WATCHDOG_CTRL_ENABLE_BITS);
    hw_set_bits(&psm_hw->wdsel, PSM_WDSEL_BITS & ~(PSM_WDSEL_ROSC_BITS | PSM_WDSEL_XOSC_BITS));
    hw_clear_bits(&watchdog_hw->ctrl, WATCHDOG_CTRL_PAUSE_DBG0_BITS | WATCHDOG_CTRL_PAUSE_DBG1_BITS | WATCHDOG_CTRL_PAUSE_JTAG_BITS);
    watchdog_hw->load = 1000;
    hw_set_bits(&watchdog_hw->ctrl, WATCHDOG_CTRL_ENABLE_BITS);
    while (true)
        ;
}

const char *launchProgram(const char *path, const char *rom, void (*progress)(int percent))
{
    if (!Frens::isPsramEnabled()) // the .uf2 is read into it
        return "It needs 8 MB of PSRAM.";
    if (!sector) // not Frens::f_malloc(): that is the PSRAM
    {
        // malloc() panics when there is no room. Then the picture's memory does: it is on its way out
        extern char end, __StackLimit;
        const struct mallinfo m = mallinfo();
        sector = (uint32_t)(&__StackLimit - &end) - m.arena + m.fordblks > 2 * FLASH_SECTOR_SIZE
                     ? (uint32_t *)malloc(FLASH_SECTOR_SIZE)
                     : pictureMemory();
    }
    if (!sector || ((uintptr_t)sector >> 24) != 0x20)
        return "Not enough memory.";
    const char *why = nullptr;
    FIL *fil = (FIL *)Frens::f_malloc(sizeof(FIL));
    uint8_t *image = nullptr;
    bool spoilt = false;
    uint32_t top = 0;
    if (!fil || f_open(fil, path, FA_READ) != FR_OK)
    {
        Frens::f_free(fil);
        return "The program is not on the card.";
    }
    const uint32_t blocks = (uint32_t)(f_size(fil) / 512), most = blocks * 256 + FLASH_SECTOR_SIZE;
    image = (uint8_t *)lwmem_malloc(most + 4); // Frens::f_malloc() would panic without room
    if (!image && !rom) // on the way back to the finder nothing of a game matters any more
    {
        image = (uint8_t *)(0x11000000u + 8 * 1024 * 1024 - most - 4);
        image = (uint8_t *)((uintptr_t)image & ~(uintptr_t)255);
        spoilt = true;
    }
    if (!image)
        why = "Not enough memory.";
    else
        memset(image, 0xff, most);
    uf2_block_t *b = (uf2_block_t *)sector; // eight blocks at a time
    for (uint32_t n = 0; n < blocks && !why; n += 8)
    {
        UINT br = 0;
        if (f_read(fil, sector, FLASH_SECTOR_SIZE, &br) != FR_OK || !br)
        {
            why = "The card cannot be read.";
            break;
        }
        for (UINT i = 0; i < br / 512; i++)
        {
            const uf2_block_t &u = b[i];
            if (u.magic0 != 0x0a324655 || u.magic1 != 0x9e5d5157 || u.end != 0x0ab16f30)
            {
                why = "The program's file is damaged.";
                break;
            }
            if (((u.flags & 0x2000) && u.family != UF2_FAMILY) || (u.flags & 1))
                continue;
            const uint32_t o = u.addr - (XIP_BASE + APP_OFFSET);
            if (u.addr < XIP_BASE + APP_OFFSET || u.size > 256 || o + u.size > most)
            {
                why = "It is not a program for the loader.";
                break;
            }
            memcpy(image + o, u.data, u.size);
            if (o + u.size > top)
                top = o + u.size;
        }
        if (progress && !(n & 0xff))
            progress((int)(n * 100 / blocks));
    }
    f_close(fil);
    const uint32_t *vt = (const uint32_t *)image;
    if (!why && (top < 1024 || (vt[0] >> 20) != 0x200 || vt[1] < XIP_BASE + APP_OFFSET || vt[1] >= XIP_BASE + APP_OFFSET + top))
        why = "It is not a program for the loader.";
    if (!why)
    {
        f_unlink(ROMINFOFILE);
        if (f_open(fil, ROMINFOFILE, FA_WRITE | FA_CREATE_ALWAYS) == FR_OK)
        {
            UINT bw;
            if (rom)
                f_write(fil, rom, (UINT)strlen(rom), &bw);
            f_close(fil);
        }
        if (progress)
            progress(100);
    }
    Frens::f_free(fil);
    if (why && spoilt)
        Frens::rebootToBootloader();
    if (why)
    {
        Frens::f_free(image);
        return why;
    }
    printf("Starting %s (%lu KB) with %s\n", path, (unsigned long)(top / 1024), rom ? rom : "nothing");
    stdio_flush();
    sleep_ms(60); // the last picture reaches the display
    multicore_reset_core1();
    save_and_disable_interrupts();
    dma_hw->abort = (1u << NUM_DMA_CHANNELS) - 1;
    xip_cache_clean_all(); // the image, from the cache to the PSRAM
    burn((const uint32_t *)image, (top + FLASH_SECTOR_SIZE - 1) / FLASH_SECTOR_SIZE, sector);
    return nullptr;
}
