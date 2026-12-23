/*
 * language.h: the two languages of the one game, and changing from one to the other while it is played.
 *
 * The player chooses on the pause screen (pause/pause.h), and the settings keep it (system/settings.h). The game has a
 * language of its own, language_japanese (types.h), which is of its state: a quick save has it, and comes back in it.
 * Where the two are not the same the game changes as soon as what is on the screen can be put into the other words:
 *
 *   on a map       at once: the pictures with writing in them, the map's name, and an open message from its beginning
 *   on the world   at once: nothing is written there
 *   in a menu      between two frames of a screen, which opens anew; one that is fading or sliding first ends that
 *   in a battle    an open command menu closes, the windows are drawn anew, and the menu opens again. A message is
 *                  read to its end before
 *   at the title   the title begins again
 *   in a scene     when it is over
 *
 * Everything else is found anew in the data whenever it is needed (data/data.h).
 */
#ifndef FF6_LANGUAGE_H
#define FF6_LANGUAGE_H

#include "system/game.h"

void language_start(void);              /* once, behind settings_start: reads the data, for the player's language */

/* Before each frame of the game itself, and behind it. A step ahead for the picture has neither. */
void language_update(void);
void language_update_ends(void);

/* Whether the player has chosen the other language and it is still to come. */
bool language_waits(void);
/* The same, for the program that then changes at once: true only in a frame of the game itself. */
bool language_may_change(void);
/* The game is in the player's language from now on, with the names in it. Who calls it draws the screen anew. */
void language_change(void);

/* For what is no part of the game, as the pause screen: the words and letters found from now on are of this language.
   Gives back the one before, which is to be put back. */
bool language_show(bool japanese);

/* ---- the names ----
 *
 * A character is called something in each language, for neither has the other's letters. Game has the names in use,
 * says which language they are in, and keeps the others beside them. Where there is none yet it is the game's own.
 */
void language_names_fit(Game *of);      /* those in use are the present language's: after a game is loaded */
void language_name_given(Game *of, u8 character);       /* he has just been given one of the game's own names */

#endif
