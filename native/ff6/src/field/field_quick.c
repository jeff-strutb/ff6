/* field_quick.c: a map noted for a quick save, and opened again from it as after the menu (field_quick.h). */
#include <string.h>

#include "field/field_events.h"
#include "field/field_quick.h"

/* As for the menu (FieldCheckMenuButton), but the leader may be on his way to a tile. */
bool FieldQuickAllowed(void)
{
    return !event_running() && !map_wanted && !battle_wanted && !field_menu_wanted && !field_fading()
        && touch_state == TOUCH_NONE && dialog_window_state == DIALOG_WINDOW_NONE && !event_flag(FLAG_NO_MENU)
        && leader_object()->movement.mover == MOVED_BY_PLAYER;
}

/* The tile a coordinate comes to with the step that is being taken. */
static u8 tile_reached(s32 place, s16 speed)
{
    enum { TILE = 1 << 12 };

    return (u8)((speed > 0 ? place + TILE - 1 : place) >> 12);
}

/* Between two tiles the leader is noted as having come to the next, with the camera on him: a map opens with him on a
   whole tile. What he finds there he finds when the game goes on. */
static void end_step(Object *leader)
{
    MapPlace tile = { tile_reached(leader->x, leader->speed_x), tile_reached(leader->y, leader->speed_y) };

    object_put(leader, tile);
    ObjectFindTile(leader);
    object_stop(leader);
    ObjectFace(leader, leader->facing);
    leader->pose_drawn = leader->pose;
    leader->direction = DIRECTION_NONE;
    leader->steps_left = 0;
    game.character_tiles[object_number(leader_object())] = tile;
    game.arrival = tile;
    MapPlaceCamera();
}

void FieldQuickNote(FieldQuickPlace *place)
{
    const Object *leader = leader_object();
    u8 level_before = arrival_level;

    ObjectSaveCharacterFlags();
    ObjectSavePalettes();
    ObjectSavePlaces();
    game.map = map_number;
    game.camera_place = map_layers[LAYER_1].middle;
    game.arrival = leader_tile;
    FieldNoteLeader();
    place->level = arrival_level;
    arrival_level = level_before;

    memcpy(place->objects, objects, sizeof place->objects);
    memcpy(place->party_objects, party_objects, sizeof place->party_objects);
    if (!object_on_whole_tile(leader)) {
        end_step(&place->objects[object_number(leader)]);
    }
    place->party_to_restore = party_to_restore;
    place->object_count = map_object_count;
    place->battle_count = map_battle_count;
    place->step_count = map_step_count;
    place->arrival_step_pending = arrival_step_pending;
    place->tile_event_started = tile_event_started;
    place->lamp = field_lamp;
    memcpy(place->open_doors, open_doors, sizeof place->open_doors);
}

/* No event, and random numbers that no other start has. */
static void start_at_rest(void)
{
    EventReset();
    event_random_numbers_start();
    camera_held = false;
}

void FieldQuickReturn(const FieldQuickPlace *place)
{
    start_at_rest();
    memcpy(objects, place->objects, sizeof objects);
    memcpy(party_objects, place->party_objects, sizeof party_objects);
    object_order[0] = game.leader_object;
    ObjectLoadCharacterFlags();
    ObjectRestoreMaps();

    map_number = game.map;
    MapLoadProperties();
    arrival_level = place->level;
    party_to_restore = place->party_to_restore;
    map_object_count = place->object_count;
    map_battle_count = place->battle_count;
    map_step_count = place->step_count;
    arrival_step_pending = place->arrival_step_pending;
    tile_event_started = place->tile_event_started;
    field_lamp = place->lamp;
    memcpy(open_doors, place->open_doors, sizeof open_doors);

    field_same_map = true;
    map_change.how = OPEN_RUNS_SCRIPT;
    FieldStartMap();
}

void FieldQuickReturnToWorld(void)
{
    start_at_rest();
    ObjectRestoreMaps();
    ObjectRestorePlaces();
    FieldRestorePartyObjects();
    FieldGatherWornEffects();
    FieldStartMap();
}
