/* Where the party may walk: the tiles round the leader, the two floors of a
   map and the bridges between them, and how the leader is drawn against them. */
#include "ff6.h"

enum {
    /* Tile properties, tile_floors */
    UPPER_FLOOR = 0x01,
    LOWER_FLOOR = 0x02,
    BRIDGE = 0x04,              /* one can be on it or under it */
    COVERS_NOT_HEAD = 0x08,     /* the leader's upper half is drawn over this tile */
    COVERS_NOT_FEET = 0x10,     /* the same for the lower half */
    ANY_FLOOR = 0x07,           /* all three: nobody can stand here */
    SOLID = 0xF7,

    /* The leader's floor, party_level */
    ON_LOWER_FLOOR = 2,

    /* Where the leader's upper half goes among the sprites, leader_head_sprite */
    HEAD_IN_FRONT = 0x00F8,
    HEAD_BEHIND = 0x01B8,

    /* Priority bits of a sprite, object_upper_attributes and object_lower_attributes */
    PRIORITY = 0x30,
    PRIORITY_NORMAL = 0x20
};

/* The tile one of the direction tables picks out of the twelve at $A3. */
static u16 tile_beside(u32 table, u8 high, u8 direction)
{
    u8 place = rd8(table + W(high, direction));

    return W(high, rd8(DP(tiles_round_leader, W(high, place))));
}

static void normal_priority(u32 attributes)
{
    wr8(attributes, (u8)((rd8(attributes) & (u8)~PRIORITY) | PRIORITY_NORMAL));
}

/* May the leader go over to a tile of that floor? */
static bool floors_meet(u16 ahead)
{
    u8 here;

    if (rd8(leader_tile_floors) & BRIDGE) {
        if (rd8(party_level) & 1) {
            return (rd8(tile_floors + ahead) & LOWER_FLOOR) == 0;
        }
        return (rd8(tile_floors + ahead) & UPPER_FLOOR) == 0;
    }
    if ((rd8(tile_floors + ahead) & (UPPER_FLOOR | LOWER_FLOOR)) == (UPPER_FLOOR | LOWER_FLOOR)) {
        return true;
    }
    here = rd8(leader_tile_floors) & (UPPER_FLOOR | LOWER_FLOOR);
    if (here == (UPPER_FLOOR | LOWER_FLOOR)) {
        return (rd8(tile_floors + ahead) & BRIDGE) == 0;
    }
    here ^= UPPER_FLOOR | LOWER_FLOOR;
    return (here & rd8(tile_floors + ahead)) == 0;
}

/* Is nobody in the way there? One can pass under somebody on a bridge. */
static bool place_is_free(u16 ahead, u16 spot)
{
    u8 here;

    if (rd8(object_on_tile + spot) & 0x80) {
        return true;
    }
    if ((rd8(tile_floors + ahead) & BRIDGE) == 0) {
        return false;
    }
    here = rd8(leader_tile_floors) & ANY_FLOOR;
    if (here == UPPER_FLOOR) {
        return false;
    }
    if (here == LOWER_FLOOR) {
        return true;
    }
    return rd8(party_level) == ON_LOWER_FLOOR;
}

/*
 * @routine C0:4E16 FieldStartStep
 * WHAT IT DOES: Tries to start a step of the leader up, right, down or left,
 * and says whether it is refused.
 * HOW: The speed is 2, or 3 with the running relic ($20 in $11DF), which the
 * flag $02 in $1EB8 takes away. A step is refused when the leader's tile does
 * not let one out that way, when the tile ahead is a wall, when it lies on
 * another floor, or when an object is there that is not on the bridge above.
 * If it is allowed, the place ahead is marked with the leader's number times
 * two in the map of objects at $2000, but not when the leader goes under a
 * bridge. The leader's number is its object's address by the length of an
 * object. Then come the floor, the drawing order and the direction moved in.
 * WAITS: no (the divider's time is covered by other work).
 * Entry: A the direction, 1 up, 2 right, 3 down, 4 left; Y the leader's
 * object. Exit: Z set when the step is refused.
 */
bool FieldStartStep(u16 a, u16 y)
{
    u8 high = HI(a);
    u8 speed = 2;
    u8 way, exits, floor;
    u16 ahead, spot, moving;

    wr8(step_direction, LO(a));
    ahead = tile_beside(tile_of_step, high, LO(a));
    if ((rd8(event_flags + 56) & 0x02) == 0 && (rd8(party_worn_effects) & 0x20) != 0) {
        speed = 3;
    }
    wr8(object_speed + y, speed);

    way = (u8)(rd8(step_direction) - 1);
    wr8(field_scratch_1, rd8(direction_exit_bit + W(high, way)));
    exits = rd8(leader_tile_exits) & 0x0F;
    exits &= rd8(field_scratch_1);
    if (exits == 0) {
        return true;
    }
    if ((rd8(tile_floors + ahead) & ANY_FLOOR) == ANY_FLOOR) {
        return true;
    }
    if (!floors_meet(ahead)) {
        return true;
    }

    high = HI(ObjectTileAhead(W(high, rd8(step_direction)), y));
    spot = rd16(field_scratch_3);
    if (!place_is_free(ahead, spot)) {
        return true;
    }
    if ((rd8(tile_floors + ahead) & BRIDGE) == 0 || rd8(party_level) != ON_LOWER_FLOOR) {
        high = 0;
        wr16(WRDIVL, rd16(leader_object));
        wr8(WRDIVB, 41);
        wr8(object_on_tile + spot, (u8)(rd8(RDDIVL) << 1));
    }

    floor = rd8(leader_tile_floors) & ANY_FLOOR;
    if (floor < 3) {
        floor = rd8(leader_tile_floors) & (UPPER_FLOOR | LOWER_FLOOR);
        wr8(party_level, floor);
    }
    FieldLeaderHeadUnderBridge(W(high, floor));          /* both use A's high byte alone */
    (void)FieldLeaderPriorityAhead(W(high, floor));
    moving = rd16(current_object);
    wr8(object_direction + moving, rd8(step_direction));
    return false;
}

/*
 * @routine C0:4F14 FieldLeaderHeadToFront
 * WHAT IT DOES: Brings the leader's upper half back in front once the leader
 * is clear of a bridge.
 * HOW: Only when neither the leader's tile nor the one above it is a bridge.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void FieldLeaderHeadToFront(void)
{
    if (rd16(leader_head_sprite) == HEAD_IN_FRONT) {
        return;
    }
    if ((rd8(leader_tile_floors) & BRIDGE) == 0 && (rd8(tile_above_leader_floors) & BRIDGE) == 0) {
        wr16(leader_head_sprite, HEAD_IN_FRONT);
    }
}

/*
 * @routine C0:4F2D FieldLeaderHeadUnderBridge
 * WHAT IT DOES: Puts the leader's upper half behind the others when the step
 * now starting leads under a bridge.
 * HOW: Looks at the tile ahead, and if that is no bridge at the one above it,
 * where the head will be. The first counts when the leader is on the lower
 * floor, the second when the tile above the leader is lower floor alone. The
 * tile ahead's properties are left at $1A.
 * WAITS: no.
 * Entry: A, whose high byte takes part in the indexes and is 0 in the game;
 * the direction at $B3. Exit: nothing.
 */
void FieldLeaderHeadUnderBridge(u16 a)
{
    u8 high = HI(a);
    u8 props;
    u16 tile;

    if (rd16(leader_head_sprite) == HEAD_BEHIND) {
        return;
    }
    tile = tile_beside(tile_of_step, high, rd8(step_direction));
    props = rd8(tile_floors + tile);
    wr8(field_scratch_1, props);
    if (props & BRIDGE) {
        if (rd8(party_level) == ON_LOWER_FLOOR) {
            wr16(leader_head_sprite, HEAD_BEHIND);
        }
        return;
    }

    tile = tile_beside(tile_above_step, high, rd8(step_direction));
    props = rd8(tile_floors + tile);
    if (props == SOLID || (props & BRIDGE) == 0) {
        return;
    }
    if ((rd8(tile_above_leader_floors) & ANY_FLOOR) == LOWER_FLOOR) {
        wr16(leader_head_sprite, HEAD_BEHIND);
    }
}

/*
 * @routine C0:4F9F FieldLeaderPriorityHere
 * WHAT IT DOES: Raises the leader's sprites over the map where the tile it
 * stands on asks for it.
 * HOW: An object whose priority is fixed (bits $06 of $0868) goes to the
 * routine for that. On a bridge the upper half is raised if the leader is on
 * the upper floor, else nothing is done at all. Elsewhere the upper half
 * follows the tile's bit $08 and the lower half its bit $10.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void FieldLeaderPriorityHere(void)
{
    u16 leader = rd16(leader_object);
    u8 fixed = rd8(object_look + leader) & 0x06;

    if (fixed != 0) {
        ObjectFixedLayer(fixed, leader);
        return;
    }
    if (rd8(leader_tile_floors) & BRIDGE) {
        if (rd8(party_level) != 1) {
            return;
        }
        set8(object_upper_attributes + leader, PRIORITY);
    } else if ((rd8(object_upper_attributes + leader) & 0x10) == 0) {
        if (rd8(leader_tile_floors) & COVERS_NOT_HEAD) {
            set8(object_upper_attributes + leader, PRIORITY);
        }
    }
    if (rd8(leader_tile_floors) & COVERS_NOT_FEET) {
        set8(object_lower_attributes + leader, PRIORITY);
    }
}

/*
 * @routine C0:4FE6 FieldLeaderPriorityAhead
 * WHAT IT DOES: Lowers the leader's sprites under the map where the tile
 * ahead asks for it, as the step starts.
 * HOW: Fixed priorities go to the routine for them. Ahead of a bridge the
 * upper half is lowered if the leader is on the lower floor. Else it is
 * lowered if it was raised and the tile does not ask for raising. The lower
 * half is lowered unless the tile raises it.
 * WAITS: no.
 * Entry: A, whose high byte takes part in the indexes and is 0 in the game;
 * the direction at $B3. Exit: Y the leader's object.
 */
u16 FieldLeaderPriorityAhead(u16 a)
{
    u16 leader = rd16(leader_object);
    u8 fixed = rd8(object_look + leader) & 0x06;
    u16 ahead;

    if (fixed != 0) {
        ObjectFixedLayer(fixed, leader);
        return leader;
    }
    ahead = tile_beside(tile_of_step, HI(a), rd8(step_direction));
    if (rd8(tile_floors + ahead) & BRIDGE) {
        if (rd8(party_level) == ON_LOWER_FLOOR) {
            normal_priority(object_upper_attributes + leader);
        }
    } else if (rd8(object_upper_attributes + leader) & 0x10) {
        if ((rd8(tile_floors + ahead) & COVERS_NOT_HEAD) == 0) {
            normal_priority(object_upper_attributes + leader);
        }
    }
    if ((rd8(tile_floors + ahead) & COVERS_NOT_FEET) == 0) {
        normal_priority(object_lower_attributes + leader);
    }
    return leader;
}

/* Four map tiles of one column, top to bottom. $1E, $20, $22 and $24 point at
   the four rows of the map in bank $7F. */
static void copy_tile_column(u32 column, u32 to_0, u32 to_1, u32 to_2, u32 to_3)
{
    u8 x = rd8(column);

    wr8(to_0, rd8(AT(0x7F, rd16(field_scratch_3)) + x));
    wr8(to_1, rd8(AT(0x7F, rd16(field_scratch_4)) + x));
    wr8(to_2, rd8(AT(0x7F, rd16(field_scratch_5)) + x));
    wr8(to_3, rd8(AT(0x7F, rd16(field_scratch_6)) + x));
}

/*
 * @routine C0:5044 FieldTilesRoundLeader
 * WHAT IT DOES: Collects the map's tiles round the leader and the properties
 * of the one it stands on and the one above.
 * HOW: Three columns by four rows go to $A3 to $AE, row by row: two rows
 * above the leader, its own and one below, wrapped at the map's size. So $AA
 * is the leader's tile and $A7 the one above. Their two property bytes go to
 * $B8, $B9 and $B6, $B7. A map row is 256 bytes long in bank $7F.
 * WAITS: no.
 * Entry: nothing. Exit: A 0.
 */
u16 FieldTilesRoundLeader(void)
{
    u16 leader = rd16(leader_object);
    u8 row = LO(rd16(object_y + leader) >> 4);
    u8 column, tile;

    wr8(field_scratch_5 + 1, row);
    row = (u8)(row - 1);
    row &= rd8(layer1_mask_y);
    wr8(field_scratch_4 + 1, row);
    row = (u8)(row - 1);
    row &= rd8(layer1_mask_y);
    wr8(field_scratch_3 + 1, row);
    row = (u8)(rd8(field_scratch_5 + 1) + 1);
    row &= rd8(layer1_mask_y);
    wr8(field_scratch_6 + 1, row);
    wr8(field_scratch_3, 0);
    wr8(field_scratch_4, 0);
    wr8(field_scratch_5, 0);
    wr8(field_scratch_6, 0);

    column = LO(rd16(object_x + leader) >> 4);
    column = (u8)(column - 1);
    column &= rd8(layer1_mask_x);
    wr8(field_scratch_1, column);
    column = (u8)(column + 1);
    column &= rd8(layer1_mask_x);
    wr8(field_scratch_1 + 1, column);
    column = (u8)(column + 1);
    column &= rd8(layer1_mask_x);
    wr8(field_scratch_2, column);

    copy_tile_column(field_scratch_1, tiles_round_leader, tiles_round_leader + 3, tiles_round_leader + 6, tiles_round_leader + 9);
    copy_tile_column(field_scratch_1 + 1, tiles_round_leader + 1, tiles_round_leader + 4, tiles_round_leader + 7, tiles_round_leader + 10);
    copy_tile_column(field_scratch_2, tiles_round_leader + 2, tiles_round_leader + 5, tiles_round_leader + 8, tiles_round_leader + 11);

    tile = rd8(tiles_round_leader + 4);
    wr8(tile_above_leader_floors, rd8(tile_floors + tile));
    wr8(tile_above_leader_exits, rd8(tile_exits + tile));
    tile = rd8(tiles_round_leader + 7);
    wr8(leader_tile_floors, rd8(tile_floors + tile));
    wr8(leader_tile_exits, rd8(tile_exits + tile));
    return 0;
}
