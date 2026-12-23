/*
 * quick_save.h: the one quick save, which the pause screen makes and loads (pause/pause.h).
 *
 * It is made anywhere, in a battle, a menu or the middle of a scene too, and loading it goes on from that very frame:
 * it has the whole state of the game (system/state.h) and of the sound program (sound/sound_state.h).
 *
 * That state is of use to the same build of the game alone, with the same data. So the file (quick.sav, beside the
 * saved games) begins with a saved game like the three of the menu, and with what those do not need as they are made
 * only where the party may save: where on the map the party and all the others stand, or how it travels over the world.
 * That much is there when the party stood free on a map or on the world, and any build can load it: the game starts
 * anew, as from power on, and goes to the place at once, without the title.
 */
#ifndef FF6_QUICK_SAVE_H
#define FF6_QUICK_SAVE_H

#include "system/game.h"

/* Where the game rests between two turns, with nothing begun that another build would lose. The main loops of the field
   and of the world map say so in each frame that they end; system/main.c forgets it before the next. */
typedef enum QuickPlace { QUICK_NOWHERE, QUICK_ON_MAP, QUICK_ON_WORLD } QuickPlace;
extern QuickPlace quick_place;

void quick_save_start(void);            /* once: reads the file */
const Game *quick_save_game(void);      /* the game in it; NULL for none */

/* ---- for the pause screen, while the sound is paused and before anything of the frame ---- */

bool quick_save_make(void);             /* over the one there is. False if it could not be written */
bool quick_save_can_load(void);         /* false: there is none, or it is another build's and has no place */
/* The game is that one from the next frame on. False if the file is not good, and then nothing has changed. */
bool quick_save_load(void);

/* ---- for power on (field/field_boot.c) ---- */

/* If a quick save's place is to be loaded: brings it back, with that place the next to be opened. */
bool quick_save_return(void);

#endif
