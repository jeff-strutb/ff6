/* story_choice.h: whose story a game that was won goes on with, by order of an event script. */
#ifndef FF6_STORY_CHOICE_H
#define FF6_STORY_CHOICE_H

#include "field/field_events.h"

void story_choice_reset(void);          /* a defeat brings back the saved game, as usual: a game begins */
/* The party has fallen: true if a script has begun in place of the saved game's return. */
bool field_defeat_script_start(void);

EventCommand EventStoryChoice, EventDressAsLead, EventChapterWon, EventChaptersWon, EventSavedGameAgain,
    EventDefeatScript;

#endif
