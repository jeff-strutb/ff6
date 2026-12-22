/* Leaving a map by walking on an exit, single tiles and long strips. */
#include "ff6.h"

/*
 * An exit's destination is a word: the map in the low nine bits, then flags. Two
 * bytes follow it, the place to arrive at. The word's high byte also says how:
 * bits 4 and 5 which way to face, bit 3 whether the map's name is shown, bit 2
 * whether to arrive on the lower of two levels.
 */
enum {
    MAP_NUMBER = 0x01FF,
    TO_PARENT = 0x01FF,     /* back to where the party came in */
    SETS_PARENT = 0x0200,   /* remember this place as the way back */
    FLAGS_ABOVE_MAP = 0xFE00,
    WORLD_MAPS = 3          /* maps below this belong to the world program */
};
enum { NAME_SHOWN = 0x08, LOWER_LEVEL = 0x04 };

enum destination { DEST_WORLD, DEST_FIELD, DEST_PARENT };

/* What an instruction read by mistake picks up: a byte through a pointer at $C9 + x. */
static u8 stray_byte(u16 exit)
{
    return rd8(AT(0x00, rd16(AT(0x00, dialog_script + exit))));
}

/*
 * Sorts the exit's destination and stores it at $1F64. After the way back has been
 * noted (`narrow`) the original is left in 8-bit mode and misreads its own code:
 * only the low byte is stored, and the choice between world and field hangs
 * on a borrow from bytes that have nothing to do with it.
 */
static enum destination store_destination(u32 word, u16 exit, bool narrow)
{
    if (narrow) {
        u8 value = rd8(word);
        value |= stray_byte(exit);
        bool to_field = value >= rd8(misread_exit_byte + exit);
        wr8(map_next, rd8(word));
        (void)stray_byte(exit);
        return to_field ? DEST_FIELD : DEST_WORLD;
    }
    if ((rd16(word) & MAP_NUMBER) == TO_PARENT) {
        return DEST_PARENT;
    }
    u16 map = rd16(word);
    wr16(map_next, map);
    return (map & MAP_NUMBER) < WORLD_MAPS ? DEST_WORLD : DEST_FIELD;
}

/* Stores the place to arrive at: x and y, or x alone in 8-bit mode. */
static void store_place(u32 to, u32 from, bool narrow)
{
    if (narrow) {
        wr8(to, rd8(from));
    } else {
        wr16(to, rd16(from));
    }
}

/* Stores which way to face, whether to show the name, and the level to arrive on. */
static void store_arrival(u32 how)
{
    wr8(arrival_facing, rd8(how) >> 4 & 3);
    wr8(map_name_wanted, rd8(how) & NAME_SHOWN);
    wr8(arrival_level, 1);
    if (rd8(how) & LOWER_LEVEL) {
        wr8(arrival_level, 2);
    }
}

/* Swaps the parent map into the destination and hands back its number. */
static u16 store_parent(u32 word)
{
    u16 map = rd16(word) & FLAGS_ABOVE_MAP;
    map |= rd16(parent_map);
    wr16(map_next, map);
    return rd16(parent_map);
}

/*
 * @routine C0:18A3 MapCheckExits
 * WHAT IT DOES: Looks whether the party has just come to stand on an exit and
 * leaves the map if so.
 * HOW: Nothing is done while a map change is already asked for, a menu, a battle
 * or a fresh arrival is pending, the party is between two tiles, an event is
 * running (its pointer is not CA:0000), or the party is on a bridge tile on
 * any level but the upper. Then the long exits are tried and after them the
 * single tiles, even if a long one was taken.
 * WAITS: no.
 * Entry: the high half of a is kept. Exit: the value that stopped the check, or
 * what the single tile check hands back.
 */
u16 MapCheckExits(u16 a)
{
    static const u32 busy[] = { map_wanted, field_menu_wanted, arrival_step_pending, battle_wanted };
    u8 high = HI(a);

    for (int i = 0; i < 4; i++) {
        u8 state = rd8(busy[i]);
        if (state != 0) {
            return W(high, state);
        }
    }

    u16 leader = rd16(leader_object);
    u8 between = rd8(object_x + leader) & 0x0F;
    if (between != 0) {
        return W(high, between);
    }
    between = rd8(object_y + leader) & 0x0F;
    if (between != 0) {
        return W(high, between);
    }

    if (rd16(event_pointer) != 0) {
        return W(high, 0);
    }
    u8 event_bank = rd8(event_pointer + 2);
    if (event_bank != 0xCA) {
        return W(high, event_bank);
    }
    if (rd8(leader_tile_floors) & 0x04) {
        u8 level = rd8(party_level);
        if (level != 1) {
            return W(high, level);
        }
    }
    MapCheckLongExits();
    return MapCheckTileExits();
}

/*
 * Whether the party is on a strip of `length` tiles past its first: on the strip's
 * line, and between its start and end. How far along it stands is left at `along`.
 */
static bool on_strip(u8 length, u32 line, u32 party_line, u32 start, u32 party, u32 along)
{
    wr8(field_scratch_1, length);
    u8 strip_line = rd8(line);
    if (strip_line != rd8(party_line)) {
        return false;
    }
    u8 now = rd8(party);
    u8 first = rd8(start);
    if (now < first) {
        return false;
    }
    wr8(along, (u8)(now - first));

    u8 last = rd8(start);
    last = (u8)(last + rd8(field_scratch_1));
    return last >= rd8(party);
}

/* Whether the party stands on a long exit; the length's top bit turns it upright. */
static bool on_long_exit(u16 exit)
{
    wr8(field_scratch_7, 0);
    wr8(field_scratch_8, 0);
    u8 length = rd8(long_exits_offsets + 2 + exit);
    if (length & 0x80) {
        return on_strip(length & 0x7F, long_exits_offsets + exit, leader_tile_x, long_exits_offsets + 1 + exit, leader_tile_y, field_scratch_8);
    }
    return on_strip(length, long_exits_offsets + 1 + exit, leader_tile_y, long_exits_offsets + exit, leader_tile_x, field_scratch_7);
}

/*
 * @routine C0:18E4 MapCheckLongExits
 * WHAT IT DOES: Takes the party off the map if it stands on one of the long exits.
 * HOW: The map's long exits are a run of seven-byte entries: x, y, length (top
 * bit: downwards), the destination word and the place to arrive at. The first
 * one the party is on is taken. A world map gets the place at $1F60, a field map
 * at $1FC0 with the facing, name and level; both ask for the change at $84, save
 * the objects' places and fade out. Map $1FF goes back to the parent map, one
 * tile from where it was left.
 * Original bugs: going back to a parent that is a field map, the name flag is read
 * from the exit table at the parent's number instead of at the exit, no change is
 * asked for at $84, and the place is not passed on. An exit that notes the way
 * back leaves the processor in 8-bit mode, and the instructions after it are
 * misread (see store_destination). No long exit in the game's data has that flag.
 * WAITS: no.
 * Entry: the map at $82, the party's tile at $AF and $B0. Exit: nothing.
 */
void MapCheckLongExits(void)
{
    enum { ENTRY = 7 };

    u16 map = (u16)(rd16(map_number) << 1);
    wr16(field_scratch_3, rd16(long_exits_offsets + 2 + map));
    u16 exit = rd16(long_exits_offsets + map);
    if (exit == rd16(field_scratch_3)) {
        return;
    }
    while (!on_long_exit(exit)) {
        exit = (u16)(exit + ENTRY);
        if (exit == rd16(field_scratch_3)) {
            return;
        }
    }

    wr8(tile_event_started, 1);
    bool narrow = false;
    if (rd16(long_exits_offsets + 3 + exit) & SETS_PARENT) {
        MapNoteParent();
        narrow = true;
    }

    switch (store_destination(long_exits_offsets + 3 + exit, exit, narrow)) {
    case DEST_WORLD:
        store_place(world_party_place, long_exits_offsets + 5 + exit, narrow);
        wr8(map_wanted, 1);
        (void)ObjectSavePlaces();
        FieldFadeOut();
        break;

    case DEST_FIELD:
        store_place(arrival_tile_x, long_exits_offsets + 5 + exit, narrow);
        store_arrival(long_exits_offsets + 4 + exit);
        wr8(map_wanted, 1);
        (void)ObjectSavePlaces();
        FieldFadeOut();
        wr8(map_open_flags, 0x80);
        break;

    case DEST_PARENT: {
        MapStepFromParentPlace();
        u16 parent = store_parent(long_exits_offsets + 3 + exit);
        if (parent < WORLD_MAPS) {
            wr16(world_party_place, rd16(parent_map_place));
            wr8(map_wanted, 1);
            (void)ObjectSavePlaces();
            FieldFadeOut();
        } else {
            wr8(arrival_facing, rd8(return_facing));
            wr8(map_name_wanted, rd8(long_exits_offsets + 4 + parent) & NAME_SHOWN);
            FieldFadeOut();
            wr8(map_open_flags, 0x80);
        }
        break;
    }
    }
}

/*
 * @routine C0:1A2A MapNoteParent
 * WHAT IT DOES: Remembers this map and place as the way back out of the next ones.
 * HOW: Keeps the map's number at $1F69, the party's tile at $1F6B and the
 * direction byte of the party's object at $1FD2.
 * WAITS: no.
 * Entry: nothing. Exit: nothing; the processor is left with 8-bit A, which its
 * callers do not expect.
 */
void MapNoteParent(void)
{
    wr16(parent_map, rd16(map_number) & MAP_NUMBER);
    wr16(parent_map_place, rd16(leader_tile_x));
    u16 leader = rd16(leader_object);
    wr8(parent_map_facing, rd8(object_direction + leader));
}

/*
 * @routine C0:1A46 MapStepFromParentPlace
 * WHAT IT DOES: Works out which way the party faces when it comes back to the
 * parent map, and moves the place one tile that way.
 * HOW: The direction kept at $1FD2 is turned round by half a turn (0 up, 1 right,
 * 2 down, 3 left), kept at $1F68 with the top bit set, and used to pick
 * a step for x and y from two small tables.
 * WAITS: no.
 * Entry: nothing. Exit: nothing; the place at $1F6B is changed for good.
 */
void MapStepFromParentPlace(void)
{
    u8 facing = (rd8(parent_map_facing) & 3) ^ 2;
    wr8(return_facing, facing ^ 0x80);

    u8 x = rd8(parent_map_place);
    x = (u8)(x + rd8(facing_step_x + facing));
    wr8(parent_map_place, x);

    u8 y = rd8(parent_map_place + 1);
    y = (u8)(y + rd8(facing_step_y + facing));
    wr8(parent_map_place + 1, y);
}

/*
 * @routine C0:1A77 MapCheckTileExits
 * WHAT IT DOES: Takes the party off the map if it stands on one of the single
 * tile exits.
 * HOW: The map's exits are a run of six-byte entries: x, y, the destination word
 * and the place to arrive at. The first one on the party's tile is taken, as in
 * MapCheckLongExits.
 * Original bugs: as there. Going back to a world map the objects' places are not
 * saved. Going back to a field map the name flag is read from the exit table at
 * the parent's number instead of at the exit, and the place goes to the
 * camera's $1F66 and not to $1FC0. The only exits that note the way back are on
 * the two world maps, which do not come through here.
 * WAITS: no.
 * Entry: the map at $82, the party's tile at $AF and $B0. Exit: zero, or $F0 when
 * the fade out was the last thing done.
 */
u16 MapCheckTileExits(void)
{
    enum { ENTRY = 6, FADE_LEFT = 0xF0 };

    u16 map = (u16)(rd16(map_number) << 1);
    wr16(field_scratch_3, rd16(tile_exits_offsets + 2 + map));
    u16 exit = rd16(tile_exits_offsets + map);
    if (exit == rd16(field_scratch_3)) {
        return 0;
    }
    for (;;) {
        u16 place = rd16(tile_exits_offsets + exit);
        if (place == rd16(leader_tile_x)) {
            break;
        }
        exit = (u16)(exit + ENTRY);
        if (exit == rd16(field_scratch_3)) {
            return 0;
        }
    }

    wr16(tile_event_started, 1);
    bool narrow = false;
    if (rd16(tile_exits_offsets + 2 + exit) & SETS_PARENT) {
        MapNoteParent();
        narrow = true;
    }

    enum destination to = store_destination(tile_exits_offsets + 2 + exit, exit, narrow);
    if (to == DEST_WORLD) {
        store_place(world_party_place, tile_exits_offsets + 4 + exit, narrow);
        wr8(map_wanted, 1);
        (void)ObjectSavePlaces();
        FieldFadeOut();
        return FADE_LEFT;
    }
    if (to == DEST_FIELD) {
        store_place(arrival_tile_x, tile_exits_offsets + 4 + exit, narrow);
        store_arrival(tile_exits_offsets + 3 + exit);
        FieldFadeOut();
        wr8(map_open_flags, 0x80);
        wr8(map_wanted, 1);
        return ObjectSavePlaces();
    }

    MapStepFromParentPlace();
    u16 parent = store_parent(tile_exits_offsets + 2 + exit);
    if (parent < WORLD_MAPS) {
        wr16(world_party_place, rd16(parent_map_place));
        wr8(map_wanted, 1);
        FieldFadeOut();
        return FADE_LEFT;
    }
    wr8(arrival_facing, rd8(return_facing));
    wr16(camera_start_x, rd16(parent_map_place));
    wr8(map_name_wanted, rd8(tile_exits_offsets + 3 + parent) & NAME_SHOWN);
    wr8(map_open_flags, 0x80);
    wr8(map_wanted, 1);
    FieldFadeOut();
    return ObjectSavePlaces();
}
