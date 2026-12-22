/* Battle animations: flights from one place to another. */
#include "ff6.h"

/*
 * A slot flies from the place at $6F7E and $6F80 to the one at $6F82 and $6F84. The
 * measuring routine takes two places, at $7D, $7E and at $7F, $80, and gives the
 * direction at $85, 256 to the circle, the distance at $86 and how far apart they lie
 * across at $88. The slot keeps the direction at $74DB, the distance at $74DC and how far
 * it has come at $74D9; its offset from its place, $74CE across and $74D0 down, follows
 * from these. $74D8 is its speed or, for a weapon that comes back, a second angle.
 */
enum { QUARTER_TURN = 0x40, HALF_TURN = 0x80 };

static u8 script_byte(void)
{
    return rd8(rd24(anim_script_at));
}

/* The script's second parameter, read as a word with the byte after it. */
static u16 second_parameter(void)
{
    return rd16(rd24(anim_script_at) + 1) & 0xFF;
}

/* Goes back in the script by the second parameter, to fly on. */
static void script_back_by_parameter(void)
{
    u16 back = second_parameter();
    u16 at;

    wr16(display_scratch_10, back);
    at = rd16(anim_script_at);
    wr16(anim_script_at, (u16)(at - back));
}

static struct r_a16_x16 done(u16 slot)
{
    return (struct r_a16_x16){ 0, slot };
}

static void add_to(u32 place, u16 change)
{
    wr16(place, (u16)(rd16(place) + change));
}

/* Copies one coordinate for the measuring, with $FF for one off the screen. */
static void copy_seen(u32 to, u32 from_low, u32 from_high)
{
    wr8(to, rd8(from_low));
    if ((rd8(from_high) & 1) != 0) {
        wr8(to, 0xFF);
    }
}

/*
 * @routine C1:F880 BattleGfxAnimSetGoal
 * WHAT IT DOES: Script command: gives the slot a fixed place on the screen to fly to.
 * HOW: Two parameters, across and down. The first counts from the right edge if the
 * slot's pictures are mirrored.
 * WAITS: no.
 * Entry: nothing. Exit: 0 and the slot.
 */
struct r_a16_x16 BattleGfxAnimSetGoal(void)
{
    u16 slot = rd16(animation_slot);
    u16 mirrored = rd16(slot_facing + slot) & 0xFF;
    u16 across = rd16(rd24(anim_script_at)) & 0xFF;

    if (mirrored != 0) {
        across ^= 0xFF;
    }
    wr16(slot_end_x + slot, across);
    (void)inc16(anim_script_at);
    wr16(slot_end_y + slot, rd16(rd24(anim_script_at)) & 0xFF);
    return done(slot);
}

/* A random place within the goal's width or height of `tiles` tiles, for the measuring.
   `acc` is what A holds. Returns the coordinate. */
static u8 scatter(u16 acc, u32 tiles_at, u32 goal_at)
{
    u8 random = BattleGfxRandom(acc);
    u8 half = (u8)((rd8(tiles_at) >> 1) << 2);
    u8 offset;

    wr8(display_scratch_1, half);
    (void)BattleGfxStartMultiply(W(random, half << 1));
    offset = rd8(RDMPYH);
    offset -= rd8(display_scratch_1);
    wr8(display_scratch_1, offset);
    wr8(display_scratch_2, rd8(goal_at));
    return BattleGfxAddInsideScreen();
}

/*
 * @routine C1:F8F3 BattleGfxAnimAimAtRandomSpot
 * WHAT IT DOES: Script command: aims the slot at a random spot of its target's figure.
 * HOW: Across and down each, a random number is multiplied by the figure's size at $74D2
 * and $74D3, at four pixels for each tile, and taken from the middle. Then the flight is
 * measured. No parameter, so the pointer goes back one.
 * WAITS: no.
 * Entry: acc: high byte 0. Exit: 0 and the slot.
 */
struct r_a16_x16 BattleGfxAnimAimAtRandomSpot(u16 acc)
{
    u16 slot = rd16(animation_slot);
    u8 down;
    u8 spot;

    wr8(line_to, rd8(slot_start_x + slot));
    down = rd8(slot_start_y + slot);
    wr8(line_to + 1, down);
    spot = scatter(W(HI(acc), down), slot_target_size + slot, slot_end_x + slot);
    wr8(line_from, spot);
    spot = scatter(spot, slot_target_size + 1 + slot, slot_end_y + slot);
    wr8(line_from + 1, spot);
    (void)BattleGfxMeasureLine();
    slot = rd16(animation_slot);
    wr8(slot_direction + slot, rd8(line_angle));
    wr16(slot_distance + slot, rd16(line_length));
    (void)dec16(anim_script_at);
    wr16(slot_distance_gone + slot, 0);
    return done(slot);
}

/*
 * @routine C1:F961 BattleGfxAddInsideScreen
 * WHAT IT DOES: Adds a signed offset to a coordinate and keeps the sum at $F8 at most.
 * HOW: A sum that leaves 0 to 255, below or above, becomes $F8 as well, unless its low
 * byte is $F8 or more, which then stands.
 * WAITS: no.
 * Entry: the offset at $10, the coordinate at $12. Exit: the sum, whose low byte is at $14
 * as well.
 */
u8 BattleGfxAddInsideScreen(void)
{
    enum { LAST = 0xF8 };
    bool negative = (rd8(display_scratch_1) & 0x80) != 0;
    bool carry = false;
    u8 at = rd8(display_scratch_2);
    u8 sum = add8(at, rd8(display_scratch_1), &carry);
    bool outside = negative ? !carry : carry;

    wr8(display_scratch_3, sum);
    if (outside) {
        return sum >= LAST ? sum : LAST;
    }
    return sum < LAST ? sum : LAST;
}

/*
 * @routine C1:F993 BattleGfxAnimMeasureBackward
 * WHAT IT DOES: Script command: measures the slot's flight from its goal to its start.
 * HOW: The low bytes of the two places, exchanged; goes on as the usual measuring does.
 * WAITS: no.
 * Entry: nothing. Exit: 0 and the slot.
 */
struct r_a16_x16 BattleGfxAnimMeasureBackward(void)
{
    u16 slot = rd16(animation_slot);

    wr8(line_from, rd8(slot_start_x + slot));
    wr8(line_from + 1, rd8(slot_start_y + slot));
    wr8(line_to, rd8(slot_end_x + slot));
    wr8(line_to + 1, rd8(slot_end_y + slot));
    return BattleGfxAnimKeepFlight();
}

/*
 * @routine C1:F9AC BattleGfxAnimFlightDirection
 * WHAT IT DOES: Tells the direction from the slot's start to its goal.
 * HOW: Takes the two places and measures; the slot itself is not changed.
 * WAITS: no.
 * Entry: nothing. Exit: the direction, 256 to the circle.
 */
u16 BattleGfxAnimFlightDirection(void)
{
    u16 acc;

    BattleGfxAnimTakeFlightEnds();
    acc = BattleGfxMeasureLine();
    return W(HI(acc), rd8(line_angle));
}

/*
 * @routine C1:F9B5 BattleGfxAnimTakeFlightEnds
 * WHAT IT DOES: Puts the slot's start and goal where the measuring routine takes them.
 * HOW: The low bytes; a coordinate with bit 8 set, which is off the screen, becomes $FF.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxAnimTakeFlightEnds(void)
{
    u16 slot = rd16(animation_slot);

    copy_seen(line_to, slot_start_x + slot, slot_start_x + 1 + slot);
    copy_seen(line_to + 1, slot_start_y + slot, slot_start_y + 1 + slot);
    copy_seen(line_from, slot_end_x + slot, slot_end_x + 1 + slot);
    copy_seen(line_from + 1, slot_end_y + slot, slot_end_y + 1 + slot);
}

/*
 * @routine C1:F9F9 BattleGfxAnimMeasureFlight
 * WHAT IT DOES: Script command: measures the slot's flight from its start to its goal.
 * HOW: Takes the two places and runs on.
 * WAITS: no.
 * Entry: nothing. Exit: 0 and the slot.
 */
struct r_a16_x16 BattleGfxAnimMeasureFlight(void)
{
    BattleGfxAnimTakeFlightEnds();
    return BattleGfxAnimKeepFlight();
}

/*
 * @routine C1:F9FC BattleGfxAnimKeepFlight
 * WHAT IT DOES: Measures from one place to another and gives the slot the result.
 * HOW: The direction, the distance and the part of it that goes across; the distance
 * flown starts at 0. For a command without a parameter: the pointer goes back one.
 * WAITS: no.
 * Entry: the places at $7D to $80. Exit: 0 and the slot.
 */
struct r_a16_x16 BattleGfxAnimKeepFlight(void)
{
    u16 slot;

    (void)BattleGfxMeasureLine();
    slot = rd16(animation_slot);
    wr8(slot_distance_across + slot, rd8(line_across_size));
    wr8(slot_direction + slot, rd8(line_angle));
    wr16(slot_distance + slot, rd16(line_length));
    (void)dec16(anim_script_at);
    wr16(slot_distance_gone + slot, 0);
    return done(slot);
}

/*
 * @routine C1:FA1C BattleGfxAnimPlaceOnFlight
 * WHAT IT DOES: Works out the slot's offset from its direction and the distance it has come.
 * HOW: The sine of the direction times the distance goes down, that of the direction a
 * quarter turn on goes across.
 * WAITS: no.
 * Entry: slot: the slot, which $7AF6 holds too. Exit: 0 and the slot.
 */
struct r_a16_x16 BattleGfxAnimPlaceOnFlight(u16 slot)
{
    u8 direction;

    wr8(display_scratch_11, rd8(slot_distance_gone + slot));
    wr8(display_scratch_11 + 1, rd8(slot_distance_gone + 1 + slot));
    direction = rd8(slot_direction + slot);
    (void)BattleGfxSineTimes((u8)(direction + QUARTER_TURN));
    slot = rd16(animation_slot);
    wr16(slot_offset_x + slot, rd16(display_scratch_13));
    direction = rd8(slot_direction + slot);
    (void)BattleGfxSineTimes(direction);
    slot = rd16(animation_slot);
    wr16(slot_offset_y + slot, rd16(display_scratch_13));
    return done(slot);
}

/*
 * @routine C1:FA50 BattleGfxAnimSetDistance
 * WHAT IT DOES: Script command: puts the slot a given distance along its flight.
 * HOW: The parameter is the distance; goes on into the placing.
 * WAITS: no.
 * Entry: nothing. Exit: 0 and the slot.
 */
struct r_a16_x16 BattleGfxAnimSetDistance(void)
{
    u16 slot = rd16(animation_slot);
    u8 distance = script_byte();

    wr8(slot_distance_gone + slot, distance);
    wr8(slot_distance_gone + 1 + slot, 0);
    return BattleGfxAnimPlaceOnFlight(slot);
}

/*
 * @routine C1:FA5E BattleGfxAnimLeapForward
 * WHAT IT DOES: Script command: takes a party member a step along his flight on an arc, and
 * goes back in the script until he is there.
 * HOW: Two parameters: the step, and how far to go back. The member and the slot are
 * placed first; the slot's picture gets the arc's height added as well. When the whole
 * distance is covered the script goes on and the member's height goes to 0.
 * WAITS: no.
 * Entry: nothing. Exit: 0 and the slot.
 */
struct r_a16_x16 BattleGfxAnimLeapForward(void)
{
    struct r_a16_x16_y16 at = BattleGfxAnimMemberOnArc(rd16(animation_slot));
    u16 come;

    wr8(display_scratch_10, script_byte());
    wr8(display_scratch_10 + 1, 0);
    come = rd16(slot_distance_gone + at.x);
    if (come >= rd16(slot_distance + at.x)) {
        (void)inc16(anim_script_at);
        wr16(member_shift_y_b + at.y, 0);
    } else {
        come += rd16(display_scratch_10);
        wr16(slot_distance_gone + at.x, come);
        add_to(slot_offset_y + at.x, rd16(display_scratch_13));
        script_back_by_parameter();
    }
    return done(rd16(animation_slot));
}

/*
 * @routine C1:FAA3 BattleGfxAnimLeapBack
 * WHAT IT DOES: Script command: takes a party member a step back along his flight on an
 * arc, and goes back in the script until he is home.
 * HOW: As the command before, with the distance going down; when it falls below 0 all
 * three of the member's shifts go to 0 and the script goes on.
 * WAITS: no.
 * Entry: nothing. Exit: 0 and the slot.
 */
struct r_a16_x16 BattleGfxAnimLeapBack(void)
{
    struct r_a16_x16_y16 at = BattleGfxAnimMemberOnArc(rd16(animation_slot));
    u16 left;

    wr8(display_scratch_10, script_byte());
    wr8(display_scratch_10 + 1, 0);
    left = rd16(slot_distance_gone + at.x);
    left -= rd16(display_scratch_10);
    wr16(slot_distance_gone + at.x, left);
    if ((left & 0x8000) != 0) {
        u16 record;

        (void)inc16(anim_script_at);
        record = rd16(anim_owner_record);
        wr16(member_leap_x + record, 0);
        wr16(member_leap_y + record, 0);
        wr16(member_shift_y_b + record, 0);
    } else {
        add_to(slot_offset_y + at.x, rd16(display_scratch_13));
        script_back_by_parameter();
    }
    return done(rd16(animation_slot));
}

/*
 * @routine C1:FAEE BattleGfxAnimFly
 * WHAT IT DOES: Script command: flies the slot a step straight on, and goes back in the
 * script until it is there.
 * HOW: Two parameters: the step, and how far to go back. The slot is placed first and the
 * step added after. With 0 for the second the script goes on at once.
 * WAITS: no.
 * Entry: nothing. Exit: 0 and the slot.
 */
struct r_a16_x16 BattleGfxAnimFly(void)
{
    u16 slot = rd16(animation_slot);
    u8 speed = script_byte();
    u16 come;

    wr8(slot_orbit_angle + slot, speed);
    slot = BattleGfxAnimPlaceOnFlight(slot).x;
    wr16(display_scratch_10, rd16(slot_orbit_angle + slot) & 0xFF);
    come = rd16(slot_distance_gone + slot);
    come += rd16(display_scratch_10);
    wr16(slot_distance_gone + slot, come);
    if (come >= rd16(slot_distance + slot)) {
        (void)inc16(anim_script_at);
    } else {
        u16 back = second_parameter();

        wr16(display_scratch_10, back);
        if (back == 0) {
            (void)inc16(anim_script_at);
        } else {
            u16 at = rd16(anim_script_at);

            wr16(anim_script_at, (u16)(at - back));
        }
    }
    return done(slot);
}

/*
 * @routine C1:FB30 BattleGfxAnimPlaceOnReturnFlight
 * WHAT IT DOES: Places a slot that flies to its goal and back in a bend.
 * HOW: The angle at $74D8 runs through half a turn. Its sine times the whole distance is
 * how far the slot has come, so that it is at the goal in the middle and home at the end.
 * A second sine, $18 high and going round twice as fast, is added down.
 * WAITS: no.
 * Entry: nothing. Exit: 0 and the slot.
 */
struct r_a16_x16 BattleGfxAnimPlaceOnReturnFlight(void)
{
    enum { BEND = 0x18, BEND_START = 0x90 };
    u16 slot = rd16(animation_slot);
    u16 come;
    u8 angle;

    wr16(display_scratch_11, rd16(slot_distance + slot));
    (void)BattleGfxSineTimes(rd8(slot_orbit_angle + slot));
    slot = rd16(animation_slot);
    come = rd16(display_scratch_13);
    wr16(slot_distance_gone + slot, come);
    slot = BattleGfxAnimPlaceOnFlight(slot).x;
    wr16(display_scratch_11, BEND);
    angle = rd8(slot_orbit_angle + slot);
    angle += QUARTER_TURN;
    angle <<= 1;
    angle += BEND_START;
    (void)BattleGfxSineTimes(angle);
    slot = rd16(animation_slot);
    add_to(slot_offset_y + slot, rd16(display_scratch_13));
    return done(slot);
}

/*
 * @routine C1:FB76 BattleGfxAnimFlyAndReturn
 * WHAT IT DOES: Script command: a frame of the flight to the goal and back, going back in
 * the script until the slot is home.
 * HOW: The second byte after the command says how far to go back. The angle grows by 3
 * each frame, by 2 when start and goal lie 128 or more apart across. From the middle on
 * the pictures are drawn behind the figure.
 * WAITS: no.
 * Entry: nothing. Exit: 0 and the slot.
 */
struct r_a16_x16 BattleGfxAnimFlyAndReturn(void)
{
    u16 slot = BattleGfxAnimPlaceOnReturnFlight().x;
    u8 angle;

    wr8(display_scratch_10, rd8(slot_distance_across + slot) >> 7);
    angle = 3;
    angle -= rd8(display_scratch_10);
    angle += rd8(slot_orbit_angle + slot);
    wr8(slot_orbit_angle + slot, angle);
    if (angle >= HALF_TURN) {
        (void)inc16(anim_script_at);
    } else {
        if (angle >= QUARTER_TURN) {
            wr8(slot_behind + slot, 1);
        }
        script_back_by_parameter();
    }
    return done(slot);
}

/*
 * @routine C1:FBEA BattleGfxAnimStartReturnFlight
 * WHAT IT DOES: Script command: starts a flight past the target and back.
 * HOW: The goal is moved on by half the target's width, at $74D2 in tiles, away from the
 * start: to the right up to $F8, to the left without a check. The parameter is the angle
 * to begin at.
 * WAITS: no.
 * Entry: nothing. Exit: 0 and the slot.
 */
struct r_a16_x16 BattleGfxAnimStartReturnFlight(void)
{
    enum { RIGHT_EDGE = 0xF8 };
    u16 slot = rd16(animation_slot);
    u8 goal;

    wr8(display_scratch_10, (u8)(rd8(slot_target_size + slot) << 2));
    wr8(line_to, rd8(slot_start_x + slot));
    wr8(line_to + 1, rd8(slot_start_y + slot));
    wr8(line_from, rd8(slot_end_x + slot));
    wr8(line_from + 1, rd8(slot_end_y + slot));
    goal = rd8(line_from);
    if (goal >= rd8(line_to)) {
        bool carry = false;

        goal = rd8(line_from);
        wr8(line_from, add8(goal, rd8(display_scratch_10), &carry));
        if (carry) {
            wr8(line_from, RIGHT_EDGE);
        }
    } else {
        goal = rd8(line_from);
        goal -= rd8(display_scratch_10);
        wr8(line_from, goal);
    }
    (void)BattleGfxMeasureLine();
    slot = rd16(animation_slot);
    wr8(slot_distance_across + slot, rd8(line_across_size));
    wr8(slot_direction + slot, rd8(line_angle));
    wr16(slot_distance + slot, rd16(line_length));
    wr16(slot_distance_gone + slot, 0);
    wr8(slot_orbit_angle + slot, script_byte());
    return BattleGfxAnimPlaceOnReturnFlight();
}
