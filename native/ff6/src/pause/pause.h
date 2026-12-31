/*
 * pause.h: the pause screen. Escape, or either player's pause control, stops the game wherever it is: the updates of
 * the game do not run, the sound holds, and the picture stays as it was under the screen. On it is a list: back to
 * the game, the quick save and loading it, the guide, the settings, the title, and the end of the program. Beside it
 * the players choose the key and the controller button of everything they can do, and a line at the foot says what
 * the chosen item is, or how it stands. The quick save is shown, before it is written over or loaded, as the menu
 * shows a saved game.
 */
#ifndef FF6_PAUSE_H
#define FF6_PAUSE_H

#include "nshvc/nshvc.h"
#include "system/types.h"

/* Once an update, after controls_read. True while the screen is up, and the game is to stand still. */
bool pause_update(const nshvc_input *input);
bool pause_is_up(void);
void pause_draw(void);                  /* over the picture */

#endif
