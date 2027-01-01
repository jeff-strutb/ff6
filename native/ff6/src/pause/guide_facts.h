/*
 * guide_facts.h: what the guide has in it just now. It goes by the story's flags, the place the party is at, and what
 * they have; names, chests, monsters and what they carry come from the game's tables. It only reads the game's state.
 */
#ifndef FF6_GUIDE_FACTS_H
#define FF6_GUIDE_FACTS_H

#include "system/types.h"

typedef enum GuideSection {
    GUIDE_NEXT,                         /* the next step of the story */
    GUIDE_HERE,                         /* the chests and monsters of this place */
    GUIDE_FRIENDS, GUIDE_ESPER_STONES,
    GUIDE_EIGHT_DRAGONS,                /* only in the World of Ruin */
    GUIDE_TIPS,
    GUIDE_SECTIONS
} GuideSection;

enum { GUIDE_ENTRIES = 40, GUIDE_IDS = 1024 };

typedef struct GuideEntry {
    const char *title, *hint, *answer;  /* until the next gathering */
    u16 id;                             /* the same whenever the entry comes again in its section */
    bool done;                          /* found, beaten or had */
} GuideEntry;

bool guide_has(GuideSection section);
/* Fills in a section's entries, in the language that is shown now, and says how many. There is always one. */
unsigned guide_gather(GuideSection section, GuideEntry entries[GUIDE_ENTRIES]);

#endif
