# HDMI o una ILI9341, con el mismo programa

*In English: [SCREEN.md](SCREEN.md)*

En la Waveshare RP2350-PiZero (HW_CONFIG 7) cada programa mira al arrancar si hay una ILI9341 y si hay un monitor en el mini HDMI. Un solo `.uf2` para las dos cosas.

| Al arrancar | Imagen | Sonido |
|---|---|---|
| Cable HDMI conectado | Monitor o televisión; la pantalla pequeña se apaga | HDMI |
| Pantalla pequeña, y nada en el HDMI | Pantalla pequeña | Amplificador I2S |
| Sin pantalla pequeña | HDMI, como antes | HDMI |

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

## Con un monitor conectado

El HDMI va primero, así que una portátil se ve en la tele cuando la enchufas. Se decide al arrancar: conecta el cable y luego enciende. Para cambiar después, apaga y enciende.

- **LED al GPIO 22:** también se apaga la luz de la pantalla pequeña. Con LED a 3V3 no se puede apagar, y se pinta de negro.
- **Una tele apagada** cuenta como conectada mientras tenga el cable puesto.
- **Para usar la pantalla pequeña de todos modos:** quita el cable HDMI, o deja un dedo en el cristal al encender (hace falta T_IRQ). Dura hasta que se quita la corriente.

Nuevo en la v0.9.1, y probado en una RP2350-PiZero real con un monitor LG. Los voltajes medidos ahí en el cable por el que se guía: 3,29 V con el cable, con el monitor encendido o apagado, y 0,03 V sin él.

## Volumen

Con la pantalla pequeña en uso, el menú de ajustes de los programas tiene una línea **Volume** para el amplificador I2S: 16 es el sonido tal cual, 23 el más alto y -63 silencio. Mientras la línea está elegida suena una melodía, así que se oye cada paso. SAVE lo guarda en `/volume.txt`, y **lo usan todos los programas**, también ColecoJam y el ZX Spectrum, que no tienen su propia línea Volume para esto. Por HDMI la línea no sale: usa el volumen de la televisión.

Nuevo en la v0.9.2, y de momento probado solo en un simulador.

## `/lcd.txt`, opcional

    SPEED=31     MHz, para cables largos; lo normal es 63
    ROTATE=1     girada 180 grados
    HDMI=1       no usar la pantalla

El ZX Spectrum hace caso de SPEED y ROTATE; ColecoJam, solo de ROTATE.

## Si la imagen sigue saliendo por HDMI

Si no hay ningún cable HDMI puesto, es que la pantalla no contesta. Mira primero SDO (MISO), en el GPIO 16, y cuenta los pines desde VCC: un cable corrido mueve todos los demás. Si está iluminada en blanco, le llega corriente pero no imagen; si está apagada, falta LED, VCC o GND. También se reconocen los módulos cuyo chip no da el número 9341: contestan a la orden 0A.

## Táctil

![Táctil](images/screen-touch.es.png)

El bootloader lo calibra al primer toque (tres cruces) y escribe `/touch.txt`; con el dedo cinco segundos en el cristal se repite. Después funciona como botones del primer mando de cable: arriba a la izquierda SELECT + START (ajustes), arriba a la derecha SELECT (moneda), abajo a la derecha START y abajo a la izquierda B. En los menús y en los juegos de laserdisc, el resto de la pantalla es una cruceta con A en el centro. El CPC, el MSX y el Spectrum tienen un teclado en pantalla cuyas teclas se pueden tocar.

El funcionamiento por dentro está en [la versión en inglés](SCREEN.md#how-it-works).
