# pico-bootLoader-extra

[English](README.md) · **Español**

Más juegos de arcade, juegos de laserdisc, el Amstrad CPC, MSX y el ZX Spectrum para [pico-bootLoader](https://github.com/PicoPlus-devel/pico-bootLoader), en placas con RP2350.

**Gracias, Frank.** Todo esto se apoya en el trabajo de Frank Hoedemakers: el cargador, pico_shared, pico_lib, los menús, el sonido y los emuladores de los que han nacido estos programas. Él hizo primero lo difícil y lo compartió con todos. El mérito es suyo. Son programas aparte, con su nombre y sus ajustes, así que ninguno sustituye a uno suyo. Si te gustan, visita antes [sus proyectos](https://github.com/PicoPlus-devel).

![Doce de los juegos de arcade](docs/images/arcade.png)

*Todas las imágenes de juegos se han tomado en un PC, con el mismo código que corre en la placa.*

**No se incluyen ROMs, BIOS ni laserdiscs, y tampoco se ofrecen.** Necesitas los tuyos, y tener derecho a usarlos es responsabilidad tuya.

> **Overclock.** En la RP2350-PiZero (HW_CONFIG 7), casi todos los programas de arcade, el CPC y el MSX ponen el chip a 504 MHz y 1,70 V; en las demás placas, a 384 MHz y 1,35 V. Es mucho más de lo que indica el fabricante. No todas las placas tienen por qué aguantarlo, y lo haces por tu cuenta y riesgo. picoKonami y picoLaserdisc no lo hacen.

> **La imagen a 504 MHz.** En la RP2350-PiZero depende del monitor o de la televisión. En unos la imagen es estable; en otros baila o se corta, con la misma placa y el mismo programa. Si te pasa, no están rotos ni la placa ni el programa: prueba otra pantalla, o una [ILI9341](#nuevo-en-la-v09-hdmi-o-una-pantalla-pequeña), que no usa el HDMI.

## Nuevo en la v0.9: HDMI o una pantalla pequeña

En la Waveshare RP2350-PiZero, el mismo `.uf2` sirve ahora para la televisión y para una pantalla ILI9341. Cada programa, y el bootloader, lo mira al arrancar. Con un cable HDMI conectado todo va a la televisión y la pantalla pequeña se apaga (nuevo en la v0.9.1). Sin él, la imagen y el sonido van a la pantalla pequeña. Si no hay pantalla pequeña, HDMI, como siempre. No hay que elegir nada.

![Cómo lo decide](docs/images/screen-how.es.png)

- **Pantalla:** una ILI9341 SPI de 320x240, la típica placa roja de 2,8". La mayoría de los juegos llegan a 60 imágenes por segundo; los que llenan toda la pantalla se quedan en unas 51.
- **Sonido:** un amplificador I2S MAX98357A, opcional.
- **Táctil:** opcional. Da los ajustes, la moneda y el START en los juegos, mueve los menús, sirve para jugar a los laserdisc y saca un teclado en el Amstrad CPC, el MSX y el ZX Spectrum.
- **Programas:** los 30 de esta placa, el bootloader y [otros 29](#emuladores-que-ya-existían-en-la-rp2350-pizero) que se pueden compilar con los parches de aquí, entre ellos NES, Game Boy, Master System, Mega Drive, Super Nintendo, Neo Geo y C64.

![Ocho programas, tal como van a la pantalla](docs/images/screen-shots.png)

*Lo que los programas mandan a la pantalla, tomado en un simulador de la placa.* **También funciona en una placa y una pantalla reales.** Esta fue la primera imagen:

![El programa de prueba en una pantalla real](docs/images/screen-real.jpg)

*El programa de prueba, el día de Navidad de 2026: 63 MHz, y 60,08 Hz medidos en la propia pantalla.*

### Conexiones

![Esquema de conexiones](docs/images/screen-wiring.es.png)

### Dónde se toca

![Zonas del táctil](docs/images/screen-touch.es.png)

Hay más detalles, con las opciones para cables largos y para girar la imagen, en [docs/SCREEN.es.md](docs/SCREEN.es.md). Todos los cambios están en el [CHANGELOG](CHANGELOG.md).

### Dos cajas prototipo, con batería

![El prototipo de la portátil](docs/images/case-handheld.es.png)

En [`cases`](cases/README.es.md) hay dos diseños para imprimir en 3D: una portátil plegable con la pantalla, el altavoz y una batería LiPo plana de hasta 80 x 50 x 6 mm (unos 3000 mAh), que la placa carga por su propio USB-C, y una caja pequeña para la televisión con un LOLIN D32 para mandos Bluetooth. **Son prototipos: ninguna se ha impreso todavía.** Lee [la parte de la batería](cases/README.es.md#la-batería) antes de conectar una; con la polaridad al revés se quema la placa.

![Alimentación con batería](docs/images/case-battery.es.png)

## Los programas

298 juegos de arcade y laserdisc en 26 programas, y tres ordenadores. [GAMES.txt](GAMES.txt) tiene la lista de todos los juegos, con su carpeta y sus sets de MAME.

| Programa | Juegos de | Cuántos | PSRAM | Probado en una placa real |
|---|---|---|---|---|
| `picoKonami` | Konami 1983-1986: Green Beret, Track & Field, Yie Ar Kung-Fu... | 12 | no | RP2350-PiZero (7) |
| `picoGradius` | Nemesis, Gradius, TwinBee... | 5 | no | RP2350-PiZero (7) |
| `picoGradius2` | Gradius II, Vulcan Venture, Gradius III, Devil World | 4 | sí | RP2350-PiZero (7) |
| `picoCapcom` | Capcom 1984-1987 | 12 | sí | RP2350-PiZero (7) |
| `picoCapcom68` | Capcom 1987-1990, Pang | 9 | sí | RP2350-PiZero (7) |
| `picoKonami2` | Konami 1983-1986 | 7 | sí | RP2350-PiZero (7) |
| `picoKonami87` | Konami 1986-1988 | 7 | sí | RP2350-PiZero (7) |
| `picoKonami88` | Konami 1987-1991 | 16 | sí | RP2350-PiZero (7) |
| `picoKonami90` | Konami 1989-1992: Sunset Riders, TMNT 2... | 10 | sí | RP2350-PiZero (7) |
| `picoDataEast` | Data East 1987-1990 | 6 | sí | RP2350-PiZero (7) |
| `picoDataEast2` | Data East 1984-1988 | 20 | sí | RP2350-PiZero (7) |
| `picoNamco86` | Namco 1984-1987 | 11 | sí | RP2350-PiZero (7) |
| `picoSegaSys1` | Sega System 1/2 | 14 | sí | RP2350-PiZero (7) |
| `picoSega16` | Sega System 16: Shinobi, Fantasy Zone, E-Swat... | 25 | sí | RP2350-PiZero (7) |
| `picoIremM62` | Irem M62 | 9 | sí | RP2350-PiZero (7) |
| `picoIremM72` | Irem M72 | 13 | sí | RP2350-PiZero (7) |
| `picoTecmo` | Tecmo 1986-1988 | 3 | sí | RP2350-PiZero (7) |
| `picoTechnos` | Tecmo, Technos | 12 | sí | RP2350-PiZero (7) |
| `picoSNK` | SNK 1985-1990 | 15 | sí | RP2350-PiZero (7) |
| `picoTaito` | Taito 1986-1990 | 12 | sí | RP2350-PiZero (7) |
| `picoTaito82` | Taito 1982-1986, Irem | 14 | sí | RP2350-PiZero (7) |
| `picoMidway` | Williams, Midway | 16 | sí | RP2350-PiZero (7) |
| `picoJaleco` | Jaleco, UPL, Nichibutsu | 17 | sí | RP2350-PiZero (7) |
| `picoToki` | Toki, Snow Bros, Cabal... | 13 | sí | RP2350-PiZero (7) |
| `picoToaplan1` | Toaplan 1985-1991 | 8 | sí | RP2350-PiZero (7) |
| `picoLaserdisc` | Space Ace, Dragon's Lair, Cliff Hanger... | 8 | 3 de ellos | RP2350-PiZero (7) |
| `picoCPC` | Amstrad CPC 6128 | | sí | RP2350-PiZero (7) |
| `picoMSX` | MSX y MSX2 | | sí | RP2350-PiZero (7) |
| `picoZXSpectrum`, `picoZXSpectrum50` | ZX Spectrum a 60 y 50 Hz, de fruit-bat. Solo para la placa 7 | | no | RP2350-PiZero (7) |

**RP2350-PiZero (7)** en la última columna quiere decir que se ha jugado al menos a un juego de ese programa en esa placa, no a todos. En las demás placas no se ha probado nada todavía: esta tabla se completa con lo que [cuentes de la tuya](https://github.com/SolverTwins/pico-bootLoader-extra/issues/new/choose).

`picoKonami` y `picoGradius` van a pasar a los programas de Frank, [pico-galagino](https://github.com/PicoPlus-devel/pico-galagino) y [pico-salamander](https://github.com/PicoPlus-devel/pico-salamander), para que todos esos juegos estén en un solo sitio. Se quedan aquí hasta que estén allí.

![Los dibujos del menú](docs/images/menu.png)

*Cada programa tiene su propio dibujo en el menú del cargador.*

### Laserdisc

![Juegos de laserdisc](docs/images/laserdisc.png)

### Amstrad CPC y MSX

![Juegos de Amstrad CPC](docs/images/cpc.png)

![Juegos de MSX](docs/images/msx.png)

## Placas

| HW_CONFIG | Placa | Archivo | Programas |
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

**Solo se ha probado de verdad en la RP2350-PiZero**, con al menos un juego de cada programa: mira [Qué se ha probado](#qué-se-ha-probado). Para las demás placas los programas compilan, y no se sabe nada más. Si pruebas alguno, abre un issue y cuenta cómo ha ido. Para la PicoPocket (HW_CONFIG 20) no hay nada. La elección entre HDMI e ILI9341 es solo para HW_CONFIG 7.

## Instalación

1. Prepara antes la tarjeta con [pico-bootLoader](https://github.com/PicoPlus-devel/pico-bootLoader).
2. En la [página de Releases](https://github.com/SolverTwins/pico-bootLoader-extra/releases) descarga `pico-extra_sdcard.zip`, que es el mismo para todas las placas, y el archivo de la tuya, según la tabla de arriba. Su nombre termina igual que el del pico-bootLoader que grabaste. Descomprime los dos en la raíz de la tarjeta.
3. En Windows, ejecuta `extra\Poner_en_el_menu.bat` en la tarjeta: añade los programas al menú. A mano: añade a los índices las líneas de `LEEME_extra.txt`.
4. Copia tus juegos. `extra\Copiar_mis_juegos.bat` te pide una carpeta con tus propios zip de MAME, mira qué lleva dentro cada uno y copia a su sitio los que valen. A mano: el zip de cada juego va en su carpeta de `/roms/arcade`, como dice [GAMES.txt](GAMES.txt). Los zip "merged" de MAME valen tal cual.

**Si usas una ILI9341**, el menú también tiene que conocerla: conecta la RP2350-PiZero al PC con BOOT pulsado y copia `pico-bootLoader_LCD_WaveShareRP2350PiZero.uf2`, de la misma página, en la unidad que aparece. Es el v0.14 de Frank con la pantalla y el táctil añadidos, y sigue funcionando por HDMI. Conecta la pantalla como en el [esquema](#conexiones).

Lo que necesitan los demás:

- **Laserdisc:** el zip de MAME del juego y un `.pld`, que se hace en el PC a partir del disco con `extra\laserdisc\ld2pico.exe`. Mira [pico-laserdisc](pico-laserdisc).
- **Amstrad CPC:** `cpc6128.rom` y `cpcados.rom` en `/bios/CPC`, y los discos en `/roms/CPC`.
- **MSX:** sus ROM en `/bios/MSX`, y los juegos en `/roms/MSX`.

### Mandos

| Botones | Arcade y laserdisc | Amstrad CPC y MSX |
|---|---|---|
| SELECT | Moneda | Teclado en pantalla |
| START | Empezar | Una tecla, a elegir en los ajustes |
| SELECT + START | Ajustes: interruptores DIP, imagen, sonido, salir | Ajustes |
| SELECT + ARRIBA / ABAJO | En laserdisc: empezar 2 jugadores / servicio | Cargar / guardar estado |
| START + A | Imágenes por segundo | Imágenes por segundo |

### Limpiar la tarjeta

`extra\Limpiar_SD.bat` enseña lo que no necesita tu placa, sea cual sea de las de pico-bootLoader: los programas de otras placas, las imágenes del menú y las carátulas en el otro formato (`.444` o `.555`) y las carpetas de juegos que ningún programa de tu placa nombra. Pregunta antes de borrar cada grupo. `Solo_mirar_SD.bat` solo mira: empieza por ese. Se ha probado con tarjetas de prueba para HW_CONFIG 7 y 8, todavía no con una real.

## Las fuentes

Todas las fuentes están en este repositorio, una carpeta por programa. Los archivos *Source code* de cada release son lo mismo.

| Carpeta | Qué es |
|---|---|
| [`pico-arcade`](pico-arcade) | 22 programas, 269 juegos de arcade, a partir de los drivers de MAME |
| [`pico-laserdisc`](pico-laserdisc) | Ocho juegos de laserdisc sobre el reproductor de pico-dragonslair, y el conversor para PC |
| [`pico-computers`](pico-computers) | Amstrad CPC y MSX/MSX2 |
| [`pico-gradius2`](pico-gradius2) | Gradius II, Vulcan Venture, Devil World, Gradius III |
| [`pico-konami`](pico-konami) | Los Konami de la época de Green Beret, a partir de pico-galagino, de Frank |
| [`pico-gradius`](pico-gradius) | Los Gradius, Nemesis y TwinBee, a partir de pico-salamander, de Frank |
| [`pico-zxspectrum`](pico-zxspectrum) | El ZX Spectrum de fruit-bat, para la RP2350-PiZero y el cargador |
| [`patches`](patches) | Los cambios en pico_shared y pico_lib |
| [`pizero-ports`](pizero-ports) | Parches para 29 programas que ya existían y para pico-bootLoader, en la RP2350-PiZero |
| [`cases`](cases/README.es.md) | Dos cajas prototipo para imprimir en 3D, y cómo conectar la batería |
| [`sd-extra`](sd-extra) | Los scripts para la tarjeta. `arcades.json` tiene los juegos, las carpetas y los sets |

### Compilar

```sh
./prepare.sh
cd pico-arcade && GAMES=tecmo ./buildAll.sh 8    # un programa para una placa
```

`prepare.sh` descarga pico_shared, pico_lib y tusb_xinput en las versiones usadas aquí (las últimas a 24 de diciembre de 2026), aplica los cambios y los pone en cada programa. Después, cada carpeta se compila con su `bld.sh`, como los de Frank. Hay que definir `PICO_SDK_PATH` y `PICO_PIO_USB_PATH`. Aquí se ha usado Pico SDK 2.3.1, Pico-PIO-USB `506fd82` y arm-none-eabi-gcc 13.2.1. El ZX Spectrum tiene el suyo, `pico-zxspectrum/build.sh`.

### Emuladores que ya existían, en la RP2350-PiZero

Estos emuladores no tienen versión oficial para HW_CONFIG 7, porque se escribieron para HSTX. Los parches los hacen funcionar con PicoDVI: Mega Drive, Super Nintendo, Neo Geo, ColecoVision, CPS1, System 16, Namco System 1, Toaplan, OutRun, Salamander, Contra, Double Dragon, Rastan, RoboCop, RoboCop 2, Tortugas Ninja y Bubble Bobble. Los programas son de Frank y de sus autores originales; aquí solo están los cambios.

```sh
pizero-ports/apply.sh pico-neogeo work    # lo descarga en su versión y aplica los parches
cd work/pico-neogeo && ./bld.sh -2 -b -c 7
```

Casi todos llevan el mismo overclock.

Otros doce sí tienen versión oficial para esta placa, y aquí ganan la elección entre HDMI e ILI9341: NES, Master System y Game Gear, Game Boy, PC Engine, Pac-Man, Commodore 64, TI-99/4A, 1943, Galagino, Phoenix, Moon Cresta y Dragon's Lair. Lo mismo pasa con pico-bootLoader. Mira [pizero-ports](pizero-ports) (en inglés).

### Los cambios en pico_shared y pico_lib

Están pensados para no cambiar nada en un programa o una placa que no los pida:

- PicoDVI puede ir a 504 MHz con el reloj TMDS dividido entre dos, y puede dejar el core1 a un programa (`FRENS_PICODVI_CORE1_TASK`): la imagen se codifica desde una interrupción. Así queda sitio para una placa de sonido, como con HSTX.
- El framebuffer de PicoDVI puede guardar RGB555, y las filas de más de 320 píxeles se estrechan, de modo que los programas escritos para HSTX funcionan ahí.
- flashstore funciona con PicoDVI.
- Las scanlines no pierden filas cuando la imagen tiene más de 240. Este cambio también se nota en placas que no cambian nada más.
- El programa puede activar `FF_USE_FASTSEEK`. Lo usa el reproductor de laserdisc: sin él, un salto hacia atrás recorre la FAT desde el principio.
- `drivers/lcd_auto` busca una ILI9341 al arrancar en HW_CONFIG 7 y ocupa el sitio de PicoDVI, con sonido I2S y táctil: [cómo funciona](docs/SCREEN.md#how-it-works) (en inglés).
- Tipos de ajustes `CPC` y `MSX`. `bld.sh` respeta un `PROJECT` ya definido.

## Qué se ha probado

- **En la placa (HW_CONFIG 7):** al menos un juego de cada programa, probado por Jose hasta el 26 de diciembre de 2026, y el teclado en pantalla del Amstrad CPC y del ZX Spectrum. No todos los juegos.
- **En un PC:** los juegos de arcade se han comparado con MAME, imagen y sonido, cuando se tenía el set.
- **La ILI9341, nueva en la v0.9:** en una RP2350-PiZero real con un módulo rojo de 2,8" funciona, probado por Jose el 25 de diciembre de 2026; no con todos los programas. Que elija entre el HDMI y la pantalla, y que la apague (v0.9.1), también funciona ahí, probado el 27 de diciembre de 2026. Faltan por probar el sonido I2S y el táctil. Antes, en simuladores del RP2350, uno de ellos con un modelo de la pantalla hasta sus pines SPI. Un juego de cada uno de los 22 programas de arcade, el CPC, el MSX, el Spectrum, Dragon's Lair y el bootloader; de los demás, el arranque y el menú. El táctil se ha probado en el bootloader y con los teclados, no en los juegos de laserdisc.
- **Velocidad:** en una placa simulada, uno o varios juegos de cada programa: mira [pico-arcade](pico-arcade/README.md#speed) (en inglés).
- **Las cajas y la batería:** nada. No se han impreso ni montado.
- **En otras placas:** nada. Ahí hay que mirar la memoria y la velocidad.
- **Sin medir la velocidad:** Quartet, Wrestle War, Flying Shark y los juegos de Data East con un 8751.

Mira también el [CHANGELOG](CHANGELOG.md).

## Agradecimientos

A **Frank Hoedemakers** antes que a nadie. Suyos son el bootloader, el menú, los ajustes y el código común de todos los programas de aquí, y también los programas de los que salen varios de estos. Sin su trabajo, compartido con todos, nada de esto existiría; el mérito es suyo. Gracias, Frank.

También a MAME y sus autores, fruit-bat (ZX Spectrum), Dan Cogliano (ColecoJam), Till Harbaum y GalaginoPlus, Matt Ownby y el equipo de Hypseus, y los autores que se nombran en la licencia de cada carpeta.

Por Jose ([SolverTwins](https://github.com/SolverTwins)). Los programas se han escrito con Claude, de Anthropic.

## Licencia

GPL v3, mira [LICENSE](LICENSE). Algunas partes conservan la licencia de sus autores, indicada en los archivos y carpetas, y cada parche sigue la licencia del proyecto al que se aplica. Los juegos, sus nombres y sus imágenes son de sus dueños.
