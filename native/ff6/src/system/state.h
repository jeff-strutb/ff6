/*
 * state.h: the game's state, kept as one for run-ahead.
 *
 * The picture shows the game some updates ahead of itself (system.h), after which all that those updates changed is put
 * back. So the engine has to be told of everything they can change, and that is told here, whole:
 *
 *  - Every variable of the game, wherever it is declared. The build has them all lie together
 *    (system/state_section.h), so that a new one is kept with no word said about it.
 *  - What is made while the game runs, which is made with state_room and nothing else: tiles, maps, values by line.
 *
 * What does not belong to the game's state lies apart, by its file (NOT_STATE in CMakeLists.txt): the sound program and
 * its synthesizer, which run on the audio thread; the pause screen; what drawing the picture needs for itself; and the
 * game's data, which never changes. A routine of the game that runs in update() keeps nothing in those files.
 */
#ifndef FF6_STATE_H
#define FF6_STATE_H

#include "system/types.h"

/* STATE_IS_KEPT is 1 where the compiler can lay the variables together, and 0 where it cannot: there the game never
   runs ahead. CMakeLists.txt says which. */

void state_start(void);                 /* once, before anything of the game */
void *state_room(size_t bytes);         /* zeros, there until the program ends */
void state_update_ends(void);           /* at the end of each real update: what was made in it is kept from now on */

#endif
