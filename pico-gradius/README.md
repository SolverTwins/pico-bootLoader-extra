# pico-gradius

Nemesis and its family (Konami GX400, 1985-1987) for RP2350 boards. It is made from Frank Hoedemakers' [pico-salamander](https://github.com/PicoPlus-devel/pico-salamander). It is a separate program so that neither replaces the other, and it offers only the games that pico-salamander does not have.

These games are going to move to [pico-salamander](https://github.com/PicoPlus-devel/pico-salamander). This program stays here until they are there.

On the RP2350-PiZero the picture goes to an ILI9341 panel when one is connected, and to HDMI when not, since v0.9: [wiring and touch](../docs/SCREEN.md).

| Game | Folder in `/roms/arcade` | MAME sets |
|---|---|---|
| Nemesis | `NEMESIS` | nemesis |
| Gradius | `GRADIUS` | nemesis, gradius |
| TwinBee | `TWINBEE` | twinbee |
| Galactic Warriors | `GWARRIOR` | gwarrior |
| Black Panther | `BLKPNTHR` | blkpnthr |

ROMs are not included. A game takes MAME's zip as it is. PSRAM is not required: without it the game's data is copied to flash the first time.

**Overclock:** 504 MHz at 1.70 V on the RP2350-PiZero, 384 MHz at 1.35 V on the other boards.

## What is new in it

- `salamand/sal_sound_gx.c`: the sound boards of these games. The memory maps, the scroll and the sprite layouts are data of each set.
- **Sprite order.** In MAME a pixel that is drawn already is not drawn over, so priority 255 is in front. The sprites are now drawn back to front.
- **Sprite code.** A code past the end of the character RAM wraps, as in MAME. Such sprites were skipped before.

The last two are also of interest to pico-salamander.

## Building

Run `../prepare.sh` once, then `./bld.sh -2 -b -c <HW_CONFIG>`.

The menu, the controls and the settings are pico-salamander's: see [its readme](README-pico-salamander.md), kept here as it was.

GPL v3, like the original ([LICENSE](LICENSE)). The changes were written with Anthropic Claude.
