# Existing emulators on the RP2350-PiZero (HW_CONFIG 7)

These programs were written for boards with HSTX video, and have no official build for the RP2350-PiZero, whose HDMI connector is not on the HSTX pins. The patches run them on PicoDVI. **The programs are not ours:** they belong to Frank Hoedemakers and to their original authors, and ColecoJam to Dan Cogliano. Here are only the changes.

| Patch | Program | PSRAM |
|---|---|---|
| `pico-genesisPlus` | Mega Drive / Genesis | optional |
| `pico-snesPlus` | Super Nintendo | needed |
| `pico-neogeo` | Neo Geo | needed |
| `Adafruit_ColecoJam` | ColecoVision | needed |
| `pico-cps1` | Capcom CPS1 | needed |
| `pico-namcos1` | Namco System 1 | needed |
| `pico-outrun` | OutRun | needed |
| `pico-system16` | Sega System 16 | optional |
| `pico-system18` | Sega System 18 | needed |
| `pico-toaplan` | Zero Wing, Hellfire, Out Zone, Truxton | optional |
| `pico-salamander` | Salamander, Lifeforce | optional |
| `pico-contra`, `pico-ddragon`, `pico-rastan`, `pico-robocop`, `pico-robocop2`, `pico-tmnt`, `pico-bublbobl` | the games of their names | optional |

    ./apply.sh pico-neogeo work
    cd work/pico-neogeo && ./bld.sh -2 -b -c 7

`apply.sh` clones the project at the commit in `commits.txt`, applies its patch, and those of `../patches` to its pico_shared and pico_lib. ColecoJam is built with its own `pizero-build-forbootloader.sh`.

The patches are made on Frank's v1.0 of each program, with its new graphical menu. `pico-bootLoader` is on his v0.15. Two are still on the versions of December 2026, with `../patches/older`: ColecoJam and `pico-c64`.

Other programs have an official build for this board; what is here for them is the choice between HDMI and an ILI9341 ([docs/SCREEN.md](../docs/SCREEN.md)): `pico-infonesPlus`, `pico-smsplus`, `pico-peanutGB`, `pico-pcePlus`, `pico-pacPlus`, `pico-c64`, `pico-994A`, `pico-ngpPlus`, `pico-1943`, `pico-galagino`, `pico-phoenix`, `pico-mooncresta`, `pico-dragonslair`, and `pico-bootLoader` itself (`./bld.sh -2 -c 7`, without `-b`). Most of their patch files are empty: the change is all in pico_shared and pico_lib.

**Overclock:** all the programs of the table run at 504 MHz and 1.70 V, far outside the specification of the RP2350: it can damage the board in the long run, and some screens show an unstable picture or none. That is why Frank does not release them for this board. At your own risk. Those with an official build stay at 252 MHz, or offer the overclock as an option.

## How it works

- PicoDVI needs a clock tied to the pixel clock. At 504 MHz, twice 252, the serialiser runs at a whole divider, so the picture stays a standard 640x480 at 60 Hz and the emulator has the speed it needs.
- The programs draw in RGB555, as for HSTX, and core1 converts each row to what PicoDVI wants.
- `picodvi_shim.h`, in each program, gives the HSTX calls on top of PicoDVI.
- Core1 encodes the picture from an interrupt, and the rest of its time runs the sound.

The clock and the memory layout are under HW_CONFIG 7 in each program's `CMakeLists.txt` and `main.cpp`. For another PicoDVI board that is what has to be opened up.
