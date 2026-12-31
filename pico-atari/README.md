# pico-atari

Atari 2600, 5200 and 7800, Vectrex and Intellivision for RP2350 boards with PSRAM: five programs on Frank Hoedemakers' pico_shared, with its ROM browser, settings and picture. **Not tried on a real board yet.** On a PC a few cartridges of each were looked at, and in a simulator of the RP2350-PiZero the programs start.

| Program | Cartridges | Also needed |
|---|---|---|
| `picoAtari2600` | `/roms/A2600` (.bin, .a26) | |
| `picoAtari5200` | `/roms/A5200` (.bin, .a52) | `/BIOS/5200.rom`, if you have it: a small one of our own takes its place, and not every game runs with that |
| `picoAtari7800` | `/roms/A7800` (.a78) | |
| `picoVectrex` | `/roms/VECTREX` (.vec, .bin) | `/BIOS/vectrex.rom` (8 KB) |
| `picoIntellivision` | `/roms/INTV` (.int, .bin, .rom) | `/BIOS/exec.bin` and `/BIOS/grom.bin`; `sp0256-012.bin` for the speech; `ecs.bin` for the few cartridges of the ECS |

A cartridge may be in a .zip.

No ROMs or BIOS are included.

    ./prepare.sh                    # in the folder above: pico_shared and pico_lib
    EXTRA_CMAKE_ARGS=-DMACHINE=a2600 ./bld.sh -2 -b -c 7    # or a5200, a7800, vectrex, intv

`host/mk.sh` builds the same emulators for the PC. The colours of the TIA, GTIA and MARIA follow MAME's tables. The beam of the Vectrex follows Valavan Manohararajah's vecx, and its 6809 is MAME's (Nathan Woods). The Intellivision follows MAME's drivers (Frank Palazzolo, Kyle Davis, Joe Zbiciak, Tim Lindner), and `sp0256.c` is a port of MAME's, GPL-2.0-or-later. Licence: GPL v3.
