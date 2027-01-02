# pico-bootLoader-extra

**English** · [Español](README.es.md)

More arcade games, laserdisc games, consoles and home computers for Frank Hoedemakers' [pico-bootLoader](https://github.com/PicoPlus-devel/pico-bootLoader), on the **Waveshare RP2350-PiZero** (HW_CONFIG 7) with 8 MB of PSRAM. This is the front page: the complete package for the card is in the [Releases](https://github.com/SolverTwins/pico-bootLoader-extra/releases), and each program has a repository of its own.

**Thank you, Frank.** All of this stands on his work: the boot loader, pico_shared, pico_lib, the menus, the sound and the emulators that these programs grew from. He did the hard part first and shared it with everyone. The credit is his. If you like this, go and see [his projects](https://github.com/PicoPlus-devel) first.

![Twelve of the arcade games](docs/images/arcade.png)

**No ROMs, BIOS files or laserdiscs are included, and none are offered.** You need your own, and holding the rights to them is your responsibility.

> **Overclock: read this first.** Most of these programs run the RP2350 at **504 MHz and 1.70 V**. That voltage is far outside its specification and can damage the board in the long run. Not every chip starts at that speed. And **not every screen shows the picture**: some do it well, on others it shakes or drops out, and some televisions show nothing at all. Frank does not release programs like these for this board, for those reasons, and he is right to be careful. You use them at your own risk. The programs marked 252 MHz below do not overclock.

## The programs

| Repository | What it is | Clock |
|---|---|---|
| [pico-arcade](https://github.com/SolverTwins/pico-arcade) | 39 programs with 529 arcade games by maker, and the **Arcade finder**, one list of all the games on the card | 504 MHz |
| [pico-gradius2](https://github.com/SolverTwins/pico-gradius2) | Gradius II, Vulcan Venture, Devil World and Gradius III | 504 MHz |
| [pico-laserdisc](https://github.com/SolverTwins/pico-laserdisc) | Space Ace, Dragon's Lair and six more laserdisc games, with the converter for the PC | 252 MHz |
| [pico-atari](https://github.com/SolverTwins/pico-atari) | Atari 2600, 5200 and 7800, and Atari 800XL and 130XE | 504 MHz |
| [pico-lynx](https://github.com/SolverTwins/pico-lynx) | Atari Lynx, with Handy | 504 MHz |
| [pico-wonderswan](https://github.com/SolverTwins/pico-wonderswan) | WonderSwan and WonderSwan Color | 504 MHz |
| [pico-vectrex](https://github.com/SolverTwins/pico-vectrex) | Vectrex | 504 MHz |
| [pico-intellivision](https://github.com/SolverTwins/pico-intellivision) | Intellivision, with Intellivoice and ECS | 504 MHz |
| [pico-cpc](https://github.com/SolverTwins/pico-cpc) | Amstrad CPC 6128, with games or alone | 504 MHz |
| [pico-msx](https://github.com/SolverTwins/pico-msx) | MSX, MSX2 and MSX2+, with games or alone | 504 MHz |
| [pico-zxspectrum](https://github.com/SolverTwins/pico-zxspectrum) | ZX Spectrum 48K, 128K, +2 and +3, after fruit-bat's, with Frank's menu | 252 MHz |

In each one: its games or cartridges, the files it needs, the controls, what is known to go wrong, and how to build it. **A game that does not work well?** Open an issue in the repository of its program, so that each fault can be followed.

Nemesis, Gradius, TwinBee, Green Beret, Track & Field, Time Pilot '84 and the rest of the games that were in `picoKonami` and `picoGradius` are now in Frank's own [pico-galagino](https://github.com/PicoPlus-devel/pico-galagino) and [pico-salamander](https://github.com/PicoPlus-devel/pico-salamander), v1.0. The package has his programs, with only the start from the finder added.

Here:

| Folder | What it is |
|---|---|
| [`pizero-ports`](pizero-ports) | Patches to build Frank's programs for this board: Neo Geo, CPS1, Super Nintendo, Mega Drive and more |
| [`patches`](patches) | The changes to pico_shared and pico_lib |
| [`sd-extra`](sd-extra) | The scripts that prepare the card |
| [`cases`](cases) | Two prototype cases to print in 3D, and how to connect a battery |
| [`docs`](docs/SCREEN.md) | An ILI9341 screen, with sound and touch: wiring |

[GAMES.txt](GAMES.txt) lists every arcade game with its folder and its MAME sets.

## New in v0.11

> **This version has not been tried on a board yet.** The games were compared on a PC with the version before, and some programs were started in a simulator of the board. If something goes wrong, the sources of v0.9.6 are in the branch `v0.9.6` of each repository.

- **Gaelco**, **Video System** and **Atari's games of vectors**: 29 more arcade games, World Rally, Aero Fighters, Star Wars, Tempest and Asteroids among them. 827 in the Arcade finder.
- **WonderSwan and WonderSwan Color**, in [pico-wonderswan](https://github.com/SolverTwins/pico-wonderswan).
- **Atari Lynx**, in [pico-lynx](https://github.com/SolverTwins/pico-lynx).
- **Atari 800XL and 130XE**, in [pico-atari](https://github.com/SolverTwins/pico-atari).
- **The Arcade finder** has About, its settings with their pictures, and *Surprise me*: a game at random.
- The script that copies your games knows MAME's software lists of the Atari 800, WonderSwan and Lynx, and gives each file its whole title.

![The Arcade finder](docs/images/finder.png)

All the changes, and those of v0.9.6, are in the [CHANGELOG](CHANGELOG.md).

## Installing

1. Set up the card with [pico-bootLoader](https://github.com/PicoPlus-devel/pico-bootLoader).
2. Take the complete package from the [Releases](https://github.com/SolverTwins/pico-bootLoader-extra/releases) and copy what is in its `SD` folder to the root of the card.
3. On Windows, run `extra\Instalar_y_descargar.bat` on the card. It puts the menus in order, offers to delete the programs of earlier versions, and copies the games it needs from the folders of your own that you give it.
4. With an ILI9341, the boot loader has to know it too: hold BOOT while you connect the board to the PC, and copy the `.uf2` of the `BOOTLOADER` folder to the drive that appears. It goes on working with HDMI.

### Controls

| Buttons | Arcade games |
|---|---|
| SELECT | Coin |
| START | Start |
| NES pad: B, A | Buttons 1 and 2 |
| SELECT + START | Settings: DIP switches, picture, sound, leave the game |
| START + A | Pictures per second |

## HDMI or a small screen

The same `.uf2` works with a television and with a small ILI9341 screen of 320x240. Each program looks at boot: with an HDMI cable connected everything goes to the television, and without it to the panel. There is nothing to choose. Sound (a MAX98357A amplifier) and touch are optional.

![Wiring diagram](docs/images/screen-wiring.png)

More in [docs/SCREEN.md](docs/SCREEN.md). [`cases`](cases) has two prototypes to print. Read [the part about the battery](cases/README.md#the-battery) before you connect one: the wrong polarity destroys the board.

## What was tried

- **On the board**, by Jose: with v0.9.5, some of the arcade programs, Vectrex and Intellivision (31 December 2026). After that, before v0.10, Final Blow, The New Zealand Story, The Punisher, R-Type, Side Arms, Moonwalker and the new ZX Spectrum went well; Drift Out still ran oddly. With v0.10, Drift Out runs very well, and Mat Mania well. With v0.11, Star Wars, Big Karnak, Aero Fighters, Power Spikes and World Rally run well, this one with odd sound. Since then World Rally takes half the time for each picture and Tempest can be started: not tried on the board yet.
- **On a PC:** the arcade games were compared with MAME, picture and sound, where the set was at hand.
- **On other boards:** nothing. The code still has what the HSTX boards need, but nobody has tried it.

## Building

Each repository builds on its own: `./prepare.sh` once, then `./bld.sh -2 -b -c 7`. For Frank's programs:

```sh
pizero-ports/apply.sh pico-neogeo work
cd work/pico-neogeo && ./bld.sh -2 -b -c 7
```

## Thanks

To **Frank Hoedemakers** first of all: without his work, shared with everybody, none of this would exist.

Also to MAME and its authors, fruit-bat (ZX Spectrum), Dan Cogliano (ColecoJam), Till Harbaum and GalaginoPlus, Matt Ownby and the Hypseus team, and the authors named in each folder's licence.

By Jose ([SolverTwins](https://github.com/SolverTwins)). The programs were written with Anthropic Claude.

## Licence

GPL v3, see [LICENSE](LICENSE). Parts keep the licences of their authors, named in the files and folders, and each patch follows the licence of the project it is for. The games, their names and their pictures belong to their owners.
