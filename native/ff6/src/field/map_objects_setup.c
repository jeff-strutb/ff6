/* map_objects_setup.c: setting up a map's objects, from their records and onto the map of who stands where. */
#include <string.h>

#include "data/field_objects_tables.h"
#include "field/field_map.h"

u8 map_object_count;

/*
 * @routine C0:520C ObjectResetCharacterFlags
 * WHAT IT DOES: Turns the walking pictures of the 16 characters on and takes a fixed depth away from them.
 */
void ObjectResetCharacterFlags(void)
{
    for (unsigned n = 0; n < OBJECT_MAP_FIRST; n++) {
        objects[n].look.walks = true;
        objects[n].look.depth = DEPTH_BY_GROUND;
    }
}

/*
 * @routine C0:5228 ObjectResetShownFlags
 * WHAT IT DOES: Sets the flags that say which map objects are there to what they are in a new game.
 */
void ObjectResetShownFlags(void)
{
    enum { FLAG_BYTES = 128 };

    memcpy(game.event_flags + FLAG_OBJECTS / 8, object_shown_flags_new_game, FLAG_BYTES);
}

/*
 * @routine C0:5238 ObjectMarkPlacesAll
 * WHAT IT DOES: Marks on the map of who stands where every object that is in somebody's way.
 * HOW: The leader comes last, by himself, unless he is under a bridge.
 */
void ObjectMarkPlacesAll(void)
{
    Object *leader = leader_object();

    for (unsigned n = 0; n < OBJECT_CAMERA; n++) {
        Object *object = &objects[n];

        if (object != leader && object->map == map_number && object->state.shown && object_takes_tile(object)) {
            ObjectFindTile(object);
            object_on_tile[object->tile.y][object->tile.x] = (u8)n;
        }
    }
    if ((leader_tile_floors & FLOOR_BRIDGE) != 0 && party_level == FLOOR_LOWER) {
        return;
    }
    ObjectFindTile(leader);
    object_on_tile[leader->tile.y][leader->tile.x] = object_number(leader);
}

/* What an object's record says of it. */
static void read_record(Object *object, const MapObject *record)
{
    bool there = event_flag(record->flag);
    Facing facing = (Facing)record->facing;

    object->state = (CharacterPlace){ .shown = there, .present = there };
    object->event = record->event;
    object->palette = record->palette;
    object_put(object, record->at);
    object->height = 0;
    object->jump_left = 0;
    object->jump_high = false;
    object->speed = record->speed;
    object->pictures = record->picture_set;
    object->facing = facing;
    object->pose = standing_pictures[facing];
    object->pose_drawn = object->pose;
    object->movement = (ObjectMovement){
        .mover = (ObjectMover)record->moved_by,
        .keeps_facing = record->keeps_or_large,
        .on_layer_2 = record->on_layer2
    };
    object->look = (ObjectLook){
        .walks = true,
        .depth = (FixedDepth)record->fixed_layer,
        .vehicle = (Vehicle)record->vehicle,
        .rider_shown = record->rider_shown || record->special
    };
    object->group = (SpriteGroup)record->sprite_group;
    /* One that changes by the clock is slowed by the bits that name a vehicle, and its facing says how it changes. */
    object->clock = (ObjectClock){ .on = record->clock_picture != 0, .slowness = record->vehicle };
    if (object->clock.on) {
        object->clock.way = (ClockWay)record->facing;
        object->clock.first = record->clock_picture;
    }
    object->special = (SpecialPicture){
        .place = record->drawing.place,
        .mirrored = record->drawing.mirrored,
        .large = record->keeps_or_large,
        .rides = record->drawing.rides,
        .carrier = (u8)(OBJECT_MAP_FIRST + record->drawing.carrier),
        .shift_x = record->drawing.shift_x,
        .shift_y = record->drawing.shift_y
    };
}

/*
 * @routine C0:52A8 ObjectLoadMapObjects
 * WHAT IT DOES: Fills the objects after the 16 characters from the map's records, and counts them.
 * HOW: An object whose event flag is not set is loaded as absent, and so are those that are left over. At the end the
 * list of objects to move and draw is made anew.
 */
void ObjectLoadMapObjects(void)
{
    unsigned first = map_object_starts[map_number];

    memset(&objects[OBJECT_MAP_FIRST], 0, MAP_OBJECTS * sizeof *objects);
    map_object_count = (u8)(map_object_starts[map_number + 1] - first);

    for (unsigned n = 0; n < map_object_count; n++) {
        Object *object = &objects[OBJECT_MAP_FIRST + n];

        read_record(object, &map_objects[first + n]);
        object->map = map_number;
        object->direction = DIRECTION_NONE;
        object->steps_left = 0;
        object->wait = 0;
        ObjectFindTile(object);
        ObjectPriorityFromTile(object);
    }
    for (unsigned n = OBJECT_MAP_FIRST + map_object_count; n < OBJECT_CAMERA; n++) {
        objects[n].state.shown = false;
        objects[n].state.present = false;
    }
    ObjectBuildOrder();
}

/*
 * @routine C0:5617 ObjectPriorityFromTile
 * WHAT IT DOES: Sets how an object is drawn against the map from the tile it stands on, when it is put there.
 * HOW: The lower half always goes behind the map's front tiles. The upper half does on the upper floor, the lower floor
 * or where both meet, else it goes before them.
 */
void ObjectPriorityFromTile(Object *object)
{
    u8 tile = layer_layouts[LAYER_1][object->tile.y % LAYOUT_ROWS][object->tile.x];

    object->level = tile_floors[tile] & FLOOR_BITS;
    object->lower_priority = PRIORITY_BEHIND;
    object->upper_priority = object->level >= FLOOR_UPPER && object->level <= FLOOR_EITHER ? PRIORITY_BEHIND
                                                                                         : PRIORITY_FRONT;
}
