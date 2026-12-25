# Dos cajas prototipo, y la batería

*In English: [README.md](README.md)*

Para la Waveshare RP2350-PiZero, para imprimir en 3D. **Ninguna se ha impreso ni probado todavía**: son primeros diseños, con algunas medidas sacadas de fotos. Imprime antes la pieza de prueba, mide tus componentes y corrige los números del principio del archivo `.scad` con [OpenSCAD](https://openscad.org), que es gratis.

| Carpeta | Qué es | Tamaño | Batería |
|---|---|---|---|
| [`handheld`](handheld) | Una consola plegable con ILI9341, sonido y batería | 96 x 82 x 42 mm, cerrada | sí |
| [`pad-box`](pad-box) | Una caja para la televisión: la placa y un LOLIN D32 para mandos inalámbricos | 70 x 72 x 32 mm | no, USB-C |

Mejor PETG que PLA, sobre todo si va a estar en el coche en verano.

## La portátil

![La portátil](../docs/images/case-handheld.es.png)

Componentes: la RP2350-PiZero, el módulo rojo ILI9341 de 2,8", un amplificador MAX98357A con un altavoz plano en su cajita de 25 x 35 x 6 mm (se vende como 2535; coge el de 8 ohmios y 2 W), un interruptor KCD11, una batería LiPo plana y, si quieres mandos inalámbricos, un LOLIN D32 con [BlueRetro](https://github.com/darthcloud/BlueRetro).

| Archivo | Pieza |
|---|---|
| `plantilla.stl` | Prueba para la pantalla, 7 g. **Imprime esta primero**: los agujeros tienen que coincidir, el cristal asentar sin forzar y la imagen quedar centrada. La posición del cristal puede bailar 1 o 2 mm |
| `base.stl` | La mitad de abajo |
| `bandeja.stl` | La bandeja que separa la batería de las placas |
| `cubierta.stl` | La cubierta, con la rejilla del altavoz |
| `tapa.stl`, `marco.stl` | La tapa y el marco de la pantalla |

Ya están colocadas como se imprimen, sin soportes: capa de 0,2 mm, 4 perímetros por la bisagra, unos 110 g en total.

Tornillos: 8 M3x8 (6 avellanados: cuatro del marco y dos de la cubierta; 2 normales, por delante y por detrás de la cubierta), 4 M3x6 (dos de la bandeja y dos de la pantalla) y 2 M3x25 con tuerca autoblocante para la bisagra. La placa no lleva.

1. La batería va plana en el suelo, con el cable hacia la izquierda. Déjala suelta: las LiPo se hinchan un poco con los años.
2. Fuera de la caja, pon la placa en los cuatro pitones de la bandeja, con los USB hacia atrás y la microSD a la derecha, y pega el LOLIN D32 por las esquinas, con el USB a la izquierda. Dobla 90 grados los pines que uses, hacia el centro de cada placa.
3. Saca el cable de la batería por la ventana de la bandeja y atornilla la bandeja.
4. El interruptor entra desde fuera, por la izquierda. El altavoz y el amplificador van debajo de la cubierta. Suelda los cables al amplificador: con la clema no cabe.
5. Dobla los pines de la pantalla sobre su espalda, con cinta aislante debajo.

Para un altavoz redondo de 28 mm, o de 30 x 20 mm, de hasta 14 mm de alto, pon `altavoz = "redondo"` en el `.scad` y vuelve a sacar `cubierta`; lo demás no cambia.

Las señales son las del [esquema de conexiones](../docs/SCREEN.es.md#cables), táctil incluido. El LOLIN D32 ocupa el sitio del mando de cable: su patilla 5 va al GPIO 5, la 19 al GPIO 6 y la 32 al GPIO 9.

## La batería

![Alimentación con batería](../docs/images/case-battery.es.png)

La RP2350-PiZero ya trae conector de batería y cargador, así que no hace falta nada más.

| | |
|---|---|
| Tipo | LiPo de una celda, 3,7 V, **con su circuito de protección** |
| Tamaño máximo | 80 x 50 x 6 mm (se vende como 605080, unos 3000 mAh) |
| Para una caja más baja | 80 x 50 x 4 mm (405080, unos 2000 mAh): pon `bat_alto = 5` y `alto_base = 25` y vuelve a sacar base, bandeja y cubierta. Son 2 mm menos |
| Conector | De dos patillas, PH 2.0 según el esquema de Waveshare |
| Carga | Por el USB-C de la placa, con el interruptor encendido |
| Cuánto dura | Sin medir |

- **Comprueba la polaridad con un polímetro antes de enchufarla.** Ni los colores ni el orden de los cables siguen una norma. Al revés, quemas la placa.
- **No quites la bandeja.** Las puntas de soldadura de debajo de las placas pueden pinchar la batería. Corta las que pasen de 1,5 mm y pon cinta Kapton debajo de las placas.
- **Corriente de carga.** La placa lleva un ETA6096, que se puede ajustar a 1, 2 o 2,5 A. El esquema de Waveshare parece indicar 1 A, y no se ha medido. Usa una batería que lo admita, de 2000 mAh o más, y no dejes sola la primera carga.
- **La pantalla, a 3V3.** Con batería, la pantalla va a 3V3 y con el puente J1 cerrado con una gota de estaño. Desde ese momento no puede recibir 5V nunca. En el esquema general es al revés: 5V con J1 abierto.
- **El LOLIN D32, a 3V3.** No enchufes su USB con ese cable puesto. Para grabarlo, suelta el cable.
- Una batería hinchada, golpeada o caliente no se usa ni se carga.

## La caja para mandos inalámbricos

![La caja con el LOLIN D32](../docs/images/case-pad-box.es.png)

El LOLIN D32 con [BlueRetro](https://github.com/darthcloud/BlueRetro) recibe mandos Bluetooth y se los da a la placa como si fueran de cable. `1_base.stl` y `2_tapa.stl`, sin girar y sin soportes: capa de 0,2 mm, 3 perímetros, 20 % de relleno. Imprime primero la base y presenta las dos placas. Los pines del LOLIN tienen que ir **hacia arriba**.

Tornillos: 4 M2,5x6 para la placa y 2 M2,5x12 avellanados, desde abajo. Cinco cables Dupont hembra-hembra de 10 cm:

| LOLIN D32 | RP2350-PiZero |
|---|---|
| 5 | GPIO 5, reloj |
| 19 | GPIO 6, datos |
| 32 | GPIO 9, latch |
| USB | 5V. No es BAT, que está al lado |
| GND | GND |

Los dos agujeros de la tapa son para RUN y BOOT. Las medidas de la RP2350-PiZero salen de la [caja de ugufru](https://github.com/ugufru/xroar-waveshare-rp2350-pizero), probada en una placa real; las del USB del LOLIN, de una foto, con medio milímetro de margen.
