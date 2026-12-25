# pico-gradius2

Konami's arcade games **Gradius II - GOFER no Yabou**, **Vulcan Venture** and **Devil World / Majuu no Ohkoku** (Twin16 board, 1987-88) and **Gradius III** (1989) on an RP2350 with 8 MB of PSRAM. It is made from pico-salamander and shares its menu, display, sound and controller code (pico_shared, pico_lib).

On the RP2350-PiZero the picture goes to an ILI9341 panel when one is connected, and to HDMI when not, since v0.9: [wiring and touch](../docs/SCREEN.md).

Emulated: the two 68000s (Musashi, taking turns on one core), the Z80, YM2151, K007232 and uPD7759, the Twin16 sprites and scroll layers, and Gradius III's K052109/K051962, K051960/K051937 and character RAM. The code follows MAME's `twin16.cpp` and `gradius3.cpp`.

**State.** Compared with MAME 0.264 on a PC, and played on a Waveshare RP2350-PiZero with PSRAM. It was written for HW_CONFIG 7. It compiles for 2, 5, 8, 13, 14, 15, 17, 18 and 19 as well, and has not been run there. **Overclock:** 504 MHz at 1.70 V on the RP2350-PiZero, 384 MHz at 1.35 V on the others.

## ROM sets

Not included. MAME's zips go into a folder for each game:

| Game | Folder | Sets |
|---|---|---|
| Gradius II | `/roms/arcade/GRADIUS2` | gradius2, gradius2a, gradius2b (a split set needs `vulcan.zip` beside it) |
| Vulcan Venture | `/roms/arcade/VULCAN` | vulcan, vulcana, vulcanb |
| Gradius III | `/roms/arcade/GRADIUS3` | gradius3, gradius3j, gradius3js, gradius3a |
| Devil World | `/roms/arcade/DEVILW` | devilw, majuu |

`tools/mkupdateall.py` writes the sets into pico-bootLoader's `updateAll.json`.

## Building

`./bld.sh -2 -b -c 7` builds the version for pico-bootLoader. The program name is `picoGradius2`. `hosttest/build.sh` builds the same emulation for a PC.

## Licence

As pico-salamander's, see `LICENSE`; Musashi and the parts from MAME keep their own notices in the source.
