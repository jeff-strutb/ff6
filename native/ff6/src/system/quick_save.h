/*
 * quick_save.h: the one quick save, which the pause screen makes and loads (pause/pause.h).
 *
 * It is a saved game like the three of the menu, in a file of its own beside theirs (quick.sav), with what those do not
 * need as they are made only where the party may save: where on the map the party and all the others stand, or how it
 * travels over the world. It can be made wherever the main menu could be opened, and in the air and on a chocobo too:
 * not in a battle, a menu or an event. It is loaded from anywhere: the game starts anew, as from power on, and goes to
 * the place at once, without the title.
 */
#ifndef FF6_QUICK_SAVE_H
#define FF6_QUICK_SAVE_H

#include "system/game.h"

/* Where the game rests between two turns, with nothing begun that a quick save would lose. The main loops of the field
   and of the world map say so in each frame that they end; system/main.c forgets it before the next. */
typedef enum QuickPlace { QUICK_NOWHERE, QUICK_ON_MAP, QUICK_ON_WORLD } QuickPlace;
extern QuickPlace quick_place;

void quick_save_start(void);            /* once: reads the file */
const Game *quick_save_game(void);      /* the game in it; NULL for none */

/* ---- for the pause screen ---- */

bool quick_save_allowed(void);
bool quick_save_make(void);             /* over the one there is. False if it could not be written */
void quick_save_load(void);             /* from the next frame on; there has to be one */

/* ---- for power on (field/field_boot.c) ---- */

/* If a quick save is to be loaded: brings it back, with the place it was made at the next to be opened. */
bool quick_save_return(void);

#endif
