# Two prototype cases, and the battery

*En español: [README.es.md](README.es.md)*

For the Waveshare RP2350-PiZero, to print in 3D. **Neither has been printed or tried yet**: they are first designs, with some sizes taken from photographs. Print the small test piece first, measure your own parts, and correct the numbers at the top of the `.scad` file with [OpenSCAD](https://openscad.org), which is free.

| Folder | What it is | Size | Battery |
|---|---|---|---|
| [`handheld`](handheld) | A folding console with an ILI9341, sound and battery | 96 x 82 x 42 mm, closed | yes |
| [`pad-box`](pad-box) | A box for the television: the board and a LOLIN D32 for wireless pads | 70 x 72 x 32 mm | no, USB-C |

The names of the pieces and the notes in the `.scad` files are in Spanish. PETG is better than PLA, above all in a car in summer.

## The handheld

![The handheld](../docs/images/case-handheld.png)

Parts: the RP2350-PiZero, the red 2.8" ILI9341 module, a MAX98357A amplifier with a flat boxed speaker of 25 x 35 x 6 mm (sold as 2535; take the one of 8 ohm and 2 W), a KCD11 switch, a flat LiPo battery and, if you want wireless pads, a LOLIN D32 with [BlueRetro](https://github.com/darthcloud/BlueRetro).

| File | Piece |
|---|---|
| `plantilla.stl` | Test piece for the screen, 7 g. **Print this one first**: the holes must fit, the glass must sit without force and the picture must be centred. The place of the glass may be 1 or 2 mm out |
| `base.stl` | The lower half |
| `bandeja.stl` | The tray between battery and boards |
| `cubierta.stl` | The cover, with the speaker grille |
| `tapa.stl`, `marco.stl` | The lid and the frame of the screen |

They lie as they are to be printed, without supports: 0.2 mm layers, 4 walls for the hinge, about 110 g in all.

Screws: 8 M3x8 (6 countersunk: four in the frame, two in the cover; 2 plain ones, front and back of the cover), 4 M3x6 (two in the tray, two in the screen), and 2 M3x25 with self-locking nuts for the hinge. The board has none.

1. The battery lies flat on the floor, with its wire to the left. Leave it loose: LiPo cells swell a little over the years.
2. Outside the case, put the board on the four pegs of the tray, USB to the back and microSD to the right, and glue the LOLIN D32 at its corners, USB to the left. Bend the pins you use by 90 degrees, towards the middle of each board.
3. Bring the wire of the battery through the window of the tray and screw the tray down.
4. The switch goes in from outside, on the left. Speaker and amplifier go under the cover. Solder the wires to the amplifier: with its terminal block it does not fit.
5. Bend the pins of the screen over its back, with insulating tape below.

For a speaker of 28 mm round or 30 x 20 mm, up to 14 mm high, set `altavoz = "redondo"` in the `.scad` and make `cubierta` again; nothing else changes.

The signals are those of the [wiring diagram](../docs/SCREEN.md#wiring), touch included. The LOLIN D32 takes the place of the wired pad: its pin 5 goes to GPIO 5, 19 to GPIO 6 and 32 to GPIO 9.

## The battery

![Power with a battery](../docs/images/case-battery.png)

The RP2350-PiZero has a battery connector and a charger of its own, so nothing else is needed.

| | |
|---|---|
| Type | LiPo of one cell, 3.7 V, **with its protection circuit** |
| Biggest size | 80 x 50 x 6 mm (sold as 605080, about 3000 mAh) |
| Lower case | 80 x 50 x 4 mm (405080, about 2000 mAh): set `bat_alto = 5` and `alto_base = 25` and make base, tray and cover again. It is 2 mm less |
| Connector | Two pins, PH 2.0 in Waveshare's diagram |
| Charging | By the USB-C of the board, with the switch on |
| How long it lasts | Not measured |

- **Check the polarity with a multimeter before you plug it in.** Neither the colours nor the order of the wires follow a standard. The wrong way round it destroys the board.
- **Do not leave the tray out.** The solder points under the boards can pierce the battery. Cut those longer than 1.5 mm and put Kapton tape below the boards.
- **Charging current.** The board has an ETA6096, which can be set to 1, 2 or 2.5 A. Waveshare's diagram seems to say 1 A, and that has not been measured. Take a battery that allows it, of 2000 mAh or more, and do not leave the first charge alone.
- **Panel at 3V3.** On battery the panel takes 3V3, with its jumper J1 closed with a drop of solder. After that it must never get 5V. In the general wiring diagram it is the other way: 5V with J1 open.
- **LOLIN D32 at 3V3.** Do not plug in its own USB while that wire is on. To flash it, take the wire off.
- A battery that is swollen, dented or hot is not to be used or charged.

## The box for wireless pads

![The box with the LOLIN D32](../docs/images/case-pad-box.png)

The LOLIN D32 with [BlueRetro](https://github.com/darthcloud/BlueRetro) receives Bluetooth pads and gives them to the board as a wired one. `1_base.stl` and `2_tapa.stl`, without turning and without supports: 0.2 mm layers, 3 walls, 20 % infill. Print the base first and try both boards in it. The pins of the LOLIN must point **up**.

Screws: 4 M2.5x6 for the board and 2 M2.5x12 countersunk, from below. Five female Dupont wires of 10 cm:

| LOLIN D32 | RP2350-PiZero |
|---|---|
| 5 | GPIO 5, clock |
| 19 | GPIO 6, data |
| 32 | GPIO 9, latch |
| USB | 5V. Not BAT, which is beside it |
| GND | GND |

The two holes in the lid are for RUN and BOOT. The sizes of the RP2350-PiZero come from [ugufru's case](https://github.com/ugufru/xroar-waveshare-rp2350-pizero), tried on a real board; those of the LOLIN's USB from a photograph, give or take 0.5 mm.
