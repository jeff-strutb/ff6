/*
 * pause.h: the pause screen. Escape, or either player's pause control, stops the game wherever it is: the updates of
 * the game do not run, the sound holds, and the picture stays as it was under the screen. On it the players choose the
 * key and the controller button of everything they can do, each on a page of his own; under these lie the few buttons:
 * back to the game, the usual controls, the quick save and loading it, full screen or a window, the language, the title,
 * and the end of the program. The quick save is shown, before it is written over or loaded, as the menu shows a saved game.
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
