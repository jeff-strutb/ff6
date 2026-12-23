/* party_step.c: the party's next step under the player's control. */
#include "data/field_objects_tables.h"
#include "field/field.h"
#include "field/field_frame.h"
#include "field/field_map.h"
#include "field/field_objects.h"
#include "input/pads.h"

bool field_step_taken;

/* Events on tiles set it when they have run, and do not run again before it is cleared by a step. */
enum { FLAG_EVENT_HAS_RUN_HERE = 0x1B5 };

/* A layer's redrawing is over, or waits for an event to go on with it. */
static bool layer_is_settled(unsigned layer)
{
    return map_layers[layer].redraw == REDRAW_DONE || map_layers[layer].redraw == REDRAW_HELD;
}

static bool party_may_step(void)
{
    return !event_flag(FLAG_ENTRANCE_RUNS) && !map_wanted && !field_menu_wanted && touch_state == TOUCH_NONE
        && layer_is_settled(LAYER_1) && layer_is_settled(LAYER_2) && layer_is_settled(LAYER_3);
}

/* On a slope, left and right go up and down with it. DIRECTION_NONE if the way does not lead along it. */
static Direction find_slope_step(Object *object)
{
    bool down_right = (leader_tile_floors & FLOOR_SLOPE_DOWN_RIGHT) != 0;
    u8 slope = down_right ? FLOOR_SLOPE_DOWN_RIGHT : FLOOR_SLOPE_UP_RIGHT;
    Direction direction;
    unsigned ahead;
    u8 floors;

    if (buttons.held & BUTTON_RIGHT) {
        object->facing = FACING_RIGHT;
        direction = down_right ? DIRECTION_DOWN_RIGHT : DIRECTION_UP_RIGHT;
        ahead = down_right ? ROUND_BELOW + 1 : ROUND_ABOVE + 1;
    } else if (buttons.held & BUTTON_LEFT) {
        object->facing = FACING_LEFT;
        direction = down_right ? DIRECTION_UP_LEFT : DIRECTION_DOWN_LEFT;
        ahead = down_right ? ROUND_ABOVE - 1 : ROUND_BELOW - 1;
    } else {
        return DIRECTION_NONE;
    }
    floors = tile_floors[tiles_round_leader[ahead]];
    return floors != FLOOR_WALL && (floors & slope) ? direction : DIRECTION_NONE;
}

/* Turns the party the way the pad says, in the order right, left, up, down; true if it can step that way. A door in the
   way is opened instead. */
static bool find_straight_step(Object *object)
{
    static const struct { Buttons button; Facing facing; } ways[] = {
        { BUTTON_RIGHT, FACING_RIGHT }, { BUTTON_LEFT, FACING_LEFT },
        { BUTTON_UP, FACING_UP }, { BUTTON_DOWN, FACING_DOWN }
    };

    for (unsigned i = 0; i < COUNT(ways); i++) {
        if (buttons.held & ways[i].button) {
            ObjectFace(object, ways[i].facing);
            return !FieldOpenDoorAhead() && FieldStartStep(object, (Direction)(DIRECTION_UP + ways[i].facing));
        }
    }
    return false;
}

static void start_slope_step(Object *leader, Direction direction)
{
    u8 floors = leader_tile_floors & FLOOR_EITHER;

    leader->direction = direction;
    leader->speed = field_walk_speed();
    if (!(leader_tile_floors & FLOOR_BRIDGE) && floors != FLOOR_EITHER) {
        party_level = floors;
    }
    FieldLeaderHeadUnderBridge(direction);
    FieldLeaderPriorityAhead(direction);
    ObjectSetSpeed(leader);
    ScrollFollowObject(leader);
    arrival_step_pending = false;
    leader->steps_left = 1;
    MapPlaceOverlaySprites();
    FieldStepCount();
    FieldStepClearPartyFlags();
    field_step_taken = true;
    tile_event_started = false;
}

static void start_straight_step(Object *leader)
{
    FieldStepCount();
    FieldStepPoisonAndHeal();
    ObjectSetSpeed(leader);
    ScrollFollowObject(leader);
    arrival_step_pending = false;
    leader->steps_left = 1;
    FieldStepClearPartyFlags();
    event_flag_set(FLAG_EVENT_HAS_RUN_HERE, false);
    event_flag_set(FLAG_SAVING_ALLOWED, false);
    MapPlaceOverlaySprites();
    FieldPartyTalk();
    field_step_taken = true;
    tile_event_started = false;
}

/* No step: the party stands, and may speak or search instead. */
static void stand_still(Object *leader)
{
    leader->direction = DIRECTION_NONE;
    leader->steps_left = 0;
    MapPlaceOverlaySprites();
    FieldPartyTalk();
    FieldOpenChest();
}

/*
 * @routine C0:485F FieldPartyControl
 * WHAT IT DOES: With the party standing square on a tile, decides from the pad whether it takes a step, and which
 * way; if it takes none, button A may speak to somebody or open a chest.
 * HOW: Nothing moves while a map's entrance script runs, while a map change, the menu or a redrawing of a layer is
 * due, or while a touch is noted. On a slope, unless under a bridge there, right and left go aslant if the next tile
 * carries the slope on. Speaking is also tried after the start of a straight step, not of a slanting one.
 */
void FieldPartyControl(void)
{
    Object *leader = leader_object();
    bool under_bridge;

    FieldTilesRoundLeader();
    FieldLeaderHeadToFront();
    FieldLeaderPriorityHere();
    object_stop(leader);
    for (unsigned layer = LAYER_1; layer <= LAYER_3; layer++) {
        scroll_speed[layer] = (LayerSpeed){ 0, 0 };
    }
    leader->look.walks = true;

    if (!party_may_step()) {
        stand_still(leader);
        return;
    }
    under_bridge = (leader_tile_floors & FLOOR_BRIDGE) && party_level == FLOOR_LOWER;
    if (!under_bridge && (leader_tile_floors & FLOOR_SLOPE)) {
        Direction direction = find_slope_step(leader);

        if (direction != DIRECTION_NONE) {
            start_slope_step(leader, direction);
            return;
        }
    }
    if (find_straight_step(leader)) {
        start_straight_step(leader);
    } else {
        stand_still(leader);
    }
}
