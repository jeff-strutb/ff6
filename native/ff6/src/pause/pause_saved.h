/*
 * pause_saved.h: the pause screen's page that shows the quick save: the menu's own screen that asks about a saved game
 * (MenuSaveAskDraw and MenuLoadAskDraw), in that game's window design and colours: the party with portraits, levels, hit
 * and magic points and what ails them, the play time, the steps and the money.
 */
#ifndef FF6_PAUSE_SAVED_H
#define FF6_PAUSE_SAVED_H

#include "pause/pause_art.h"
#include "pause/pause_panel.h"

/* Where the two answers stand, in dots. */
enum { SAVED_ANSWERS_X = 26 * LETTER_DOTS, SAVED_YES_Y = 9 * LETTER_DOTS, SAVED_NO_Y = 11 * LETTER_DOTS };

void saved_draw(ArtScreen *screen, const Game *saved, PausePage page);          /* PAGE_CONTROLS is none of its own */

#endif
