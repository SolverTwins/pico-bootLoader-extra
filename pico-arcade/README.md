# pico-arcade

22 programs with 269 arcade games, most of the 1980s, for RP2350 boards with 8 MB of PSRAM. The games are MAME 0.264's own drivers, compiled with few changes on a small version of MAME's framework. The menu, the display, the controllers, the settings and the sound output are Frank Hoedemakers' pico_shared and pico_lib; `main.cpp` started as his.

On the RP2350-PiZero the picture goes to an ILI9341 panel when one is connected, and to HDMI when not, since v0.9: [wiring and touch](../docs/SCREEN.md).

![One game of each program](docs/programs.png)

*One game of each program, taken on a PC with the same code.*

**Overclock:** 504 MHz at 1.70 V on the RP2350-PiZero, 384 MHz at 1.35 V on the other boards.

- `mm/`: the small MAME: devices, address maps, tilemaps, palettes, timers, input ports and DIP switches. The picture is drawn in strips of 16 rows on core1, while core0 runs the machine. The sound chips are played on core1 from the list of what was written to them.
- `mame/`: the drivers. `games_<name>.cpp` has the games of a program, their folders in `/roms/arcade` and their sets.
- `core/`: CPUs and sound chips. `compat/`: headers a driver of MAME asks for.
- `games.cmake`: the sources and the memory of each program.


## The programs of v0.9.4

`tools/programs.txt` says which games are in which program, with the memory of each and the pictures of the menu; `tools/programs.py` makes `games.cmake`, the lists of games and the host builds from it. Every program compiles only the drivers, processors and sound chips of its own games.

`picoBuscador`, the finder, is one more of them (`finder.inc`). `launch.cpp` starts another program of the card: it reads its `.uf2` into the PSRAM and writes it over this one from the SRAM, and the game goes in `/currentloadedrom.txt`. `tools/mkfinder.py OUTDIR` makes the finder's `games.txt` and `pics.bin`, which go to `/BUSCADOR` on the card; the pictures come from a folder of your own (`ART`).

## Controls

- SELECT inserts a coin, START starts. SELECT + START opens the settings: DIP switches, picture, sound, and leaving the game.
- On a NES pad B is button 1 and A is button 2.
- START + A shows the pictures per second.

## Speed

Measured on a model of the board (HW_CONFIG 7, 504 MHz), in milliseconds for a picture. 16.7 is the limit for 60 a second. These are not measurements of a real board.

| Game | ms | Game | ms | Game | ms | Game | ms |
|---|---|---|---|---|---|---|---|
| Ajax | 16 | Bad Dudes | 12 | Lightning Fighters | 9 | Turtles in Time | 8 |
| Ultraman | 13 | Alien Syndrome | 11 | Punk Shot | 9 | Oscar | 7 |
| Cotton | 12 | E-Swat | 10 | R-Type | 9 | Rygar | 7 |
| Riot City | 12 | Rainbow Islands | 10 | The Simpsons | 9 | Snow Bros. | 7 |
| Combat School | 12 | Fantasy Zone | 9 | Tapper | 9 | Super Pang | 6 |
| Rolling Thunder | 12 | Shinobi | 8 | Sunset Riders | 8 | Ghosts'n Goblins | 4 |

Not measured: Quartet, Wrestle War, Flying Shark, and Data East's games with an 8751 (Karnov, Chelnov, Shackled...).

## Known differences

- Argus, Valtric and Psychic 5: the transparencies and the mosaic are simplified.
- Elevator Action, Front Line and Wild Western take two seconds to start, as the real board resets itself once.
- Mutant Night and Atomic Robo-Kid show their options for half a minute at the start, as the originals do.

## Building

Run `../prepare.sh` once, then:

    ./buildAll.sh                      # everything, every board
    ./buildAll.sh 8                    # everything for HW_CONFIG 8
    GAMES="sega16 konami90" ./buildAll.sh 8 13
    PROJECT=picoTecmo EXTRA_CMAKE_ARGS="-DGAMES=tecmo" ./bld.sh -2 -b -c 7

`ARENA_KB` in `games.cmake` is the SRAM for a game's fast memory. It was set for HW_CONFIG 7, where `__bss_end__` must stay under about 0x75000 or the display's buffers do not fit in the heap. `GR_Z80_SMALL`, `GR_Z80_IN_FLASH` and `MM_6801_FLASH` give SRAM back.

On a PC, with MAME's zips: `bash fam_tecmo.sh`, then `hosttest/host_tecmo <folder with the zips> RYGAR 900 out --png 60 --wav a.wav`. This is how the games were compared with MAME.

## Adding a game

Copy its driver to `mame/`, run `python3 tools/fixdrv.py` on it, see what `bash cc.sh` says, and list it with `tools/mkgames.py`. If its chips are in `mm/` or `mame/` already that is often all.

## Programs

| GAMES | Program | Boards | Games | Titles |
|---|---|---|---|---|
| `capcom` | picoCapcom | Capcom 1984-87 | 12 | Ghosts'n Goblins, Commando, Gun.Smoke, Black Tiger, Trojan, Legendary Wings, Section Z, Side Arms, The Speed Rumbler, Son Son, Vulgus, Exed Exes |
| `konami` | picoKonami2 | Konami 1983-86, second group | 7 | Jackal, Iron Horse, Finalizer, Double Dribble, Juno First, Mega Zone, Scooter Shooter |
| `tecmo` | picoTecmo | Tecmo 1986-87 | 3 | Rygar, Silk Worm, Gemini Wing |
| `irem` | picoIremM62 | Irem M62 | 9 | Kung-Fu Master, Lode Runner, Lode Runner II, Lode Runner III, Lode Runner IV, Spelunker, Spelunker II, Kid Niki, Lot Lot |
| `namco` | picoNamco86 | Namco System 86, Pac-Land, Sky Kid | 11 | Rolling Thunder, Genpei ToumaDen, Hopping Mappy, Pac-Land, Sky Kid, Sky Kid Deluxe, Baraduke, Metro-Cross, Dragon Buster, The Return of Ishtar, Wonder Momo |
| `sega` | picoSegaSys1 | Sega System 1 and 2 | 14 | Wonder Boy, Wonder Boy in Monster Land, Flicky, Pitfall II, Sega Ninja, My Hero, Teddy Boy Blues, Up'n Down, Choplifter, Mister Viking, Regulus, Spatter, 4-D Warriors, Heavy Metal |
| `dataeast` | picoDataEast | Data East, 68000 | 6 | Bad Dudes vs. DragonNinja, Hippodrome, Sly Spy, Midnight Resistance, Heavy Barrel, Boulder Dash |
| `konami90` | picoKonami90 | Konami 1989-92, 68000 | 10 | Sunset Riders, TMNT: Turtles in Time, Teenage Mutant Ninja Turtles, Lightning Fighters, Thunder Cross II, Punk Shot, Bells & Whistles, M.I.A., Cue Brick, Ultraman |
| `konami88` | picoKonami88 | Konami 1987-91 | 16 | Aliens, Super Contra, Thunder Cross, Gang Busters, Crime Fighters, Block Hole, S.P.Y., Surprise Attack, Parodius DA!, Vendetta, The Simpsons, Rollergames, Ajax, Bottom of the Ninth, 88 Games, Escape Kids |
| `konami87` | picoKonami87 | Konami 1986-88 | 7 | Haunted Castle, Combat School, MX5000, Fast Lane, Rock'n Rage, Battlantis, Labyrinth Runner |
| `m72` | picoIremM72 | Irem M72 | 13 | R-Type, R-Type II, Image Fight, Ninja Spirit, X Multiply, Dragon Breed, Battle Chopper, Legend of Hero Tonma, Hammerin' Harry, Air Duel, Vigilante, Kickle Cubicle, Buccaneers |
| `capcom68` | picoCapcom68 | Capcom and Mitchell 1987-91 | 9 | Street Fighter, Bionic Commando, Tiger Road, Last Duel, Mad Gear, Led Storm Rally 2011, Pang, Super Pang, Block Block |
| `snk` | picoSNK | SNK | 15 | Ikari Warriors, Victory Road, Ikari III: The Rescue, Athena, Psycho Soldier, P.O.W., Street Smart, S.A.R., Prehistoric Isle in 1930, Guerrilla War, Bermuda Triangle, Chopper I, ASO: Armored Scrum Object, T.N.K. III, Fighting Soccer |
| `technos` | picoTechnos | Technos and Tecmo | 12 | Ninja Gaiden, Tecmo Knight, Raiga: Strato Fighter, Renegade, Xain'd Sleena, China Gate, Double Dragon 3, WWF Superstars, V'Ball, Super Dodge Ball, Tehkan World Cup, Solomon's Key |
| `taito` | picoTaito | Taito | 12 | Arkanoid, Arkanoid: Revenge of Doh, The NewZealand Story, Rainbow Islands, Rainbow Islands Extra, KiKi KaiKai, Kick and Run, Volfied, Insector X, Extermination, Dr. Toppel's Adventure, Plump Pop |
| `midway` | picoMidway | Williams and Midway | 16 | Defender, Stargate, Joust, Robotron 2084, Sinistar, Bubbles, Splat!, Tapper, Tron, Satan's Hollow, Spy Hunter, Domino Man, Timber, Journey, Kick, Wacko |
| `dataeast2` | picoDataEast2 | Data East 1984-88 | 20 | Karnov, Chelnov: Atomic Runner, Wonder Planet, The Real Ghostbusters, Cobra-Command, Captain Silver, Last Mission, Shackled, Gondomania, Garyo Retsuden, Psycho-Nics Oscar, Super Real Darwin, Express Raider, Break Thru, Darwin 4078, Side Pocket, Fire Trap, Karate Champ, Karate Champ VS, Shoot Out |
| `jaleco` | picoJaleco | Jaleco, UPL, Nichibutsu | 17 | Ninja-Kid II, Mutant Night, Ark Area, Atomic Robo-Kid, Omega Fighter, City Connection, Psychic 5, Bombs Away, Momoko 120%, Argus, Valtric, Butasan, Cop 01, Mighty Guy, Cosmo Police Galivan, Ufo Robo Dangar, Ninja Emaki |
| `toki68` | picoToki | Toki, Snow Bros., Terra Cresta | 13 | Snow Bros., Toki, Cabal, Blood Bros., Sky Smasher, Terra Cresta, Soldier Girl Amazon, Kid no Hore Hore Daisakusen, Terra Force, Armed F, Crazy Climber 2, Kozure Ookami, Legion |
| `toaplan1` | picoToaplan1 | Toaplan 1985-91 | 8 | Flying Shark, Twin Cobra, Gulf War II, Wardner, Tiger-Heli, Slap Fight / Alcon, Guardian, Performan |
| `taito82` | picoTaito82 | Taito 1982-86 and Irem | 14 | Elevator Action, Jungle King / Jungle Hunt, Front Line, Alpine Ski, Wild Western, The Legend of Kage, The FairyLand Story, Onna Sanshirou, Return of the Invaders, Chack'n Pop, Moon Patrol, Traverse USA, Tropical Angel, 10-Yard Fight |
| `sega16` | picoSega16 | Sega System 16A and 16B | 25 | Shinobi, Fantasy Zone, Fantasy Zone II, Fantasy Zone (Time Attack), Alex Kidd: The Lost Stars, Alien Syndrome, Quartet, E-Swat, Cotton, Bay Route, Wrestle War, Tough Turf, Riot City, Sonic Boom, Action Fighter, Bullet, Flash Point, Tetris (Sega), Passing Shot, MVP, Body Slam, Time Scanner, RyuKyu, Toryumon, Waku Waku Ultraman Racing |

ROMs are not included. A game takes MAME's zip, as it is, in `/roms/arcade/<folder>/`.

## Licence

GPL v3 (`LICENSE`). Each file of MAME keeps its own header, BSD-3-Clause mostly. Written with Anthropic Claude.
