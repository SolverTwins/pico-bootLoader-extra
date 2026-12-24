#include "game.h"

ldplayer_t ld_player;
uint32_t ld_overlay_serial;
uint8_t ld_overlay_rgb[32][3];
bool ld_blank;
uint8_t *ld_ext;
void (*ld_trace)(const char *what, uint32_t value);

extern const ld_game_t game_ace, game_cliff, game_cobra, game_dlair, game_dlair2, game_mach3, game_sdq, game_uvt;
const ld_game_t *const ld_games[] = {&game_cliff, &game_cobra, &game_dlair, &game_dlair2, &game_mach3, &game_ace, &game_sdq, &game_uvt};
const int ld_ngames = 8;
