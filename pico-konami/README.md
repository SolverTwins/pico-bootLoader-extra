# pico-konami

Twelve Konami arcade games of 1983-1986 for RP2350 boards. It is made from Frank Hoedemakers' [pico-galagino](https://github.com/PicoPlus-devel/pico-galagino), itself a port of Till Harbaum's Galagino and of GalaginoPlus. It is a separate program so that neither replaces the other, and it offers only the games that pico-galagino does not have.

These games are going to move to [pico-galagino](https://github.com/PicoPlus-devel/pico-galagino). This program stays here until they are there.

On the RP2350-PiZero the picture goes to an ILI9341 panel when one is connected, and to HDMI when not, since v0.9: [wiring and touch](../docs/SCREEN.md).

It needs neither PSRAM nor HSTX, does not overclock, and is built for 13 boards.

| Game | Folder in `/roms/arcade` | MAME sets |
|---|---|---|
| Green Beret | `GREENBERET` | gberet |
| Hyper Sports | `HYPERSPORTS` | hyperspt |
| Jail Break | `JAILBREAK` | jailbrek |
| Konami's Ping-Pong | `PINGPONG` | pingpong |
| Mikie | `MIKIE` | mikie |
| Mr. Goemon | `MRGOEMON` | mrgoemon |
| Road Fighter | `ROADFIGHTER` | roadf |
| Shao-lin's Road | `SHAOLINSROAD` | kicker, shaolins |
| Super Basketball | `SUPERBASKETBALL` | sbasketb |
| Time Pilot '84 | `TIMEPILOT84` | tp84 |
| Track & Field | `TRACKANDFIELD` | trackfld |
| Yie Ar Kung-Fu | `YIEARKUNGFU` | yiear |

ROMs are not included. A game takes MAME's zip as it is.

## What is new in it

- `galagino/game_konami8.c`: the twelve games.
- `galagino/vlm5030.c`: the speech chip. `m6809.c`: the encrypted 6809 (Konami-1).
- `dipfile.c`: the DIP switches kept on the card.
- Games for a horizontal monitor are drawn unturned in every orientation, and there is a third button for those that have one.

## Building

Run `../prepare.sh` once, then `./bld.sh -2 -b -c <HW_CONFIG>`.

The menu, the controls, the settings and the tate mode are pico-galagino's: see [its readme](README-pico-galagino.md), kept here as it was. The list of games, the files to download and the links in it are those of pico-galagino.

GPL v3, like the original ([LICENSE](LICENSE)). The changes were written with Anthropic Claude.
