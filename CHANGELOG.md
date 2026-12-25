# CHANGELOG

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
