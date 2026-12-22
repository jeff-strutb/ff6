/* field_quick.h: what a quick save keeps of the map the party is on (system/quick_save.h). */
#ifndef FF6_FIELD_QUICK_H
#define FF6_FIELD_QUICK_H

#include "field/field_frame.h"
#include "field/field_map.h"
#include "field/field_objects.h"

/* All of an open map that stays while a battle or the menu is over it, but for what is in `game`. */
typedef struct FieldQuickPlace {
    Object objects[OBJECTS];
    u8 party_objects[PARTY_PLACES];
    u8 level;                           /* arrival_level: the floor the leader stands on */
    u8 party_to_restore;
    u8 object_count, battle_count;
    u16 step_count;
    bool arrival_step_pending, tile_event_started;
    Lamp lamp;
    u8 open_doors[LAYOUT_ROWS][LAYOUT_COLUMNS];
} FieldQuickPlace;

bool FieldQuickAllowed(void);           /* asked while the field's main loop rests */
void FieldQuickNote(FieldQuickPlace *place);            /* and into `game` */
void FieldQuickReturn(const FieldQuickPlace *place);    /* `game` is back already; the map is opened next */
void FieldQuickReturnToWorld(void);     /* the same for a party on the world map, before WorldQuickReturn */

#endif
