/*
 * pause_guide.h: the guide, a page of the pause screen. It has sections, side by side, and each has a list of entries
 * with a text below: at first only a hint, and what is to be done when the entry is chosen. An answer that was shown
 * stays shown until it is put away: guide.sav keeps it, beside the saved games and for all of them. What is in the
 * sections is guide_facts.c's.
 */
#ifndef FF6_PAUSE_GUIDE_H
#define FF6_PAUSE_GUIDE_H

#include "pause/pause_art.h"
#include "system/types.h"

void guide_open(void);                  /* finds out what is to be told, at the section where it was left */
void guide_move(u8 moves);              /* PAUSE_ directions: another entry, another section */
void guide_choose(void);                /* the answer, the rest of it, and the hint again */
/* What a click or a finger means at a dot of the screen; false: it goes back. */
bool guide_touch(int across, int down);
void guide_draw(ArtScreen *screen);

#endif
