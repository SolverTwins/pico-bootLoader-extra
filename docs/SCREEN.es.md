# HDMI o una ILI9341, con el mismo programa

*In English: [SCREEN.md](SCREEN.md)*

En la Waveshare RP2350-PiZero (HW_CONFIG 7) cada programa pregunta al arrancar si hay una ILI9341. Si contesta, la imagen va a ella y el sonido a un amplificador I2S. Si no, todo sale por el mini HDMI, como antes. Un solo `.uf2` para las dos cosas.

**Estado:** funciona en una RP2350-PiZero real con un módulo rojo de 2,8" (25 de diciembre de 2026): 63 MHz sin errores, colores correctos y 60,08 Hz medidos en la propia pantalla. No se han probado ahí todos los programas, y el sonido I2S y el táctil, por ahora, solo se han visto en simuladores.

## Cables

![Cables](images/screen-wiring.es.png)

| Pantalla | GPIO | | Táctil, opcional | GPIO | | MAX98357A, opcional | GPIO |
|---|---|---|---|---|---|---|---|
| CS | 17 | | T_CLK | 18 | | DIN | 25 |
| RESET | 21 | | T_DIN | 19 | | BCLK | 26 |
| DC | 20 | | T_DO | 16 | | LRC | 27 |
| SDI / MOSI | 19 | | T_CS | 23 | | | |
| SCK | 18 | | T_IRQ | 24 | | | |
| LED | 22, o 3V3 | | | | | | |
| SDO / MISO | 16, imprescindible: por aquí contesta | | | | | | |

Los mandos de NES y SNES siguen en 5, 6, 9 y 10, 12, 11. Al arrancar, el programa usa los pines de la pantalla unos 70 ms para buscarla; tenlo en cuenta si tienes otra cosa ahí.

El amplificador tiene que tener entrada I2S. Los PAM8403 y parecidos son analógicos y no sirven aquí.

## `/lcd.txt`, opcional

    SPEED=31     MHz, para cables largos; lo normal es 63
    ROTATE=1     girada 180 grados
    HDMI=1       no usar la pantalla

El ZX Spectrum hace caso de SPEED y ROTATE; ColecoJam, solo de ROTATE.

## Si la imagen sigue saliendo por HDMI

La pantalla no contesta. Mira primero SDO (MISO), en el GPIO 16, y cuenta los pines desde VCC: un cable corrido mueve todos los demás. Si está iluminada en blanco, le llega corriente pero no imagen; si está apagada, falta LED, VCC o GND. También se reconocen los módulos cuyo chip no da el número 9341: contestan a la orden 0A.

## Táctil

![Táctil](images/screen-touch.es.png)

El bootloader lo calibra al primer toque (tres cruces) y escribe `/touch.txt`; con el dedo cinco segundos en el cristal se repite. Después funciona como botones del primer mando de cable: arriba a la izquierda SELECT + START (ajustes), arriba a la derecha SELECT (moneda), abajo a la derecha START y abajo a la izquierda B. En los menús y en los juegos de laserdisc, el resto de la pantalla es una cruceta con A en el centro. El CPC, el MSX y el Spectrum tienen un teclado en pantalla cuyas teclas se pueden tocar.

El funcionamiento por dentro está en [la versión en inglés](SCREEN.md#how-it-works).
