# Changes to pico_shared and pico_lib

`prepare.sh` applies them, and `pizero-ports/apply.sh` too. They were made on Frank Hoedemakers' [pico_shared](https://github.com/PicoPlus-devel/pico_shared) at `a99f79e` and [pico_lib](https://github.com/PicoPlus-devel/pico_lib) at `a5f1ca9`. The [readme of the project](../README.md#the-changes-to-pico_shared-and-pico_lib) lists what they do.

They are meant to change nothing for a program or a board that does not ask for them. The one that shows elsewhere is a correction: scanlines lost rows when a picture was taller than 240.
