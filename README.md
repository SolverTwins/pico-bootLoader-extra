# pico-bootLoader-extra

**English** · [Español](README.es.md)

More arcade games, laserdisc games, the Amstrad CPC, MSX and the ZX Spectrum for [pico-bootLoader](https://github.com/PicoPlus-devel/pico-bootLoader), on RP2350 boards.

**Thank you, Frank.** All of this stands on the work of Frank Hoedemakers: the boot loader, pico_shared, pico_lib, the menus, the sound and the emulators that these programs grew from. He did the hard part first and shared it with everyone. The credit is his. These are separate programs, with their own names and settings, so nothing here replaces one of his. If you like them, go and see [his projects](https://github.com/PicoPlus-devel) first.

![Twelve of the arcade games](docs/images/arcade.png)

*All the pictures of games here were taken on a PC, with the same code that runs on the board.*

**No ROMs, BIOS files or laserdiscs are included, and none are offered.** You need your own, and holding the rights to them is your responsibility.

> **Overclock.** On the RP2350-PiZero (HW_CONFIG 7) nearly all the arcade programs, the CPC and MSX run the chip at 504 MHz and 1.70 V, and at 384 MHz and 1.35 V on the other boards. That is far above its specification. Not every board has to stand it, and it is at your own risk. picoKonami and picoLaserdisc do not do it.

> **The picture at 504 MHz.** On the RP2350-PiZero it depends on the monitor or television. On some the picture is steady; on others it is unstable or drops out, with the same board and the same program. If that happens, neither the board nor the program is broken: try another display, or an [ILI9341 screen](#new-in-v09-hdmi-or-a-small-screen), which does not use HDMI.

## New in v0.9.4: the Arcade finder

> **Not tried on a real board yet.** This is the `v0.9.4` branch. The games were compared with MAME on a PC, where the set was at hand, and the programs were started in a simulator of the RP2350-PiZero. It has been built for that board (HW_CONFIG 7) only.

- **Arcade finder** (`picoBuscador`): one list, A to Z, of the 788 arcade games of the card: ours, Frank's and those of his Neo Geo program. Each with a picture, its maker, year and kind, and with filters, favourites and the last ones played. It starts the program that has the game with that game running, and quitting comes back to it. It needs PSRAM.
- **Frank's arcade programs do the same**, with a small patch for each: see [pizero-ports](pizero-ports). Started from the menu they work as always. The code is `pico-arcade/launch.cpp`, two hundred lines that any program can take.
- **529 arcade and laserdisc games** in our programs, from 298. New: Gauntlet, Paperboy, 720, Marble Madness, Punch-Out!!, Mario Bros., Rampage, Centipede, Q*bert, Raiden, DJ Boy, P.O.W., Rambo III, Superman, Liquid Kids, Rod Land and many more.
- **The programs are sorted by maker**, and the menu says how many games each has. The folders of the games do not change.
- **Atari 2600, 5200 and 7800, Vectrex and Intellivision** ([pico-atari](pico-atari)).

## New in v0.9: HDMI or a small screen

On the Waveshare RP2350-PiZero the same `.uf2` now works with a television and with a small ILI9341 screen. Each program, and the boot loader, looks at boot. With an HDMI cable connected everything goes to the television, and the panel is switched off (new in v0.9.1). Without it, picture and sound go to the panel. With no panel it is HDMI, as before. There is nothing to choose.

![How it decides](docs/images/screen-how.png)

- **Screen:** an SPI ILI9341 of 320x240, the common red 2.8" module. Most games reach 60 pictures a second on it; one that fills the whole screen gets about 51.
- **Sound:** a MAX98357A I2S amplifier, optional.
- **Touch:** optional. It gives you the settings, coin and start in games, moves through the menus, plays the laserdisc games and brings a keyboard for the Amstrad CPC, MSX and the ZX Spectrum.
- **Programs:** the 30 for this board, the boot loader, and [29 more](#existing-emulators-on-the-rp2350-pizero) that you can build with the patches here, among them NES, Game Boy, Master System, Mega Drive, Super Nintendo, Neo Geo and C64.

![Eight programs as sent to the panel](docs/images/screen-shots.png)

*What the programs send to the panel, taken in a simulator of the board.* **It works on a real board and panel too.** This was the first picture:

![The test program on a real panel](docs/images/screen-real.jpg)

*The test program on Christmas Day 2026: 63 MHz, and 60.08 Hz measured from the panel.*

### Wiring

![Wiring diagram](docs/images/screen-wiring.png)

### Where to tap

![Touch zones](docs/images/screen-touch.png)

More about it, with the options for long wires and for turning the picture, in [docs/SCREEN.md](docs/SCREEN.md). All the changes are in the [CHANGELOG](CHANGELOG.md).

### Two prototype cases, with a battery

![The handheld prototype](docs/images/case-handheld.png)

[`cases`](cases) has two designs to print in 3D: a folding handheld with the screen, the speaker and a flat LiPo battery of up to 80 x 50 x 6 mm (about 3000 mAh), which the board charges by its own USB-C, and a small box for the television with a LOLIN D32 for Bluetooth pads. **They are prototypes: neither has been printed yet.** Read [the part about the battery](cases/README.md#the-battery) before you connect one; the wrong polarity destroys the board.

![Power with a battery](docs/images/case-battery.png)

## The programs

529 arcade and laserdisc games in 40 programs, and three computers. [GAMES.txt](GAMES.txt) lists every game with its folder and its MAME sets.

| Program | Games of | How many | PSRAM |
|---|---|---|---|
| `picoAtari8` | Atari 1: Centipede, Missile Command... | 6 | yes |
| `picoAtari16` | Atari 2: Gauntlet, Paperboy... | 11 | yes |
| `picoCapcom` | Capcom 1: Ghosts'n Goblins, Commando... | 13 | yes |
| `picoCapcom68` | Capcom 2: Street Fighter, Pang... | 9 | yes |
| `picoClasicos` | Classics: Q*bert, Mr. Do's Castle... | 25 | yes |
| `picoDataEast84` | Data East 1: Karnov, Cobra-Command... | 20 | yes |
| `picoDataEast88` | Data East 2: Bad Dudes, Caveman Ninja... | 13 | yes |
| `picoIrem82` | Irem 1: Kung-Fu Master, Moon Patrol... | 14 | yes |
| `picoIremM72` | Irem 2: R-Type, Ninja Spirit... | 13 | yes |
| `picoJaleco` | Jaleco 1: City Connection, Momoko... | 10 | yes |
| `picoMegaSys1` | Jaleco 2: Astyanax, Rod Land... | 18 | yes |
| `picoKaneko` | Kaneko: DJ Boy, Kageki... | 17 | yes |
| `picoKonami` | Konami 1: Green Beret, Track & Field... | 12 | no |
| `picoKonami2` | Konami 2: Jackal, Iron Horse... | 8 | yes |
| `picoKonami87` | Konami 3: Combat School, Haunted Castle... | 11 | yes |
| `picoKonami88` | Konami 4: The Simpsons, Aliens... | 16 | yes |
| `picoKonami90` | Konami 5: Ninja Turtles, Sunset Riders... | 10 | yes |
| `picoGradius` | Konami 6: Nemesis, Salamander, TwinBee... | 7 | no |
| `picoGradius2` | Konami 7: Gradius II, Gradius III... | 4 | yes |
| `picoLaserdisc` | Laserdisc: Space Ace, Dragon's Lair... | 8 | 3 of them |
| `picoMidway` | Midway: Spy Hunter, Rampage, Defender... | 17 | yes |
| `picoNamco83` | Namco 1: Super Pac-Man, Dig Dug II... | 8 | yes |
| `picoNamco86` | Namco 2: Rolling Thunder, Pac-Land... | 11 | yes |
| `picoNichibutsu` | Nichibutsu: Terra Cresta, Galivan... | 20 | yes |
| `picoNintendo` | Nintendo: Punch-Out!!, Mario Bros., Popeye... | 6 | yes |
| `picoSegaSys1` | Sega 1: Wonder Boy, Flicky... | 18 | yes |
| `picoSega16` | Sega 2: Shinobi, Fantasy Zone... | 25 | yes |
| `picoSeibu` | Seibu + TAD: Raiden, Toki, Cabal... | 13 | yes |
| `picoSeta` | Seta: Twin Eagle, Meta Fox... | 10 | yes |
| `picoSNK` | SNK 1: Ikari Warriors, Psycho Soldier... | 12 | yes |
| `picoSNK68` | SNK 2: P.O.W., Time Soldiers... | 14 | yes |
| `picoTaito82` | Taito 1: Elevator Action, Qix... | 12 | yes |
| `picoTaito8` | Taito 2: Gladiator, Tokio... | 12 | yes |
| `picoTaito` | Taito 3: Arkanoid, New Zealand Story... | 18 | yes |
| `picoTaitoB` | Taito 4: Rambo III, Superman... | 20 | yes |
| `picoTaitoF2` | Taito 5: Liquid Kids, Growl... | 22 | yes |
| `picoTechnos` | Technos: Renegade, Double Dragon 3... | 12 | yes |
| `picoTecmo` | Tecmo: Ninja Gaiden, Rygar... | 14 | yes |
| `picoToaplan1` | Toaplan: Snow Bros., Twin Cobra... | 12 | yes |
| `picoUPL` | UPL: Ninja-Kid II, Atomic Robo-Kid... | 10 | yes |
| `picoCPC` | Amstrad CPC 6128 | | yes |
| `picoMSX` | MSX and MSX2 | | yes |
| `picoZXSpectrum`, `picoZXSpectrum50` | ZX Spectrum at 60 and 50 Hz, by fruit-bat. Board 7 only | | no |

With v0.9.2 at least one game of each program that there was then had been played on the RP2350-PiZero. None of v0.9.4 has, on any board.

`picoKonami` and `picoGradius` are going to move to Frank's own [pico-galagino](https://github.com/PicoPlus-devel/pico-galagino) and [pico-salamander](https://github.com/PicoPlus-devel/pico-salamander), so that all those games are in one place. They stay here until they are there.

![The pictures in the menu](docs/images/menu.png)

*Every program has its own picture in the menu of the boot loader.*

### Laserdisc

![Laserdisc games](docs/images/laserdisc.png)

### Amstrad CPC and MSX

![Amstrad CPC games](docs/images/cpc.png)

![MSX games](docs/images/msx.png)

## Boards

| HW_CONFIG | Board | File | Programs |
|---|---|---|---|
| 2 | Adafruit DVI + microSD breakout, PicoNES PCB | `pico-extra_AdafruitDVISD_pico2_arm.zip` | 28 |
| 5 | Adafruit Metro RP2350 | `pico-extra_AdafruitMetroRP2350_arm.zip` | 28 |
| 7 | Waveshare RP2350-PiZero | `pico-extra_WaveShareRP2350PiZero_arm_piousb.zip` | 28 + 2 ZX Spectrum |
| 8 | Adafruit Fruit Jam | `pico-extra_AdafruitFruitJam_arm_piousb.zip` | 28 |
| 13 | Murmulator M2, PicoSNES PCB | `pico-extra_MurmulatorM2_arm.zip` | 28 |
| 14 | Adafruit Feather RP2350 + TLV320DAC3100 | `pico-extra_AdafruitFeatherRP2350_TLV320DAC3100_arm_piousb.zip` | 28 |
| 15 | Olimex RP2040-PICO-PC + Pico 2 | `pico-extra_OlimexPicoPC_arm.zip` | 28 |
| 17 | Pico Computer 3 | `pico-extra_PicoComputer3_arm.zip` | 28 |
| 18 | Waveshare RP2350-PiZero, Liu Szuping PCB | `pico-extra_WaveShareRP2350PiZeroLiuPCB_arm_piousb.zip` | 28 |
| 19 | Adafruit Fruit Jam + Touch Deck 2.8" | `pico-extra_AdafruitFruitJamTouchDeck_arm_piousb.zip` | 28 |
| 1 | Pimoroni Pico DV Demo Base | `pico-extra_PimoroniDVI_pico2_arm.zip` | 2: picoKonami, picoLaserdisc |
| 6 | Waveshare RP2350-Zero, PicoNES Mini PCB | `pico-extra_WaveShareRP2350ZeroWithPCB_arm.zip` | 2: picoKonami, picoLaserdisc |
| 9 | Waveshare RP2350-USB-A, PicoNES Micro PCB | `pico-extra_WaveShare2350USBA_arm_piousb.zip` | 2: picoKonami, picoLaserdisc |

**Only the RP2350-PiZero has been tried on real hardware**, with at least one game of every program: see [What was tried](#what-was-tried). For the other boards the programs compile, and nothing more is known. If you try one, please open an issue and say how it went. There is nothing for the PicoPocket (HW_CONFIG 20). The choice between HDMI and an ILI9341 is only for HW_CONFIG 7.

## Installing

1. Set up the card with [pico-bootLoader](https://github.com/PicoPlus-devel/pico-bootLoader) first.
2. From the [Releases page](https://github.com/SolverTwins/pico-bootLoader-extra/releases) take `pico-extra_sdcard.zip`, which is the same for all boards, and the file of your board from the table above. Its name ends like that of the pico-bootLoader you flashed. Unpack both onto the root of the card.
3. On Windows, run `extra\Add_to_menu.bat` on the card. It adds the programs to the menu. By hand: add the lines in `README_extra.txt` to the index files.
4. Copy your games. `extra\Copy_my_games.bat` asks for a folder with your own MAME zips, checks what is inside each one and copies those that fit to the right place. By hand: each game's zip goes into its folder below `/roms/arcade`, as [GAMES.txt](GAMES.txt) says. MAME's merged zips are fine as they are.

**With an ILI9341** the menu has to know it too: hold BOOT while you connect the RP2350-PiZero to the PC and copy `pico-bootLoader_LCD_WaveShareRP2350PiZero.uf2`, from the same page, to the drive that appears. It is Frank's v0.14 with the panel and the touch screen added, and goes on working with HDMI. Connect the panel as in the [wiring diagram](#wiring).

What the others need:

- **Laserdisc:** the game's MAME zip, and a `.pld` made on a PC from the disc with `extra\laserdisc\ld2pico.exe`. See [pico-laserdisc](pico-laserdisc).
- **Amstrad CPC:** `cpc6128.rom` and `cpcados.rom` in `/bios/CPC`, disks in `/roms/CPC`.
- **MSX:** its ROMs in `/bios/MSX`, games in `/roms/MSX`.

### Controls

| Buttons | Arcade and laserdisc | Amstrad CPC and MSX |
|---|---|---|
| SELECT | Coin | Keyboard on the screen |
| START | Start | A key, chosen in the settings |
| SELECT + START | Settings: DIP switches, picture, sound, leave | Settings |
| SELECT + UP / DOWN | In laserdisc games: 2 player start / service | Load / save state |
| START + A | Pictures per second | Pictures per second |

### Cleaning the card

`extra\Clean_SD.bat` shows what your board does not need, for any board of pico-bootLoader: the programs for other boards, the menu images and covers in the other format (`.444` or `.555`), and the game folders that no program of your board names. It asks before each group is deleted. `Clean_SD_look_only.bat` only looks: start with that one. It was tried on made-up cards for HW_CONFIG 7 and 8, not yet on a real one.

## The sources

All the sources are in this repository, one folder for each program. The *Source code* files of each release are the same.

| Folder | What it is |
|---|---|
| [`pico-arcade`](pico-arcade) | 36 programs, 500 arcade games, and the finder, from MAME's drivers |
| [`pico-atari`](pico-atari) | Atari 2600, 5200 and 7800, Vectrex, Intellivision |
| [`pico-laserdisc`](pico-laserdisc) | Eight laserdisc games on pico-dragonslair's player, and the PC converter |
| [`pico-computers`](pico-computers) | Amstrad CPC and MSX/MSX2 |
| [`pico-gradius2`](pico-gradius2) | Gradius II, Vulcan Venture, Devil World, Gradius III |
| [`pico-konami`](pico-konami) | Konami's games of Green Beret's time, made from Frank's pico-galagino |
| [`pico-gradius`](pico-gradius) | The Gradius, Nemesis and TwinBee games, made from Frank's pico-salamander |
| [`pico-zxspectrum`](pico-zxspectrum) | fruit-bat's ZX Spectrum, for the RP2350-PiZero and the boot loader |
| [`patches`](patches) | The changes to pico_shared and pico_lib |
| [`pizero-ports`](pizero-ports) | Patches for 29 existing programs and pico-bootLoader on the RP2350-PiZero |
| [`cases`](cases) | Two prototype cases to print in 3D, and how to connect the battery |
| [`sd-extra`](sd-extra) | The scripts for the card. `arcades.json` lists games, folders and sets |

### Building

```sh
./prepare.sh
cd pico-arcade && GAMES=tecmo ./buildAll.sh 8    # one program for one board
```

`prepare.sh` clones pico_shared, pico_lib and tusb_xinput at the commits used here (the newest on 24 December 2026), applies the changes and puts them into every program. After that every folder builds with its own `bld.sh`, as Frank's do. `PICO_SDK_PATH` and `PICO_PIO_USB_PATH` must be set. Used here: Pico SDK 2.3.1, Pico-PIO-USB `506fd82`, arm-none-eabi-gcc 13.2.1. The ZX Spectrum has its own `pico-zxspectrum/build.sh`.

### Existing emulators on the RP2350-PiZero

These emulators have no official build for HW_CONFIG 7, as they were written for HSTX. The patches run them on PicoDVI: Mega Drive, Super Nintendo, Neo Geo, ColecoVision, CPS1, System 16, Namco System 1, Toaplan, OutRun, Salamander, Contra, Double Dragon, Rastan, RoboCop, RoboCop 2, TMNT and Bubble Bobble. The programs belong to Frank and to their original authors; here are only the changes.

```sh
pizero-ports/apply.sh pico-neogeo work    # clones it at the right commit and applies the patches
cd work/pico-neogeo && ./bld.sh -2 -b -c 7
```

The same overclock applies to nearly all of them.

Twelve more have an official build for this board, and here get the choice between HDMI and an ILI9341: NES, Master System and Game Gear, Game Boy, PC Engine, Pac-Man, Commodore 64, TI-99/4A, 1943, Galagino, Phoenix, Moon Cresta and Dragon's Lair. The same goes for pico-bootLoader. See [pizero-ports](pizero-ports).

### The changes to pico_shared and pico_lib

They are meant to change nothing for a program or a board that does not ask for them:

- PicoDVI can run at 504 MHz with the TMDS clock divided by two, and can give core1 to a program (`FRENS_PICODVI_CORE1_TASK`): the picture is encoded from an interrupt. That leaves room for a sound board, as on HSTX.
- The PicoDVI framebuffer can hold RGB555, and rows wider than 320 pixels are narrowed, so programs written for HSTX run there.
- flashstore works with PicoDVI.
- Scanlines do not lose rows when a picture is taller than 240 rows. This one also shows on boards that change nothing else.
- `FF_USE_FASTSEEK` can be set by the program. The laserdisc player uses it: without it, a jump back walks the FAT from its start.
- `drivers/lcd_auto` looks for an ILI9341 at boot on HW_CONFIG 7 and takes the place of PicoDVI, with I2S sound and touch: [how it works](docs/SCREEN.md#how-it-works).
- Settings types `CPC` and `MSX`. `bld.sh` keeps a `PROJECT` that is set already.

## What was tried

- **On the board (HW_CONFIG 7):** at least one game of every program, tried by Jose up to 26 December 2026, and the keyboard on the screen of the Amstrad CPC and the ZX Spectrum. Not every game.
- **On a PC:** the arcade games were compared with MAME, picture and sound, where the set was at hand.
- **The ILI9341, new in v0.9:** on a real RP2350-PiZero with a red 2.8" module it works, tried by Jose on 25 December 2026; not with every program. Choosing between HDMI and the panel, and switching the panel off (v0.9.1), works there too, tried on 27 December 2026. The I2S sound and the touch screen are still to be tried. Before that, in simulators of the RP2350, one of them with a model of the panel down to its SPI pins. One game of each of the 22 arcade programs, the CPC, MSX, the Spectrum, Dragon's Lair and the boot loader; of the others, the start and the menu. Touch was tried in the boot loader and with the keyboards, not in the laserdisc games.
- **Speed:** on a model of the board, one or more games of each program: see [pico-arcade](pico-arcade/README.md#speed).
- **The cases and the battery:** nothing. They have not been printed or built.
- **On other boards:** nothing. Memory and speed have to be looked at there.
- **Not measured for speed:** Quartet, Wrestle War, Flying Shark, and Data East's games with an 8751.

See also the [CHANGELOG](CHANGELOG.md).

## Thanks

To **Frank Hoedemakers** first of all. The boot loader, the menu, the settings and the common code under every program here are his, and so are the programs that several of these were made from. Without his work, shared with everybody, none of this would exist; the merit is his. Thank you, Frank.

Also to MAME and its authors, fruit-bat (ZX Spectrum), Dan Cogliano (ColecoJam), Till Harbaum and GalaginoPlus, Matt Ownby and the Hypseus team, and the authors named in each folder's licence.

By Jose ([SolverTwins](https://github.com/SolverTwins)). The programs were written with Anthropic Claude.

## Licence

GPL v3, see [LICENSE](LICENSE). Parts keep the licences of their authors, named in the files and folders, and each patch follows the licence of the project it is for. The games, their names and their pictures belong to their owners.
