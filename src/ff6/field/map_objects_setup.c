/* Setting up a map's objects: from their records in ROM into the table of
   objects, and onto the map of who stands where. */
#include "ff6.h"

enum {
    OBJECT_SIZE = 41,
    FIRST_NPC = 0x0290,         /* after the 16 characters */
    OBJECTS_END = 0x07B0,       /* 48 objects */
    RECORD_SIZE = 9,
    PRIORITY = 0x30,
    PRIORITY_NORMAL = 0x20
};

/*
 * @routine C0:520C ObjectResetCharacterFlags
 * WHAT IT DOES: Turns the walking pictures of the 16 characters' objects on
 * and takes a fixed drawing priority away from them.
 * HOW: Bit $01 of $0868 is set, bits $06 are cleared, the rest stays.
 * WAITS: no.
 * Entry: nothing. Exit: A 0.
 */
u16 ObjectResetCharacterFlags(void)
{
    u16 object;

    for (object = rd16(zero_word); object != FIRST_NPC; object = (u16)(object + OBJECT_SIZE)) {
        wr8(object_look + object, (rd8(object_look + object) & 0xF8) | 0x01);
    }
    return 0;
}

/*
 * @routine C0:5228 ObjectResetShownFlags
 * WHAT IT DOES: Sets the flags that say which map objects are there to what
 * they are in a new game.
 * HOW: Copies 128 bytes, 1024 flags, from C0:E0A0.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void ObjectResetShownFlags(void)
{
    u16 i;

    for (i = rd16(zero_word); i != 0x0080; i++) {
        wr8(object_shown_flags + i, rd8(object_shown_flags_new_game + i));
    }
}

/* Does this object take up its place on the map? */
static bool takes_up_place(u16 object)
{
    u16 map;

    if (object == rd16(leader_object)) {
        return false;
    }
    map = rd16(object_map + object);
    if (map != rd16(map_number)) {
        return false;
    }
    if ((rd8(object_flags + object) & 0x80) == 0) {
        return false;
    }
    if (rd8(object_movement + object) & 0x80) {
        return false;
    }
    if ((rd8(object_look + object) & 0xE0) == 0x80) {
        return false;
    }
    return (rd8(object_draw_flags + object) & 0xC0) == 0;
}

/*
 * @routine C0:5238 ObjectMarkPlacesAll
 * WHAT IT DOES: Marks on the map of who stands where every object that is in
 * somebody's way.
 * HOW: A place at $2000 gets the object's number times two. Left out are
 * objects of another map, hidden ones, those that belong to the second layer,
 * the special ones and those drawn over or under the rest. The leader comes
 * last, by itself, unless it is under a bridge; its number is found with the
 * divider, which has the time of the work between.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void ObjectMarkPlacesAll(void)
{
    u16 object, spot;

    object = rd16(zero_word);
    wr8(field_scratch_1 + 1, 0);
    do {
        if (takes_up_place(object)) {
            (void)ObjectFindTile(object);
            spot = rd16(object_tile_x + object);
            wr8(object_on_tile + spot, rd8(field_scratch_1 + 1));
        }
        inc8(field_scratch_1 + 1);
        inc8(field_scratch_1 + 1);
        object = (u16)(object + OBJECT_SIZE);
    } while (object != OBJECTS_END);

    object = rd16(leader_object);
    wr16(WRDIVL, object);
    wr8(WRDIVB, OBJECT_SIZE);
    if ((rd8(leader_tile_floors) & 0x04) && rd8(party_level) == 2) {
        return;
    }
    (void)ObjectFindTile(object);
    spot = rd16(object_tile_x + object);
    wr8(object_on_tile + spot, (u8)(rd8(RDDIVL) << 1));
}

/* One object from its record of nine bytes, `x` bytes into the ROM's table. */
static void read_record(u16 x, u16 y)
{
    u16 w;
    u8 v, facing;

    /* The event it starts: 18 bits. */
    wr8(object_event + y, rd8(map_object_lists + x));
    wr8(object_event + 1 + y, rd8(map_object_lists + 1 + x));
    wr8(object_event + 2 + y, rd8(map_object_lists + 2 + x) & 0x03);
    /* The palette, for both halves. */
    v = (rd8(map_object_lists + 2 + x) & 0x1C) >> 1;
    wr8(object_upper_attributes + y, v);
    wr8(object_lower_attributes + y, v);
    wr8(object_movement + y, (u8)((rd8(map_object_lists + 2 + x) & 0x20) << 2));
    /* The flag that says whether it is there. */
    w = rd16(map_object_lists + 2 + x) >> 6;
    wr8(object_flags + y, FieldTestEventFlagFrom300(w) != 0 ? 0xC0 : 0x00);

    /* Its place: tiles times 16 are pixels, and the part of a pixel is 0. */
    wr8(object_look + y, rd8(map_object_lists + 4 + x) & 0x80);
    wr16(object_x + y, (u16)((rd16(map_object_lists + 4 + x) & 0x007F) << 4));
    wr16(object_y + y, (u16)((rd16(map_object_lists + 5 + x) & 0x003F) << 4));
    wr8(object_x_part + y, 0);
    wr8(object_y_part + y, 0);
    wr8(object_height + y, 0);
    wr8(object_height + 1 + y, 0);
    wr8(object_jump_count + y, 0);

    wr8(object_speed + y, rd8(map_object_lists + 5 + x) >> 6);
    v = rd8(map_object_lists + 6 + x);
    wr8(object_character + y, v);
    wr8(object_picture_set + y, v);
    v = rd8(map_object_lists + 7 + x) & 0x0F;
    v |= rd8(object_movement + y);
    wr8(object_movement + y, v);
    wr8(object_draw_flags + y, (u8)((rd8(map_object_lists + 7 + x) & 0x30) << 2));
    v = (rd8(map_object_lists + 7 + x) & 0xC0) >> 1;
    v |= rd8(object_look + y);
    wr8(object_look + y, v);

    facing = rd8(map_object_lists + 8 + x) & 0x03;
    wr8(object_facing + y, facing);
    v = rd8(standing_pictures + facing);
    wr8(object_pose + y, v);
    wr8(object_pose_drawn + y, v);
    v = (u8)((rd8(map_object_lists + 8 + x) & 0x04) << 3);
    v |= rd8(object_movement + y);
    wr8(object_movement + y, v);
    wr8(field_scratch_1, (rd8(map_object_lists + 8 + x) & 0x18) >> 2);
    v = rd8(object_look + y) & 0xF9;
    v |= rd8(field_scratch_1);
    wr8(object_look + y, v);

    /* A picture of its own that changes by the clock: the facing's two bits
       then say how. */
    v = rd8(map_object_lists + 8 + x) & 0xE0;
    if (v != 0) {
        v >>= 5;
        v |= rd8(object_draw_flags + y);
        wr8(object_draw_flags + y, v);
        v = (u8)((rd8(map_object_lists + 8 + x) & 0x03) << 3);
        v |= rd8(object_draw_flags + y);
        wr8(object_draw_flags + y, v | 0x20);
    }
}

/*
 * @routine C0:52A8 ObjectLoadMapObjects
 * WHAT IT DOES: Fills the objects after the 16 characters from the map's
 * records, and counts them at $078F.
 * HOW: The records are nine bytes each at C4:1A10 plus the map's pointer in
 * the table that starts there; they end where the next map's begin. Each one
 * gives the event started by talking to it (or, for the special kind, how it
 * is drawn), palette, flag, place, speed, graphics, way of moving, vehicle,
 * priority and facing. An object whose flag is not set is loaded as absent.
 * The objects that are left over lose their two top bits in $0867. At the end
 * the list of objects to move and draw is made anew.
 * WAITS: no.
 * Entry: nothing. Exit: A twice the number of objects on that list, as the
 * routine that makes it leaves it.
 */
u16 ObjectLoadMapObjects(void)
{
    u16 i, map, record, object;

    for (i = rd16(zero_word); i != 0x03D8; i++) {
        wr8(map_object_records + i, 0);
    }
    wr8(map_object_count, 0);
    map = (u16)(rd16(map_number) << 1);
    wr16(field_scratch_3, rd16(map_object_lists + 2 + map));
    record = rd16(map_object_lists + map);

    for (object = FIRST_NPC; record != rd16(field_scratch_3); object = (u16)(object + OBJECT_SIZE)) {
        read_record(record, object);
        wr16(object_map + object, rd16(map_number));
        wr8(object_direction + object, 0);
        wr8(object_steps_left + object, 0);
        wr8(object_wait + object, 0);
        set8(object_look + object, 0x01);
        ObjectPriorityFromTile(ObjectFindTile(object), object);
        inc8(map_object_count);
        record = (u16)(record + RECORD_SIZE);
    }
    for (; object != OBJECTS_END; object = (u16)(object + OBJECT_SIZE)) {
        clear8(object_flags + object, 0xC0);
    }
    ObjectBuildOrder();
    return rd8(object_list_length);
}

/*
 * @routine C0:5617 ObjectPriorityFromTile
 * WHAT IT DOES: Sets how an object is drawn against the map from the tile it
 * stands on, when it is put there.
 * HOW: The lower half always gets the normal priority. The upper half gets
 * the normal one on the upper floor, the lower floor or where both meet
 * (floor bits 1, 2 and 3), else the high one. The floor bits are kept at
 * $0888.
 * WAITS: no.
 * Entry: A, whose high byte takes part in the index and is 0 in the game; Y
 * the object, with its place at $087A worked out. Exit: nothing.
 */
void ObjectPriorityFromTile(u16 a, u16 y)
{
    u16 spot;
    u8 tile, floor, priority;

    wr8(object_lower_attributes + y, (u8)((rd8(object_lower_attributes + y) & (u8)~PRIORITY) | PRIORITY_NORMAL));
    spot = rd16(object_tile_x + y);
    tile = rd8(layer1_layout + spot);
    floor = rd8(tile_floors + W(HI(a), tile)) & 0x07;
    wr8(object_level + y, floor);
    priority = floor >= 1 && floor <= 3 ? PRIORITY_NORMAL : PRIORITY;
    wr8(object_upper_attributes + y, (u8)((rd8(object_upper_attributes + y) & (u8)~PRIORITY) | priority));
}
