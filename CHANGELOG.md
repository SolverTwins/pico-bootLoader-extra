# CHANGELOG

## v0.11 (2 January 2027), not tried on a real board

- Gaelco, Video System and Atari's games of vectors: 29 more arcade games, World Rally, Aero Fighters, Star Wars, Tempest and Asteroids among them. 827 in the Arcade finder.
- WonderSwan and WonderSwan Color, in [pico-wonderswan](https://github.com/SolverTwins/pico-wonderswan).
- Atari Lynx, in [pico-lynx](https://github.com/SolverTwins/pico-lynx).
- Atari 800XL and 130XE, in [pico-atari](https://github.com/SolverTwins/pico-atari).
- The Arcade finder has About, its settings with their pictures, and Surprise me: a game at random.
- The script that copies your games knows MAME's software lists of the Atari 800, WonderSwan and Lynx, and gives each file its whole title.

## v0.11 (2 de enero de 2027), sin probar en una placa real

- Gaelco, Video System y las de vectores de Atari: 29 recreativas más, entre ellas World Rally, Aero Fighters, Star Wars, Tempest y Asteroids. 827 en el Arcade finder.
- WonderSwan y WonderSwan Color, en [pico-wonderswan](https://github.com/SolverTwins/pico-wonderswan).
- Atari Lynx, en [pico-lynx](https://github.com/SolverTwins/pico-lynx).
- Atari 800XL y 130XE, en [pico-atari](https://github.com/SolverTwins/pico-atari).
- El Arcade finder tiene About, los ajustes con su dibujo y Surprise me: un juego al azar.
- El script que copia tus juegos conoce las listas de software de MAME del Atari 800, WonderSwan y Lynx, y le pone a cada archivo su título entero.

## v0.10 (1 January 2027), not tried on a real board

- About, in the settings of every program: the machine with its games moving on the screen, and who made each part. Frank's programs show his own pictures; ours have new ones in his style.
- A new ZX Spectrum, with Frank's menu, at 252 MHz. It replaces the one before.
- The computer alone: ZX Spectrum, MSX and CPC start without a game, in their menu or in BASIC.
- System 18, Frank's new emulator, and his boot loader v0.15, for this board. The boot loader looks at 100 programs of the card and not at 64.
- Drift Out is quicker: a picture of the race took about 17 ms in the simulator and now takes about 14, of the 16.7 there are.
- Debug mode: an arcade game of pico-arcade started with R leaves a report in `/DEBUG` on the card, with its speed in each second and the buttons pressed.
- NES: Sunsoft's cartridges (mapper 69) with CHR-RAM start.
- Wide box art is made smaller and not left out; the credits fit when they are many.
- Leaving a game for the Arcade finder no longer shows coloured dots.
- pico-salamander v1.0.1, with Frank's correction for TwinBee.

## v0.10 (1 de enero de 2027), sin probar en una placa real

- About, en los ajustes de todos los programas: la máquina, con sus juegos moviéndose en la pantalla, y quién ha hecho cada parte. Los programas de Frank enseñan sus dibujos; los nuestros llevan otros nuevos con su estilo.
- Un ZX Spectrum nuevo, con el menú de Frank, a 252 MHz. Sustituye al de antes.
- El ordenador solo: ZX Spectrum, MSX y CPC arrancan sin juego, en su menú o en BASIC.
- System 18, el emulador nuevo de Frank, y su boot loader v0.15, para esta placa. El boot loader mira 100 programas de la tarjeta y no 64.
- Drift Out va más rápido: una imagen de la carrera tardaba unos 17 ms en el simulador y ahora tarda unos 14, de los 16,7 que hay.
- Modo debug: un juego de pico-arcade abierto con R deja un informe en `/DEBUG` de la tarjeta, con la velocidad de cada segundo y los botones pulsados.
- NES: arrancan los cartuchos de Sunsoft (mapper 69) con CHR-RAM.
- Las carátulas anchas se reducen y ya no se quedan sin salir; los créditos caben cuando son muchos.
- Al salir de un juego al Arcade finder ya no se ven puntos de colores.
- pico-salamander v1.0.1, con la corrección de Frank para TwinBee.

## v0.9.6 (31 December 2026), not tried on a real board

- Each program has a repository of its own; this one is the front page, with the package for the card. The sources of v0.9.5 are in the branches `v0.9.5`.
- Frank Hoedemakers' new graphical menu, from pico_shared v1.0, in all the programs; and his programs, at v1.0, in the package.
- The Arcade finder is new, in the same style and in English.
- Neo Geo Pocket and Neo Geo Pocket Color: Frank's pico-ngpPlus v1.0. And his pico-neogeo v1.0 plays Neo Geo CD discs.
- Quicker: the sprites and the tilemaps of all the programs; the lists of sprites of Taito F2 and Jaleco's Mega System 1, made once for each picture and not for each strip of it; Mat Mania's background; the scaled layers of the TC0480SCP; the bank switching of The New Zealand Story and others; the waiting loops of Final Blow.
- More sound is kept ready in the programs that leave out pictures when they are late: it crackled.
- Pictures wider than 320 points (384 in CPS1, R-Type, Side Arms and others) are mixed into 320 and no columns are lost.
- Up'n Down shows its whole width.
- `picoKonami` and `picoGradius` are gone: Frank's pico-galagino and pico-salamander v1.0 have their games. The five Konami programs that are left are numbered again.

## v0.9.6 (31 de diciembre de 2026), sin probar en una placa real

- Cada programa tiene su propio repositorio; este es la portada, con el paquete para la tarjeta. Los fuentes de la v0.9.5 están en las ramas `v0.9.5`.
- El menú gráfico nuevo de Frank Hoedemakers, de pico_shared v1.0, en todos los programas; y los programas de Frank, en su v1.0, en el paquete.
- El Arcade finder es nuevo, con el mismo estilo y en inglés.
- Neo Geo Pocket y Neo Geo Pocket Color: el pico-ngpPlus v1.0 de Frank. Y su pico-neogeo v1.0 abre discos de Neo Geo CD.
- Más rápido: los sprites y los tilemaps de todos los programas; las listas de sprites de Taito F2 y del Mega System 1 de Jaleco, que se hacen una vez por imagen y no por cada franja; el fondo de Mat Mania; las capas con zoom del TC0480SCP; los cambios de banco de The New Zealand Story y otros; los bucles de espera de Final Blow.
- Se guarda más sonido por adelantado en los programas que se saltan imágenes cuando van tarde: chasqueaba.
- Las imágenes de más de 320 puntos de ancho (384 en CPS1, R-Type, Side Arms y otros) se mezclan en 320 y no se pierde ninguna columna.
- Up'n Down se ve entero.
- Ya no están `picoKonami` ni `picoGradius`: sus juegos están en el pico-galagino y el pico-salamander v1.0 de Frank. Los cinco programas de Konami que quedan se han vuelto a numerar.

## v0.9.5 (31 December 2026), not tried on a real board

- Vectrex and Intellivision (with Intellivoice, and the ECS for the cartridges that need it): two more programs of [pico-atari](https://github.com/SolverTwins/pico-atari).
- The consoles take zipped cartridges, and open their own folder of games.
- The scripts for the card copy the cartridges of the consoles.
- `patches/pico_shared.patch` lacked the settings types of the Atari consoles: pico-atari of the branch v0.9.4 did not build.

## v0.9.5 (31 de diciembre de 2026), sin probar en una placa real

- Vectrex e Intellivision (con Intellivoice, y el ECS para los cartuchos que lo necesitan): dos programas más de [pico-atari](https://github.com/SolverTwins/pico-atari).
- Las consolas aceptan cartuchos en zip y abren su propia carpeta de juegos.
- Los scripts de la tarjeta copian los cartuchos de las consolas.
- A `patches/pico_shared.patch` le faltaban los tipos de ajustes de las Atari: el pico-atari de la rama v0.9.4 no compilaba.

## v0.9.4 (31 December 2026), not tried on a real board

- Arcade finder: 788 games in one list, with pictures. It starts each program with the game chosen, and that comes back to it.
- 16 of Frank Hoedemakers' arcade programs start a game from the finder and go back (`launch.cpp`). picoGalagino and picoKonami have the same menu, with pictures of the games, as the others.
- 252 more games in our programs, 529 in all; they are sorted by maker now. New here: the 68010 and the T11, Atari's motion objects and slapstic, POKEY, TMS5220, Votrax, YM2610, Nintendo's 2A03.
- Atari 2600, 5200 and 7800.
- The programs leave out the sound chips that their games do not use: 30 to 50 KB more of SRAM for the games.
- The scripts for the card put the menu in order, and offer to delete the programs of earlier versions.
- Built for the RP2350-PiZero (HW_CONFIG 7) only.

## v0.9.4 (31 de diciembre de 2026), sin probar en una placa real

- Buscador Arcade: 788 juegos en una lista, con imágenes. Arranca cada programa con el juego elegido, y al salir se vuelve a él.
- 16 programas de arcade de Frank Hoedemakers arrancan un juego desde el Buscador y vuelven (`launch.cpp`). picoGalagino y picoKonami tienen el mismo menú con imágenes de los juegos que los demás.
- 252 juegos más en nuestros programas, 529 en total; ahora van ordenados por marcas. Nuevo aquí: los procesadores 68010 y T11, los motion objects y el slapstic de Atari, POKEY, TMS5220, Votrax, YM2610 y el 2A03 de Nintendo.
- Atari 2600, 5200 y 7800.
- Los programas dejan fuera los chips de sonido que sus juegos no usan: de 30 a 50 KB más de SRAM para los juegos.
- Los scripts de la tarjeta ponen en orden el menú y ofrecen borrar los programas de versiones anteriores.
- Compilado solo para la RP2350-PiZero (HW_CONFIG 7).

## v0.9.2 (28 December 2026)

- RP2350-PiZero with an ILI9341: volume for the I2S amplifier, in the settings menu. It is set once, for all the programs; see [docs/SCREEN.md](docs/SCREEN.md#volume).
- ColecoJam on the RP2350-PiZero: 9 KB more of free memory.
- Nothing changes on the other boards.

## v0.9.2 (28 de diciembre de 2026)

- RP2350-PiZero con una ILI9341: volumen para el amplificador I2S, en el menú de ajustes. Se pone una vez y vale para todos los programas; ver [docs/SCREEN.es.md](docs/SCREEN.es.md#volumen).
- ColecoJam en la RP2350-PiZero: 9 KB más de memoria libre.
- En las demás placas no cambia nada.

## v0.9.1 (27 December 2026)

- RP2350-PiZero with an ILI9341: when an HDMI cable is connected at boot, picture and sound go to the television and the panel is switched off, light included if LED is on GPIO 22. A finger on the glass while switching on keeps the panel. In every program and in pico-bootLoader; see [docs/SCREEN.md](docs/SCREEN.md#with-a-monitor-connected).
- ColecoJam on the RP2350-PiZero: its three optional buttons move from GPIO 22, 23 and 24, which belong to the panel, to 4, 7 and 8.
- Nothing changes on the other boards.

## v0.9.1 (27 de diciembre de 2026)

- RP2350-PiZero con una ILI9341: si al arrancar hay un cable HDMI conectado, la imagen y el sonido van a la televisión y la pantalla pequeña se apaga, también su luz si LED va al GPIO 22. Con un dedo en el cristal al encender se queda la pequeña. En todos los programas y en pico-bootLoader; ver [docs/SCREEN.es.md](docs/SCREEN.es.md#con-un-monitor-conectado).
- ColecoJam en la RP2350-PiZero: sus tres botones opcionales pasan de los GPIO 22, 23 y 24, que son de la pantalla, a los 4, 7 y 8.
- En las demás placas no cambia nada.

## v0.9 (25 December 2026)

- RP2350-PiZero: every program, the boot loader and the ZX Spectrum show their picture on an SPI ILI9341 when one is connected, and on HDMI when not, with the same `.uf2`. Sound on an I2S amplifier, touch screen as buttons and keyboard. See [docs/SCREEN.md](docs/SCREEN.md).
- The same for 12 more programs of Frank Hoedemakers (NES, Game Boy, Master System, PC Engine, C64...): `pizero-ports/` now covers 29 programs and pico-bootLoader.
- Laserdisc: with no game on the card it wrote past the screen and stopped at boot.
- Panels with a compatible chip that does not call itself 9341 are found too, as on the first real module it was tried on.
- `cases/`: two prototype cases to print in 3D, and how to connect a battery.
- All the programs built again for all 13 boards.
- pico-bootLoader: of two files with the same program the newer one counts, and up to 100 files in the folder.

## v0.9 (25 de diciembre de 2026)

- RP2350-PiZero: todos los programas, el bootloader y el ZX Spectrum sacan la imagen por una ILI9341 si hay una conectada, y por HDMI si no, con el mismo `.uf2`. Sonido en un amplificador I2S y táctil como botones y teclado. Ver [docs/SCREEN.es.md](docs/SCREEN.es.md).
- Lo mismo para 12 programas más de Frank Hoedemakers (NES, Game Boy, Master System, PC Engine, C64...): `pizero-ports/` abarca ahora 29 programas y pico-bootLoader.
- Laserdisc: sin ningún juego en la tarjeta escribía fuera de la pantalla y se paraba al arrancar.
- También se encuentran las pantallas con un chip compatible que no dice ser un 9341, como el primer módulo real en que se ha probado.
- `cases/`: dos cajas prototipo para imprimir en 3D, y cómo conectar una batería.
- Todos los programas compilados de nuevo para las 13 placas.
- pico-bootLoader: de dos archivos con el mismo programa cuenta el más nuevo, y caben 100 archivos en la carpeta.

## v0.8.1 (24 December 2026)

First version, with everything made so far.

- 298 arcade and laserdisc games in 26 programs, the Amstrad CPC 6128, MSX and MSX2, for 13 boards. ZX Spectrum for the RP2350-PiZero.
- Patches that run 17 existing emulators on the RP2350-PiZero.
- Scripts for the card: programs in the menu, copying your own games, and cleaning, in English and Spanish.

## v0.8.1 (24 de diciembre de 2026)

Primera versión, con todo lo hecho hasta ahora.

- 298 juegos de arcade y laserdisc en 26 programas, el Amstrad CPC 6128, MSX y MSX2, para 13 placas. ZX Spectrum para la RP2350-PiZero.
- Parches para que 17 emuladores que ya existían funcionen en la RP2350-PiZero.
- Scripts para la tarjeta: poner los programas en el menú, copiar tus juegos y limpiar, en inglés y en español.
