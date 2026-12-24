# ZX Spectrum

[fruit-bat's pico-zxspectrum](https://github.com/fruit-bat/pico-zxspectrum) (MIT licence), adapted to the Waveshare RP2350-PiZero and pico-bootLoader. The emulator and the credit for it are his. `pico-zxspectrum/` is his source with the changes in it, at commit `499a053`, without his compiled files and pictures. `patches/` has the changes to the repositories it needs, which `build.sh` fetches.

    ./build.sh

What was changed: it is linked for the boot loader, uses USB through PIO-USB and wired NES/SNES pads, reads a key file beside each game ([JoystickCfg.md](pico-zxspectrum/docs/JoystickCfg.md)), and starts tapes by itself. Two faults of RP2350B boards were put right: the pin masks of the DVI output and of the SD card for pins 32 and up, and the reading of GPIO 29, which is D- of the USB port on this board.
