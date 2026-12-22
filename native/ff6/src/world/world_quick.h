/* world_quick.h: what a quick save keeps of the world map (system/quick_save.h). */
#ifndef FF6_WORLD_QUICK_H
#define FF6_WORLD_QUICK_H

#include "system/types.h"

/* How the party travels. Its square, the map and the way it faces are in `game`. */
typedef struct WorldQuickPlace {
    u8 travel;                          /* TRAVEL_ */
    u16 heading, height;                /* of the airship */
    bool small_map_hidden;
} WorldQuickPlace;

bool WorldQuickAllowed(void);           /* asked while a main loop of the world map rests */
void WorldQuickNote(WorldQuickPlace *place);            /* and into `game` */
void WorldQuickReturn(const WorldQuickPlace *place);    /* into map_change, for the field to hand over to the world */

#endif
