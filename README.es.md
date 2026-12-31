# pico-bootLoader-extra

[English](README.md) · **Español**

Más juegos de recreativa, de laserdisc, consolas y ordenadores para el [pico-bootLoader](https://github.com/PicoPlus-devel/pico-bootLoader) de Frank Hoedemakers, en la **Waveshare RP2350-PiZero** (HW_CONFIG 7) con 8 MB de PSRAM. Esta es la portada: el paquete completo para la tarjeta está en las [Releases](https://github.com/SolverTwins/pico-bootLoader-extra/releases), y cada programa tiene su propio repositorio.

**Gracias, Frank.** Todo esto se apoya en su trabajo: el boot loader, pico_shared, pico_lib, los menús, el sonido y los emuladores de los que salieron estos programas. Él hizo primero lo difícil y lo compartió con todos. El mérito es suyo. Si te gusta esto, mira antes [sus proyectos](https://github.com/PicoPlus-devel).

![Doce de los juegos](docs/images/arcade.png)

**No se incluye ni se ofrece ninguna ROM, BIOS ni laserdisc.** Tienes que usar los tuyos, y tener derecho a usarlos es cosa tuya.

> **Overclock: lee esto antes.** Casi todos estos programas ponen el RP2350 a **504 MHz y 1,70 V**. Ese voltaje queda muy fuera de lo que especifica el fabricante y a la larga puede dañar la placa. No todos los chips arrancan a esa velocidad. Y **no todas las pantallas dan imagen**: unas van bien, en otras tiembla o se corta, y algunas teles no enseñan nada. Por eso Frank no publica programas así para esta placa, y hace bien en ser prudente. Los usas bajo tu responsabilidad. Los que abajo ponen 252 MHz no llevan overclock.

## Los programas

| Repositorio | Qué es | Reloj |
|---|---|---|
| [pico-arcade](https://github.com/SolverTwins/pico-arcade) | 36 programas con 500 juegos de recreativa por marcas, y el **Arcade finder**, una lista con todos los de la tarjeta | 504 MHz |
| [pico-gradius2](https://github.com/SolverTwins/pico-gradius2) | Gradius II, Vulcan Venture, Devil World y Gradius III | 504 MHz |
| [pico-laserdisc](https://github.com/SolverTwins/pico-laserdisc) | Space Ace, Dragon's Lair y otros seis juegos de laserdisc, con el conversor para el PC | 252 MHz |
| [pico-atari](https://github.com/SolverTwins/pico-atari) | Atari 2600, 5200 y 7800 | 504 MHz |
| [pico-vectrex](https://github.com/SolverTwins/pico-vectrex) | Vectrex | 504 MHz |
| [pico-intellivision](https://github.com/SolverTwins/pico-intellivision) | Intellivision, con Intellivoice y ECS | 504 MHz |
| [pico-cpc](https://github.com/SolverTwins/pico-cpc) | Amstrad CPC 6128 | 504 MHz |
| [pico-msx](https://github.com/SolverTwins/pico-msx) | MSX y MSX2 | 504 MHz |
| [pico-zxspectrum](https://github.com/SolverTwins/pico-zxspectrum) | ZX Spectrum, de fruit-bat, adaptado a esta placa y al boot loader | 252 MHz |

En cada uno están sus juegos o cartuchos, los archivos que necesita, los mandos, lo que se sabe que falla y cómo se compila. **¿Un juego va mal?** Abre una incidencia en el repositorio de su programa, y así se puede seguir cada fallo.

Nemesis, Gradius, TwinBee, Green Beret, Track & Field, Time Pilot '84 y los demás juegos que estaban en `picoKonami` y `picoGradius` ya están en los programas de Frank, [pico-galagino](https://github.com/PicoPlus-devel/pico-galagino) y [pico-salamander](https://github.com/PicoPlus-devel/pico-salamander), v1.0. El paquete lleva los suyos, y solo se les ha añadido el arranque desde el finder.

Aquí:

| Carpeta | Qué es |
|---|---|
| [`pizero-ports`](pizero-ports) | Parches para compilar los programas de Frank en esta placa: Neo Geo, CPS1, Super Nintendo, Mega Drive y más |
| [`patches`](patches) | Los cambios en pico_shared y pico_lib |
| [`sd-extra`](sd-extra) | Los scripts que preparan la tarjeta |
| [`cases`](cases) | Dos cajas de prueba para imprimir en 3D, y cómo conectar una batería |
| [`docs`](docs/SCREEN.es.md) | Una pantalla ILI9341, con sonido y táctil: cableado |

[GAMES.txt](GAMES.txt) tiene todos los juegos de recreativa, con su carpeta y sus sets de MAME.

## Lo nuevo de la v0.9.6

> **Todavía no se ha probado en una placa.** Los juegos se han comparado en el PC con la versión anterior, y algunos programas se han arrancado en un simulador de la placa. Si algo va mal, los fuentes de la v0.9.5 están en la rama `v0.9.5` de cada repositorio.

- **El menú gráfico nuevo de Frank**, de pico_shared v1.0, en todos los programas. Con su permiso.
- **El Arcade finder es nuevo**, con el mismo aspecto: capturas, información de cada juego, favoritos, filtros y la A a la Z abajo.

![El Arcade finder](docs/images/finder.png)

- **Los programas de Frank en su v1.0**, entre ellos Neo Geo Pocket y Neo Geo Pocket Color, y los discos de Neo Geo CD en pico-neogeo.
- **Muchos juegos son más rápidos.** Los más lentos que han salido en la placa (Final Blow, Mat Mania, Mania Challenge, The New Zealand Story) y otros que han aparecido al medirlos todos. Lo que tarda en dibujar una imagen, en el simulador:

| Juego | v0.9.5 | v0.9.6 |
|---|---|---|
| Mania Challenge | 511 ms | 6 ms |
| Football Champ | 77 ms | 22 ms |
| Dead Connection | 42 ms | 8 ms |
| Buggy Challenge | 37 ms | 11 ms |
| Thunder & Lightning | 26 ms | 9 ms |
| Twin Hawk | 21 ms | 8 ms |

- **Sonido:** se guarda más por adelantado, contra los chasquidos que salían cuando una imagen tardaba demasiado.
- **Imágenes anchas** (CPS1, R-Type, Side Arms...): las columnas que se perdían ahora se mezclan, y las letras salen enteras.

Todos los cambios están en el [CHANGELOG](CHANGELOG.md).

## Instalar

1. Prepara la tarjeta con [pico-bootLoader](https://github.com/PicoPlus-devel/pico-bootLoader).
2. Baja el paquete completo de las [Releases](https://github.com/SolverTwins/pico-bootLoader-extra/releases) y copia lo que hay en su carpeta `SD` a la raíz de la tarjeta.
3. En Windows, ejecuta `extra\Instalar_y_descargar.bat` en la tarjeta. Pone en orden los menús, ofrece borrar los programas de versiones anteriores y copia los juegos que hagan falta de las carpetas tuyas que le digas.
4. Con una ILI9341, el boot loader también tiene que conocerla: mantén pulsado BOOT al conectar la placa al PC y copia el `.uf2` de la carpeta `BOOTLOADER` en la unidad que aparece. Sigue funcionando con HDMI.

### Mandos

| Botones | Recreativas |
|---|---|
| SELECT | Moneda |
| START | Empezar |
| Mando de NES: B, A | Botones 1 y 2 |
| SELECT + START | Ajustes: opciones de la máquina, imagen, sonido, salir del juego |
| START + A | Imágenes por segundo |

## HDMI o una pantalla pequeña

El mismo `.uf2` vale para la tele y para una pantalla ILI9341 de 320x240. Cada programa mira al arrancar: con un cable HDMI conectado todo va a la tele, y sin él a la pantalla. No hay que elegir nada. El sonido (un amplificador MAX98357A) y el táctil son opcionales.

![Cableado](docs/images/screen-wiring.png)

Más en [docs/SCREEN.es.md](docs/SCREEN.es.md). En [`cases`](cases) hay dos prototipos para imprimir. Lee [lo de la batería](cases/README.es.md) antes de conectar una: con la polaridad al revés la placa se destruye.

## Qué está probado

- **En la placa:** con la v0.9.5, algunos de los programas de recreativa, Vectrex e Intellivision, por Jose el 31 de diciembre de 2026; lo que salió está en las notas de cada repositorio. Con la v0.9.6, nada todavía.
- **En el PC:** los juegos de recreativa se compararon con MAME, imagen y sonido, cuando había ROM.
- **En otras placas:** nada. El código conserva lo que necesitan las placas HSTX, pero no lo ha probado nadie.

## Compilar

Cada repositorio se compila solo: `./prepare.sh` una vez y luego `./bld.sh -2 -b -c 7`. Para los programas de Frank:

```sh
pizero-ports/apply.sh pico-neogeo work
cd work/pico-neogeo && ./bld.sh -2 -b -c 7
```

## Gracias

A **Frank Hoedemakers** antes que a nadie: sin su trabajo, compartido con todos, nada de esto existiría.

También a MAME y sus autores, fruit-bat (ZX Spectrum), Dan Cogliano (ColecoJam), Till Harbaum y GalaginoPlus, Matt Ownby y el equipo de Hypseus, y los autores que se nombran en la licencia de cada carpeta.

De Jose ([SolverTwins](https://github.com/SolverTwins)). Los programas se han escrito con Claude, de Anthropic.

## Licencia

GPL v3, en [LICENSE](LICENSE). Algunas partes conservan la licencia de sus autores, que se nombran en los archivos y carpetas, y cada parche sigue la del proyecto al que se aplica. Los juegos, sus nombres y sus imágenes son de sus dueños.
