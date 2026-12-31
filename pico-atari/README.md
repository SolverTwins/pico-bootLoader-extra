# pico-atari

Atari 2600, 5200 and 7800 for RP2350 boards with PSRAM: three programs, `picoAtari2600`, `picoAtari5200` and `picoAtari7800`, on Frank Hoedemakers' pico_shared, with its ROM browser, settings and picture. **Not tried on a real board yet.** On a PC a few cartridges of each were looked at, and in a simulator of the RP2350-PiZero the programs start.

| Program | Cartridges | Also needed |
|---|---|---|
| `picoAtari2600` | `/roms/A2600` (.bin, .a26) | |
| `picoAtari5200` | `/roms/A5200` (.bin, .a52) | `/BIOS/5200.rom`, if you have it: a small one of our own takes its place, and not every game runs with that |
| `picoAtari7800` | `/roms/A7800` (.a78) | |

No ROMs or BIOS are included.

    ./prepare.sh                    # in the folder above: pico_shared and pico_lib
    EXTRA_CMAKE_ARGS=-DMACHINE=a2600 ./bld.sh -2 -b -c 7    # or a5200, a7800

`host/mk.sh` builds the same emulators for the PC. The colours of the TIA, GTIA and MARIA follow MAME's tables. Licence: GPL v3.
