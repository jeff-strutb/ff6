/* field_watch.h: people of a map who see the party's leader or are overheard by him, by order of an event script. */
#ifndef FF6_FIELD_WATCH_H
#define FF6_FIELD_WATCH_H

#include "field/field_events.h"

void field_watch_reset(void);           /* nobody watches, and the menu button opens the menu: a game begins */
void field_watchers_forget(void);       /* nobody watches: a new map */
void field_watchers_look(void);         /* once a turn, after leader_tile is worked out */
/* Starts a script now if the player leads and no other script runs; false if not. */
bool field_watch_start(u32 script);
/* The menu button is pressed: true if a script has begun in the menu's place. */
bool field_menu_script_start(void);

EventCommand EventWatch, EventWatchEnd, EventMenuScript;

#endif
