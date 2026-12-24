/*
 * The controllers onto the cabinet. After pico-1943's.
 *
 * The games read the face buttons by role, named here as a pad with four face
 * buttons has them in the SNES button layout: Y is the game's button 1, B its
 * 2, A its 3, X its 4 (the shapes of a second joystick: Y left, B down, A
 * right, X up). A pad with two face buttons (NES) plays button 1 on B and 2 on
 * A; so does a pad with four in the NES button layout, with 3 on Y.
 *
 *   SELECT       coin, when released, unless another button was pressed
 *                while it was held (SELECT + START opens the settings menu)
 *   START        1 player start; on the second controller: 2 players
 *   START + A    shows or hides the frame rate
 */
#ifndef MM_PADS_H
#define MM_PADS_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Pad buttons: those of io::GamePadState mapped by the board, the host's
 * keyboard (host_sdl.h uses the same bits). */
#define MM_PAD_A 0x001
#define MM_PAD_B 0x002
#define MM_PAD_X 0x004
#define MM_PAD_Y 0x008
#define MM_PAD_SELECT 0x010
#define MM_PAD_START 0x020
#define MM_PAD_UP 0x040
#define MM_PAD_DOWN 0x080
#define MM_PAD_LEFT 0x100
#define MM_PAD_RIGHT 0x200
#define MM_PAD_COIN 0x400   /* a coin key of its own (host: 5) */
#define MM_PAD_START2 0x800 /* a 2 player start key (host: 2) */
#define MM_PAD_L 0x1000     /* the shoulder buttons: the game's buttons 5 and 6, or */
#define MM_PAD_R 0x2000     /* what turns a rotary joystick */

typedef struct
{
    uint32_t prev, prev2;
    int select_used, select2_used;
    int coin, coin2;
    int wait_release;
    uint32_t frame;
} mm_pads_t;

/* Clears the state; buttons held now count only once released (after the
 * settings menu, which returns with buttons still down). */
void mm_pads_reset(mm_pads_t *s);

/* A pad's buttons by role (see above): as they are for a pad with four face
 * buttons in the SNES button layout (snes_layout), else B plays Y, A plays B
 * and Y plays A. */
uint32_t mm_pads_roles(uint32_t pad, int snes_layout);

/* One frame: the two controllers to MM_* bits. p1 and p2 are the pads'
 * own buttons (coin, start, the menu), g1 and g2 the same by role
 * (mm_pads_roles(), for each pad), which the game plays. *settings is set
 * when SELECT + START was pressed, *fps when START + A was. */
uint32_t mm_pads_map(mm_pads_t *s, uint32_t p1, uint32_t p2, uint32_t g1, uint32_t g2, int rapid, int *settings,
                      int *fps);

#ifdef __cplusplus
}
#endif

#endif
