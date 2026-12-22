/* The party's next step under the player's control. */
#include "ff6.h"

enum { PAD_RIGHT = 0x01, PAD_LEFT = 0x02, PAD_DOWN = 0x04, PAD_UP = 0x08 };
enum { FACE_UP, FACE_RIGHT, FACE_DOWN, FACE_LEFT };

/* A step's direction, as $087E and $B3 have it: 0 none, then these. */
enum {
    STEP_UP = 1, STEP_RIGHT, STEP_DOWN, STEP_LEFT,
    STEP_UP_RIGHT, STEP_DOWN_RIGHT, STEP_DOWN_LEFT, STEP_UP_LEFT,
};

/* A tile's properties. */
enum {
    LEVELS = 0x03,
    BRIDGE = 0x04,
    SLOPE_UP_RIGHT = 0x40, /* the way it runs, seen from the lower left */
    SLOPE_DOWN_RIGHT = 0x80,
    ANY_SLOPE = SLOPE_UP_RIGHT | SLOPE_DOWN_RIGHT,
    IMPASSABLE = 0xF7,
};

/* A layer's redraw is over, or waits at its last stage. */
static bool layer_is_settled(u32 redraw)
{
    u8 stage = rd8(redraw);
    return stage == 0 || stage == 5;
}

static bool party_may_step(void)
{
    if ((rd8(event_flags + 57) & 0x80) != 0 || rd8(map_wanted) != 0 || rd8(field_menu_wanted) != 0 || rd8(touch_state) != 0) {
        return false;
    }
    return layer_is_settled(layer1_redraw_stage) && layer_is_settled(layer2_redraw_stage) && layer_is_settled(layer3_redraw_stage);
}

/* The direction if the tile whose number is kept there goes on with the slope, else 0. */
static u8 step_on_slope(u32 tile_place, u8 slope, u8 direction)
{
    u8 properties = rd8(tile_floors + rd8(tile_place));
    return properties != IMPASSABLE && (properties & slope) != 0 ? direction : 0;
}

/* On a slope, left and right go up and down with it. 0 if the way does not lead along it. */
static u8 find_slope_step(u16 party)
{
    if ((rd8(pad_high) & PAD_RIGHT) != 0) {
        wr8(object_facing + party, FACE_RIGHT);
        if ((rd8(leader_tile_floors) & SLOPE_DOWN_RIGHT) != 0) {
            return step_on_slope(tiles_round_leader + 11, SLOPE_DOWN_RIGHT, STEP_DOWN_RIGHT);
        }
        return step_on_slope(tiles_round_leader + 5, SLOPE_UP_RIGHT, STEP_UP_RIGHT);
    }
    if ((rd8(pad_high) & PAD_LEFT) != 0) {
        wr8(object_facing + party, FACE_LEFT);
        if ((rd8(leader_tile_floors) & SLOPE_DOWN_RIGHT) != 0) {
            /* Asked twice, though the answer cannot have changed. */
            if ((rd8(leader_tile_floors) & SLOPE_DOWN_RIGHT) == 0) {
                return 0;
            }
            return step_on_slope(tiles_round_leader + 3, SLOPE_DOWN_RIGHT, STEP_UP_LEFT);
        }
        return step_on_slope(tiles_round_leader + 9, SLOPE_UP_RIGHT, STEP_DOWN_LEFT);
    }
    return 0;
}

/* Turns the party; true if it can step that way. A door in the way is opened instead. */
static bool turn_and_try(u16 party, u8 picture, u8 facing, u8 direction)
{
    wr8(object_pose + party, picture);
    wr8(object_facing + party, facing);
    struct r_a16_y16_z door = FieldOpenDoorAhead(party);
    if (!door.z) {
        return false;
    }
    bool blocked = FieldStartStep(W(HI(door.a), direction), door.y);
    return !blocked;
}

static bool find_straight_step(u16 party)
{
    if ((rd8(pad_high) & PAD_RIGHT) != 0) {
        return turn_and_try(party, 0x47, FACE_RIGHT, STEP_RIGHT);
    }
    if ((rd8(pad_high) & PAD_LEFT) != 0) {
        return turn_and_try(party, 0x07, FACE_LEFT, STEP_LEFT);
    }
    if ((rd8(pad_high) & PAD_UP) != 0) {
        return turn_and_try(party, 0x04, FACE_UP, STEP_UP);
    }
    if ((rd8(pad_high) & PAD_DOWN) != 0) {
        return turn_and_try(party, 0x01, FACE_DOWN, STEP_DOWN);
    }
    return false;
}

/* Starts a step along a slope. The high byte of A is 0 throughout. */
static u16 start_slope_step(u16 party, u8 direction)
{
    wr8(object_direction + party, direction);
    wr8(step_direction, direction);
    u8 ground = rd8(leader_tile_floors) & BRIDGE;
    if (ground == 0) {
        ground = rd8(leader_tile_floors) & LEVELS;
        if (ground != LEVELS) {
            wr8(party_level, ground);
        }
    }
    FieldLeaderHeadUnderBridge(ground);
    party = FieldLeaderPriorityAhead(ground);
    u16 a = ObjectSetSpeed(ground, party);
    struct r_a16_y16 moved = ScrollFollowObject(a, party);
    wr8(arrival_step_pending, 0);
    wr8(object_steps_left + moved.y, 1);
    a = MapPlaceOverlaySprites(W(HI(moved.a), 1));
    FieldStepCount();
    FieldStepClearPartyFlags();
    wr8(field_step_taken, 1);
    wr8(tile_event_started, 0);
    return W(HI(a), 1);
}

/* Starts a step up, down or across. */
static u16 start_straight_step(void)
{
    FieldStepCount();
    u16 a = FieldStepPoisonAndHeal();
    u16 party = rd16(leader_object);
    a = ObjectSetSpeed(a, party);
    struct r_a16_y16 moved = ScrollFollowObject(a, party);
    wr8(arrival_step_pending, 0);
    wr8(object_steps_left, 1);
    FieldStepClearPartyFlags();
    wr8(event_leader_flags, rd8(event_leader_flags) & 0xDF);
    u8 flags = rd8(event_flags + 55) & 0x7F;
    wr8(event_flags + 55, flags);
    a = MapPlaceOverlaySprites(W(HI(moved.a), flags));
    a = FieldPartyTalk(a);
    wr8(field_step_taken, 1);
    wr8(tile_event_started, 0);
    return W(HI(a), 1);
}

/* No step: the party stands, and may speak or search instead. */
static u16 stand_still(void)
{
    u16 party = rd16(leader_object);
    wr8(object_direction + party, 0);
    wr8(object_steps_left, 0);
    u16 a = MapPlaceOverlaySprites(0);
    a = FieldPartyTalk(a);
    return FieldOpenChest(a);
}

/*
 * @routine C0:485F FieldPartyControl
 * WHAT IT DOES: With the party standing square on a tile, decides from the
 * direction pad whether it takes a step, and which way; if it takes none,
 * button A may speak to somebody or open a chest.
 * HOW: Reads the ground around the party, puts its sprite right for it, and
 * stops all scrolling. Nothing moves while the event bit at $1EB9 bit 7 is
 * set, while a map change, the menu or a redraw of a layer is due, or while
 * $055E says an object has run into the party. On a
 * slope, unless under a bridge there, right and left go diagonally if the next
 * tile carries the slope on. Else the pad is asked in the order right, left,
 * up, down; the party turns, a door in the way is opened, and if the tile is
 * free the step starts: the step counter goes up, relics that heal and poison
 * change hit points, and the speeds and scrolling are set. Speaking is also tried
 * after the start of a straight step, not of a diagonal one.
 * An original slip: standing and straight steps write $0886 without the
 * party's index, so they always change the first object's.
 * WAITS: no.
 * Entry: nothing. Exit: A as the path taken leaves it.
 */
u16 FieldPartyControl(void)
{
    enum { UNDER_BRIDGE = 2 };

    (void)FieldTilesRoundLeader();
    wr8(leader_tile_levels, rd8(leader_tile_floors) & LEVELS);
    FieldLeaderHeadToFront();
    FieldLeaderPriorityHere();

    u16 party = rd16(current_object);
    wr16(object_speed_x + party, 0);
    wr16(object_speed_y + party, 0);
    wr16(scroll_speed_1_x, 0);
    wr16(scroll_speed_1_y, 0);
    wr16(scroll_speed_2_x, 0);
    wr16(scroll_speed_2_y, 0);
    wr16(scroll_speed_3_x, 0);
    wr16(scroll_speed_3_y, 0);
    set8(object_look + party, 0x01);

    if (!party_may_step()) {
        return stand_still();
    }
    bool under_bridge = (rd8(leader_tile_floors) & BRIDGE) != 0 && rd8(party_level) == UNDER_BRIDGE;
    if (!under_bridge && (rd8(leader_tile_floors) & ANY_SLOPE) != 0) {
        u8 direction = find_slope_step(party);
        if (direction != 0) {
            return start_slope_step(party, direction);
        }
    }
    if (find_straight_step(party)) {
        return start_straight_step();
    }
    return stand_still();
}
