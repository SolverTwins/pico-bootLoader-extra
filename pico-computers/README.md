# pico-computers

Two programs on pico_shared: **picoCPC** (Amstrad CPC 6128) and **picoMSX** (MSX and MSX2).

    PROJECT=picoCPC EXTRA_CMAKE_ARGS="-DMACHINE=cpc" ./bld.sh -2 -b -c 7
    PROJECT=picoMSX EXTRA_CMAKE_ARGS="-DMACHINE=msx" ./bld.sh -2 -b -c 7

`cpc/` and `msx/` are the machines, `core/` the Z80 and the AY-3-8910, `main.cpp` the menu, keyboard and disks. They add the types `CPC` and `MSX` to `FrensSettings::emulators` (see `../patches/pico_shared.patch`). The machines' own ROMs are read from `/BIOS/CPC` and `/BIOS/MSX` on the card and are not included.

`bash host/mk.sh cpc` builds a version for a PC, with the card's files in the folder that `SD` names.

GPL v3 (`LICENSE`); emu2413 keeps its own licence. Written with Anthropic Claude.
