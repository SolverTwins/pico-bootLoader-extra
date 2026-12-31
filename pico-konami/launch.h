// Starts another program of the card: launch.cpp
#pragma once
#include <stdint.h>
// Where the finder (picoBuscador) is on the card, and where it keeps its things
#define LAUNCH_STR_(x) #x
#define LAUNCH_STR(x) LAUNCH_STR_(x)
#define FINDER_NAME "extra_Buscador_PSRAM.uf2"
#define FINDER_DIR "/BUSCADOR"
#define EMU_DIR "/emu/" LAUNCH_STR(HW_CONFIG)
// Writes the .uf2 at `path` over this program and starts it. rom, which may be null, is what
// it is to start at once: it goes to /currentloadedrom.txt, as pico_shared's own programs do.
// Returns only when it cannot: the reason.
const char *launchProgram(const char *path, const char *rom, void (*progress)(int percent));
// In the programs that the finder starts. First of all in main():
void launchReadMark();
// With the card mounted: the game to start at once, the last part of its path ("PUNCHOUT"), or null
const char *finderGame();
// Whether the finder started this, and then: back to it. It returns if there is nothing to go back to.
bool finderActive();
void finderBack();
