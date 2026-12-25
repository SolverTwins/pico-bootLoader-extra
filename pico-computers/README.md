# pico-computers

Two programs on pico_shared, for boards with PSRAM: **picoCPC** (Amstrad CPC 6128) and **picoMSX** (MSX and MSX2).

On the RP2350-PiZero the picture goes to an ILI9341 panel when one is connected, and to HDMI when not, since v0.9: [wiring and touch](../docs/SCREEN.md).

![Amstrad CPC](../docs/images/cpc.png)

![MSX](../docs/images/msx.png)

*Taken on a PC with the same code.*

## Files on the card

The machines' own ROMs are not included.

| | Amstrad CPC | MSX |
|---|---|---|
| ROMs of the machine | `/BIOS/CPC`: `cpc6128.rom`, `cpcados.rom` | `/BIOS/MSX`: `MSX.ROM` for an MSX; `MSX2.ROM` and `MSX2EXT.ROM` for an MSX2; `DISK.ROM` for disks; `FMPAC.ROM` for FM music, optional |
| Games | `/roms/CPC` | `/roms/MSX` |

An MSX2 is started, except for games in a folder called `msx1`. The settings of a game can choose the machine.

## Controls

SELECT shows a keyboard on the screen: the d-pad moves and A types. The keys that the pad's buttons send are chosen for each game in the settings. A USB keyboard types as the computer's own, and F12 opens the settings. SELECT + START opens them from the pad. SELECT + DOWN saves the state of the machine and SELECT + UP loads it. START + A shows the pictures per second.

**Overclock:** 504 MHz at 1.70 V on the RP2350-PiZero, 384 MHz at 1.35 V on the other boards.

## Building

Run `../prepare.sh` once, then:

    PROJECT=picoCPC EXTRA_CMAKE_ARGS="-DMACHINE=cpc" ./bld.sh -2 -b -c 7
    PROJECT=picoMSX EXTRA_CMAKE_ARGS="-DMACHINE=msx" ./bld.sh -2 -b -c 7

`cpc/` and `msx/` are the machines, `core/` the Z80 and the AY-3-8910, `main.cpp` the menu, keyboard and disks. They add the types `CPC` and `MSX` to `FrensSettings::emulators`, in pico_shared.

`bash host/mk.sh cpc` builds a version for a PC, with the card's files in the folder that `SD` names.

GPL v3 ([LICENSE](LICENSE)); emu2413 keeps its own licence. Written with Anthropic Claude.
