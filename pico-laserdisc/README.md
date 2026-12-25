# picoLaserdisc

Laserdisc arcade games for RP2350 boards with DVI/HDMI output, on Frank Hoedemakers' pico_shared framework. It grew out of his picoDragonsLair, whose laserdisc player it uses.

On the RP2350-PiZero the picture goes to an ILI9341 panel when one is connected, and to HDMI when not, since v0.9: [wiring and touch](../docs/SCREEN.md).

![Four of the games](../docs/images/laserdisc.png)

*Taken on a PC with the same code.*

| Game | Folder in `/roms/arcade` | MAME set | Disc, from Daphne's framefile |
| --- | --- | --- | --- |
| Cliff Hanger (Stern, 1983) | `CLIFFHGR` | `cliffhgr.zip` | `cliff.pld`, `cliff.txt` |
| Cobra Command (Data East, 1984), M.A.C.H. 3 board | `COBRAM3` | `cobram3.zip` or `cobra.zip` | `cobram3.pld`, MAME's `cobra.chd` |
| Dragon's Lair (Cinematronics, 1983) | `DLAIR` | `dlair.zip` (rev. F2) | `lair.pld`, as picoDragonsLair's |
| Dragon's Lair II (Leland, 1991) | `DLAIR2` | `dlair2.zip` (3.19, English or Spanish) | `lair2.pld`, `lair2.txt` |
| M.A.C.H. 3 (Mylstar, 1983) | `MACH3` | `mach3.zip`, with Daphne's `m3target.bin` | `mach3.pld`, `mach3.txt` |
| Space Ace (Cinematronics, 1983) | `SPACEACE` | `spaceace.zip` (rev. A3) | `ace.pld`, `ace.txt` |
| Super Don Quix-ote (Universal, 1984) | `SUPERDQ` | `superdq.zip` | `sdq.pld`, `sdq.txt` |
| Us vs. Them (Mylstar, 1984) | `USVSTHEM` | `usvsthem.zip` | `usvsthem.pld`, MAME's `usvsthem.chd` |

Cobra Command, M.A.C.H. 3 and Us vs. Them need a board with PSRAM (2 MB for the game, 1 MB for the disc). M.A.C.H. 3 finds its targets in `m3target.bin`, which is in Daphne's `mach3.zip` and not in MAME's; without it there is nothing on the ground to shoot at.

With more than one disc on the card a carousel of the games comes first. No ROMs or discs are included.

## Discs

`tools/ld2pico` converts a disc once on a PC: `ld2pico cliff.txt cliff.pld --fine`, or `ld2pico.exe` with a window. `ld2pico.exe <disc> <folder> /go` converts without questions and closes; its exit code is 0 when all went well. New in it: discs whose numbers count 30 pictures a second (all but Dragon's Lair and Space Ace); pictures of the film that the disc shows twice are stored once. MAME's CHD discs are read as well, sampled at 44.1 or 48 kHz; from those of the Mylstar board only the left channel is sound.

Boards without PSRAM read less ahead: convert without `--fine` for them.

## Space Ace's DIP switches

Space Ace runs on the board of Dragon's Lair, but its rev. A3 ROM reads a switch that is on as 0, while Dragon's Lair F2 reads it as 1. With MAME's bits for Dragon's Lair it starts in the engineers' play test: no sound in the demo, free credits, and nobody dies. `core/g_dlair.c` has the right values: 0xff and 0xfe for all switches off but the LD-V1000's.

## Controls

D-pad, A (button 1), B (button 2: feet in Cliff Hanger, missiles or bombs in M.A.C.H. 3). SELECT inserts a coin, START starts. Space Ace then asks for the skill: left is Cadet, up is Captain, right is Ace. SELECT+UP is the 2 player start, SELECT+DOWN the service switch, SELECT+START the settings, with the options of the game. START+A shows the pictures per second.

## A new game

A game is one file in `core/` that fills an `ld_game_t` (`core/game.h`): its files and options, `init`, `reset`, `field` (one field of the board, 1/59.94 s) and `overlay` (a row of what the board draws over the picture). It goes into the list in `core/games.c`, its picture into `art/carousel.txt`. A game that needs PSRAM says how much in `ext` and finds it at `ld_ext`. There are Z80, 6502 and V30 (8088) CPUs, and the players LD-V1000, PR-8210 and LDP-1450. `hosttest/build.sh` builds `ld_host`, which runs a game on a PC.

## Credits

Boards, Z80, V30 and SP0250: MAME (BSD-3-Clause). 6502: GalaginoPlus. Players, and all that is known of Dragon's Lair II: Daphne and Hypseus, by Matt Ownby and others (GPL). libmpeg2 (GPL-2.0-or-later), stb_vorbis, libchdr, miniz. See LICENSE.
