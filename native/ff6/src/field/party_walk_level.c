/* party_walk_level.c: where the party may walk: the tiles round the leader, the two floors of a map and the bridges
   between them, and how the leader is drawn against them. */
#include "field/field_map.h"
#include "field/field_objects.h"
#include "input/pads.h"

u8 tiles_round_leader[ROUND_ROWS * ROUND_COLUMNS];
u8 tile_above_leader_floors;
u8 leader_tile_floors, leader_tile_exits;
u8 party_level;
bool leader_head_behind;

/* The kind of the tile a step leads to. */
static u8 kind_ahead(Direction direction)
{
    TileStep step = direction_steps[direction];

    return tiles_round_leader[ROUND_LEADER + step.y * ROUND_COLUMNS + step.x];
}

/* And of the one above it, where the head will be. */
static u8 kind_above_ahead(Direction direction)
{
    TileStep step = direction_steps[direction];

    return tiles_round_leader[ROUND_ABOVE + step.y * ROUND_COLUMNS + step.x];
}

/* May the leader go over to a tile of that floor? */
static bool floors_meet(u8 ahead)
{
    u8 here = leader_tile_floors & FLOOR_EITHER;

    if (leader_tile_floors & FLOOR_BRIDGE) {
        return !(ahead & (party_level & FLOOR_UPPER ? FLOOR_LOWER : FLOOR_UPPER));
    }
    if ((ahead & FLOOR_EITHER) == FLOOR_EITHER) {
        return true;
    }
    if (here == FLOOR_EITHER) {
        return !(ahead & FLOOR_BRIDGE);
    }
    return !(ahead & (here ^ FLOOR_EITHER));
}

/* Is nobody in the way there? One can pass under somebody on a bridge. */
static bool place_is_free(u8 ahead, MapPlace spot)
{
    if (object_on_tile[spot.y][spot.x] == TILE_FREE) {
        return true;
    }
    if (!(ahead & FLOOR_BRIDGE)) {
        return false;
    }
    switch (leader_tile_floors & FLOOR_BITS) {
    case FLOOR_UPPER:
        return false;
    case FLOOR_LOWER:
        return true;
    default:
        return party_level == FLOOR_LOWER;
    }
}

/* The scenes in which the party must not hurry have an event flag for it. */
bool field_may_dash(void)
{
    enum { FLAG_NO_DASH = 0x1C1 };

    return !event_flag(FLAG_NO_DASH);
}

/* The number of the speed the next step has. The party dashes while the button is held. */
u8 field_walk_speed(void)
{
    enum { WALKING = 2, DASHING = 3 };

    return (buttons.held & BUTTON_B) && field_may_dash() ? DASHING : WALKING;
}

/*
 * @routine C0:4E16 FieldStartStep
 * WHAT IT DOES: Tries to start a step of the leader up, right, down or left.
 * HOW: It is refused when his tile does not let one out that way, when the tile ahead is a wall or lies on another
 * floor, or when an object is there that is not on the bridge above. If it is allowed the tile ahead is taken, but
 * not when he goes under a bridge, and his floor, his depth and the direction are set. In the original a relic
 * quickened the walk; here a button does.
 */
bool FieldStartStep(Object *leader, Direction direction)
{
    static const u8 exits[] = {
        [DIRECTION_UP] = EXIT_UP, [DIRECTION_RIGHT] = EXIT_RIGHT,
        [DIRECTION_DOWN] = EXIT_DOWN, [DIRECTION_LEFT] = EXIT_LEFT
    };
    u8 ahead = tile_floors[kind_ahead(direction)];
    MapPlace spot;

    leader->speed = field_walk_speed();
    if (!(leader_tile_exits & exits[direction]) || (ahead & FLOOR_BITS) == FLOOR_BITS || !floors_meet(ahead)) {
        return false;
    }
    spot = ObjectTileAhead(leader, direction);
    if (!place_is_free(ahead, spot)) {
        return false;
    }
    if (!(ahead & FLOOR_BRIDGE) || party_level != FLOOR_LOWER) {
        object_on_tile[spot.y][spot.x] = object_order[0];
    }
    if ((leader_tile_floors & FLOOR_BITS) < FLOOR_EITHER) {
        party_level = leader_tile_floors & FLOOR_EITHER;
    }
    FieldLeaderHeadUnderBridge(direction);
    FieldLeaderPriorityAhead(direction);
    leader->direction = direction;
    return true;
}

/*
 * @routine C0:4F14 FieldLeaderHeadToFront
 * WHAT IT DOES: Brings the leader's upper half back before the others once neither his tile nor the one above it is a
 * bridge.
 */
void FieldLeaderHeadToFront(void)
{
    if (!(leader_tile_floors & FLOOR_BRIDGE) && !(tile_above_leader_floors & FLOOR_BRIDGE)) {
        leader_head_behind = false;
    }
}

/*
 * @routine C0:4F2D FieldLeaderHeadUnderBridge
 * WHAT IT DOES: Puts the leader's upper half behind the others when the step now starting leads under a bridge.
 * HOW: Looks at the tile ahead, and if that is no bridge at the one above it, where the head will be. The first counts
 * when he is on the lower floor, the second when the tile above him is lower floor alone.
 */
void FieldLeaderHeadUnderBridge(Direction direction)
{
    u8 above;

    if (tile_floors[kind_ahead(direction)] & FLOOR_BRIDGE) {
        if (party_level == FLOOR_LOWER) {
            leader_head_behind = true;
        }
        return;
    }
    above = tile_floors[kind_above_ahead(direction)];
    if (above != FLOOR_WALL && (above & FLOOR_BRIDGE) && (tile_above_leader_floors & FLOOR_BITS) == FLOOR_LOWER) {
        leader_head_behind = true;
    }
}

/*
 * @routine C0:4F9F FieldLeaderPriorityHere
 * WHAT IT DOES: Brings the leader's halves before the map where the tile he stands on asks for it.
 * HOW: A fixed depth goes first. On a bridge the upper half comes forward if he is on the upper floor; if he is
 * under it nothing is done at all.
 */
void FieldLeaderPriorityHere(void)
{
    Object *leader = leader_object();

    if (leader->look.depth != DEPTH_BY_GROUND) {
        ObjectFixedLayer(leader);
        return;
    }
    if (leader_tile_floors & FLOOR_BRIDGE) {
        if (party_level != FLOOR_UPPER) {
            return;
        }
        leader->upper_priority = PRIORITY_FRONT;
    } else if (leader_tile_floors & FLOOR_HEAD_IN_FRONT) {
        leader->upper_priority = PRIORITY_FRONT;
    }
    if (leader_tile_floors & FLOOR_FEET_IN_FRONT) {
        leader->lower_priority = PRIORITY_FRONT;
    }
}

/*
 * @routine C0:4FE6 FieldLeaderPriorityAhead
 * WHAT IT DOES: Puts the leader's halves behind the map where the tile ahead asks for it, as the step starts.
 * HOW: A fixed depth goes first. Before a bridge the upper half goes behind if he is on the lower floor.
 */
void FieldLeaderPriorityAhead(Direction direction)
{
    Object *leader = leader_object();
    u8 ahead = tile_floors[kind_ahead(direction)];

    if (leader->look.depth != DEPTH_BY_GROUND) {
        ObjectFixedLayer(leader);
        return;
    }
    if (ahead & FLOOR_BRIDGE ? party_level == FLOOR_LOWER : !(ahead & FLOOR_HEAD_IN_FRONT)) {
        leader->upper_priority = PRIORITY_BEHIND;
    }
    if (!(ahead & FLOOR_FEET_IN_FRONT)) {
        leader->lower_priority = PRIORITY_BEHIND;
    }
}

/*
 * @routine C0:5044 FieldTilesRoundLeader
 * WHAT IT DOES: Collects the map's tiles round the leader, two rows above him, his own and one below, and what the
 * one he stands on and the one above are like.
 */
void FieldTilesRoundLeader(void)
{
    enum { OWN_ROW = ROUND_LEADER / ROUND_COLUMNS };       /* all goes round at the map's size */
    const Object *leader = leader_object();
    int own_y = (int)(leader->y >> 12);
    int own_x = (int)(leader->x >> 12);

    for (int row = 0; row < ROUND_ROWS; row++) {
        int y = (own_y + row - OWN_ROW) & layer1_mask_y;

        for (int column = 0; column < ROUND_COLUMNS; column++) {
            tiles_round_leader[row * ROUND_COLUMNS + column] =
                layer_layouts[LAYER_1][y][(own_x + column - 1) & layer1_mask_x];
        }
    }
    tile_above_leader_floors = tile_floors[tiles_round_leader[ROUND_ABOVE]];
    leader_tile_floors = tile_floors[tiles_round_leader[ROUND_LEADER]];
    leader_tile_exits = tile_exit_bits[tiles_round_leader[ROUND_LEADER]];
}
