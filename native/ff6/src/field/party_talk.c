/* party_talk.c: the party speaking to, or examining, whatever stands before it. */
#include "data/field_objects_tables.h"
#include "field/field_events.h"
#include "field/field_frame.h"
#include "field/field_map.h"
#include "field/field_objects.h"
#include "input/pads.h"

/* Whether the party can speak to an object from the ground it stands on. From where both floors meet it can to anybody
   but one on a bridge. */
static bool levels_meet(const Object *object)
{
    switch (leader_tile_floors & FLOOR_BITS) {
    case FLOOR_UPPER:
        return object->level != FLOOR_LOWER;
    case FLOOR_LOWER:
        return (object->level & FLOOR_LOWER) != 0;
    case FLOOR_EITHER:
        return (object->level & FLOOR_BRIDGE) == 0;
    default:
        return object->level == party_level || (party_level == FLOOR_UPPER && object->level == FLOOR_BRIDGE);
    }
}

/* Button A is down, the screen fully bright, and nothing else goes on. */
static bool free_to_act(void)
{
    return fade_brightness == FULL_BRIGHTNESS && !field_menu_wanted && !map_wanted && !event_running()
        && leader_object()->movement.mover == MOVED_BY_PLAYER && dialog_window_state == DIALOG_WINDOW_NONE
        && (buttons.held & BUTTON_A);
}

/* The object the party speaks to, NULL for none: the one on the tile in front of it, or, if there is none it can reach,
   the one beyond a counter. */
static Object *find_partner(void)
{
    Object *leader = leader_object();
    MapPlace ahead = ObjectTileAhead(leader, (Direction)(DIRECTION_UP + leader->facing));
    u8 who = object_on_tile[ahead.y][ahead.x];
    TileStep step = direction_steps[DIRECTION_UP + leader->facing];
    u8 floors;

    if (who != TILE_FREE && who != object_number(leader)) {
        if (objects[who].movement.acts_on_touch) {
            return NULL;
        }
        if (levels_meet(&objects[who])) {
            return &objects[who];
        }
    }

    floors = tile_floors[layer_layouts[LAYER_1][ahead.y][ahead.x]];
    if (floors == FLOOR_WALL || (floors & FLOOR_BITS) != FLOOR_BITS) {
        return NULL;
    }
    who = object_on_tile[(u8)(ahead.y + step.y) & layer1_mask_y][(u8)(ahead.x + step.x) & layer1_mask_x];
    return who != TILE_FREE ? &objects[who] : NULL;
}

/*
 * @routine C0:46F4 FieldPartyTalk
 * WHAT IT DOES: If button A is down and the party is free to act, starts the event of the person or thing on the
 * tile in front of it, also from the far side of a counter.
 * HOW: The object found turns towards the party, unless it keeps its facing, and both are held still for the event.
 */
void FieldPartyTalk(void)
{
    Object *party = leader_object();
    Object *object;

    if (!free_to_act()) {
        return;
    }
    object = find_partner();
    if (object == NULL || object->movement.mover == MOVED_BY_EVENT) {
        return;
    }
    object->movement_kept = (ObjectMovement){ .mover = object->movement.mover };
    object->look.facing_kept = object->facing;
    if (!object->movement.keeps_facing) {
        ObjectFace(object, (party->facing + 2) & 3);
    }
    object->movement.mover = MOVED_BY_EVENT;
    event_start(object->event);

    party->movement_kept = party->movement;
    party->movement = (ObjectMovement){ .mover = MOVED_BY_EVENT };
    MapNameCloseWindow();
}
