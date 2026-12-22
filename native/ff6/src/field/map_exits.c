/* map_exits.c: leaving a map by walking on an exit, single tiles and long strips. */
#include "field/field_frame.h"
#include "field/field_map.h"

enum { WORLD_MAPS = 3 };                /* maps below this belong to the world map's program */

Facing arrival_facing;
bool arrival_facing_kept;
u8 arrival_level;

/*
 * @routine C0:1A2A MapNoteParent
 * WHAT IT DOES: Remembers this map, the party's place and the way it faces as the way back out of the next ones.
 */
static void note_parent(void)
{
    game.parent_map = map_number;
    game.parent_place = leader_tile;
    game.parent_facing = (u8)leader_object()->facing;
}

/*
 * @routine C0:1A46 MapStepFromParentPlace
 * WHAT IT DOES: Works out which way the party faces when it comes back to the parent map, half a turn from how it went
 * in, and moves the place one tile that way, for good.
 */
void MapStepFromParentPlace(void)
{
    u8 facing = (game.parent_facing & 3) ^ 2;
    TileStep step = direction_steps[facing + DIRECTION_UP];

    game.return_facing = facing;
    game.returned_to_parent = true;
    game.parent_place.x = (u8)(game.parent_place.x + step.x);
    game.parent_place.y = (u8)(game.parent_place.y + step.y);
}

/*
 * Takes the party through an exit. The way back to the parent map leads one tile from where that was left, and the
 * party faces away from the way in; everything else is the exit's own there too.
 */
static void leave_by(const MapDestination *to)
{
    bool to_parent = to->map == MAP_PARENT;
    MapPlace place = to->place;
    Facing facing = (Facing)((to->flags & ENTER_FACING) >> ENTER_FACING_SHIFT);

    game.map = to->map;
    game.map_flags = to->flags;
    if (to_parent) {
        MapStepFromParentPlace();
        game.map = game.parent_map;
        place = game.parent_place;
        facing = (Facing)game.return_facing;
    } else if ((to->flags & ENTER_NOTES_PARENT) != 0) {
        note_parent();
    }

    if (game.map < WORLD_MAPS) {
        game.world_place = place;
    } else {
        game.arrival = place;
        game.returned_to_parent = false;    /* only a world map asks for it */
        arrival_facing = facing;
        arrival_facing_kept = false;
        map_name_wanted = (to->flags & ENTER_NAME_SHOWN) != 0;
        arrival_level = (to->flags & ENTER_LOWER_LEVEL) != 0 ? FLOOR_LOWER : FLOOR_UPPER;
        map_change.how = OPEN_RUNS_SCRIPT;
    }
    tile_event_started = true;
    map_wanted = true;
    ObjectSavePlaces();
    FieldFadeOut();
}

/* Whether the party stands on a strip of tiles. */
static bool on_long_exit(const LongExit *exit)
{
    u8 line = exit->down ? exit->at.x : exit->at.y;
    u8 first = exit->down ? exit->at.y : exit->at.x;
    u8 party_line = exit->down ? leader_tile.x : leader_tile.y;
    u8 party = exit->down ? leader_tile.y : leader_tile.x;

    return party_line == line && party >= first && party <= first + exit->length;
}

/*
 * @routine C0:18E4 MapCheckLongExits
 * WHAT IT DOES: Takes the party off the map if it stands on one of the long exits. The first one it is on is taken.
 */
static bool check_long_exits(void)
{
    for (unsigned n = long_exit_starts[map_number]; n < long_exit_starts[map_number + 1]; n++) {
        if (on_long_exit(&long_exits[n])) {
            leave_by(&long_exits[n].to);
            return true;
        }
    }
    return false;
}

/*
 * @routine C0:1A77 MapCheckTileExits
 * WHAT IT DOES: Takes the party off the map if it stands on one of the single tile exits. The first one on its tile is
 * taken.
 */
static void check_tile_exits(void)
{
    for (unsigned n = tile_exit_starts[map_number]; n < tile_exit_starts[map_number + 1]; n++) {
        const TileExit *exit = &tile_exits[n];

        if (exit->at.x == leader_tile.x && exit->at.y == leader_tile.y) {
            leave_by(&exit->to);
            return;
        }
    }
}

/*
 * @routine C0:18A3 MapCheckExits
 * WHAT IT DOES: Looks whether the party has just come to stand on an exit and leaves the map if so.
 * HOW: Nothing is done while a map change is already asked for, a menu, a battle or a fresh arrival is pending, the
 * party is between two tiles, an event is running, or the party is on a bridge on any level but the upper. Then the
 * long exits are tried and, if none was taken, the single tiles.
 */
void MapCheckExits(void)
{
    const Object *leader = leader_object();

    if (map_wanted || field_menu_wanted || arrival_step_pending || battle_wanted) {
        return;
    }
    if (object_dots_x(leader) % 16 != 0 || object_dots_y(leader) % 16 != 0 || event_running()) {
        return;
    }
    if ((leader_tile_floors & FLOOR_BRIDGE) != 0 && party_level != FLOOR_UPPER) {
        return;
    }
    if (!check_long_exits()) {
        check_tile_exits();
    }
}
