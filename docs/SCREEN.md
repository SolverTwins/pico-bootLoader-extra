# HDMI or an ILI9341, with the same program

*En español: [SCREEN.es.md](SCREEN.es.md)*

On the Waveshare RP2350-PiZero (HW_CONFIG 7) every program looks at boot for an ILI9341 and for a monitor on the mini HDMI connector. One `.uf2` for both.

| At boot | Picture | Sound |
|---|---|---|
| HDMI cable connected | Monitor or television; the panel is switched off | HDMI |
| Panel, and nothing on HDMI | Panel | I2S amplifier |
| No panel | HDMI, as before | HDMI |

**State:** works on a real RP2350-PiZero with a red 2.8" module (25 December 2026): 63 MHz without errors, right colours, 60.08 Hz measured from the panel itself. Not every program has been tried there, and the I2S sound and the touch screen have only been seen in simulators so far.

## Wiring

![Wiring](images/screen-wiring.png)

| Panel | GPIO | | Touch, optional | GPIO | | MAX98357A, optional | GPIO |
|---|---|---|---|---|---|---|---|
| CS | 17 | | T_CLK | 18 | | DIN | 25 |
| RESET | 21 | | T_DIN | 19 | | BCLK | 26 |
| DC | 20 | | T_DO | 16 | | LRC | 27 |
| SDI / MOSI | 19 | | T_CS | 23 | | | |
| SCK | 18 | | T_IRQ | 24 | | | |
| LED | 22, or 3V3 | | | | | | |
| SDO / MISO | 16, needed: the panel answers here | | | | | | |

NES and SNES pads stay on 5, 6, 9 and 10, 12, 11. At boot the panel pins are driven for some 70 ms while the program looks for it; mind that if you have something else there.

The amplifier must have an I2S input. The PAM8403 and the like are analogue and do not work here.

## With a monitor connected

HDMI goes first, so a handheld plays on the television when you plug it in. It is decided at boot: connect the cable, then switch on. To change it later, switch off and on.

- **LED on GPIO 22:** the light of the panel goes off as well. With LED on 3V3 it cannot be switched off, and the panel is painted black.
- **A television that is off** counts as connected while its cable is plugged in.
- **To use the panel all the same:** pull the HDMI cable out, or hold a finger on the glass while you switch on (it needs T_IRQ). That lasts until the power goes.

New in v0.9.1, and tried on a real RP2350-PiZero with an LG monitor. The voltages measured there on the wire it goes by: 3.29 V with the cable, monitor on or off, and 0.03 V without.

## Volume

With the panel in use, the settings menu of the programs has a **Volume** line for the I2S amplifier: 16 is the sound as it comes, 23 the loudest and -63 silence. A tune plays while the line is selected, so you hear each step. SAVE keeps it in `/volume.txt`, and **every program uses that one**, also ColecoJam and the ZX Spectrum, which have no Volume line for it of their own. On HDMI the line is hidden: use the volume of the television.

New in v0.9.2, and only tried in a simulator so far.

## `/lcd.txt`, optional

    SPEED=31     MHz, for long wires; 63 is the default
    ROTATE=1     turned by 180 degrees
    HDMI=1       leave the panel alone

The ZX Spectrum takes SPEED and ROTATE, ColecoJam only ROTATE.

## If the picture stays on HDMI

If no HDMI cable is connected, the panel does not answer. Look at SDO (MISO) on GPIO 16 first, and count the pins from VCC: one wire out of place moves all the others. A panel that is lit white has power but no picture; a dark one lacks LED, VCC or GND. Modules whose chip does not give the number 9341 are found as well: they are known by their answer to the command 0A.

## Touch

![Touch](images/screen-touch.png)

The boot loader calibrates the panel at the first touch (three crosses) and writes `/touch.txt`; five seconds with a finger on the glass does it again. The touch screen then works as buttons of the first wired pad: top left SELECT + START (settings), top right SELECT (coin), bottom right START, bottom left B. In menus and in the laserdisc games the rest of the screen is a d-pad with A in the middle. The CPC, the MSX and the Spectrum have a keyboard on the screen whose keys can be tapped.

## How it works

- `pico_shared/drivers/lcd_auto` (in `patches/pico_shared.patch`) looks for the panel, sends the framebuffer by DMA from interrupts of core1, gives the program its 60.000 Hz vertical sync and empties the audio ring into an I2S state machine. The panel layer and the tick are Frank Hoedemakers' own `drivers/ili9341`.
- The board leaves the hot plug pin of HDMI open. But a monitor pulls the clock of its EDID up (GPIO 45): pulled down and let go, the wire comes back up when there is one.
- `dvi::DVI` gets a `noOutput` flag: the object is there, with its audio ring and its frame counter, but claims no PIO, no DMA and no TMDS buffers. The programs do not notice.
- A frame is written column by column, in the direction of the panel's refresh, and starts where the refresh cannot cross it.
- 320x240 at 63 MHz takes 19.6 ms, 51 frames a second. Black borders are found every frame and left out, so a 256x224 game reaches 60.
- HDMI reads a row just after it was drawn; the panel is read at any moment. With a panel the arcade programs draw each band of 16 rows beside the framebuffer and copy it whole (`lcd_auto_band()`), as Frank does on his boards with a screen, so nothing is seen half drawn.
- All the code of the interrupts is in SRAM, so the picture stays while the flash is written: the boot loader shows its progress bar on the panel.
- The ZX Spectrum has its own video library; there the same engine shows a framebuffer that `ZxPanelRenderLoop.cpp` draws.
