/* Battle animations: pictures and party members that home in on a target. */
#include "ff6.h"

/*
 * A slot of 16 bytes holds what one animation script has; $7AF6 is the slot at work. The
 * way it flies is at $74DB, an angle of 256 to a turn. $60AF is how far it may turn in one
 * frame, and grows while it flies, so that it reaches its target in the end.
 */
enum { QUARTER_TURN = 0x40, NEAR = 4 };

/* The byte `at` places after the script command at work. */
static u8 script_byte(u16 at)
{
    return rd8(rd24(anim_script_at) + at);
}

/* Sends the script back by its second parameter, to do the same once more. */
static void loop_back(void)
{
    u16 distance = rd16(rd24(anim_script_at) + 1) & 0x00FF;

    wr16(display_scratch_10, distance);
    wr16(anim_script_at, rd16(anim_script_at) - distance);
}

/* Turns the slot's way toward the line just measured, the shorter way round. */
static void turn_to_target(u16 slot, u8 grow_mask)
{
    u8 way, difference, turn;

    wr8(display_scratch_11, grow_mask);
    BattleGfxAnimLimitTurn(slot);
    difference = rd8(line_angle);
    difference -= rd8(slot_direction + slot);
    way = rd8(slot_direction + slot);
    turn = rd8(display_scratch_10);
    wr8(slot_direction + slot, (difference & 0x80) != 0 ? way - turn : way + turn);
}

/* Whether the next step would reach the target. The distance goes to `distance`. */
static bool at_target(u8 *distance)
{
    wr8(display_scratch_11, script_byte(0) + NEAR);
    *distance = rd8(line_length);
    return *distance < rd8(display_scratch_11);
}

/* Puts into $28 one part of a step: down for the way itself, across a quarter turn on. */
static void find_step(u16 slot, u8 turned)
{
    u8 way;

    wr16(display_scratch_11, script_byte(0));
    way = rd8(slot_direction + slot);
    way += turned;
    (void)BattleGfxSineTimes(way);
}

/*
 * @routine C1:DBA2 BattleGfxAnimHomePicture
 * WHAT IT DOES: Script command: flies the slot's picture one step toward its target,
 * turning as it goes.
 * HOW: The slot's place at $6A3A and $6A3C counts as $FF when bit 8 is set. The line from
 * there to the target at $6F82 and $6F84 gives an angle and a distance. The way is turned
 * toward that angle, the turn allowed growing every eighth frame. Parameters: the step in
 * dots, and how far to go back in the script for the next frame. Within a step and four dots
 * of the target the script goes on instead.
 * WAITS: no.
 * Entry: nothing. Exit: the distance when the target is reached, else 0; the slot.
 */
struct r_a16_x16 BattleGfxAnimHomePicture(void)
{
    enum { GROW_MASK = 7 };
    u16 slot = rd16(animation_slot);
    u16 place;
    u8 distance;

    place = rd16(slot_x + slot);
    wr16(display_scratch_10, place);
    if ((place & 0x0100) != 0) {
        wr16(display_scratch_10, 0x00FF);
    }
    place = rd16(slot_y + slot);
    wr16(display_scratch_11, place);
    if ((place & 0x0100) != 0) {
        wr16(display_scratch_11, 0x00FF);
    }
    wr8(line_to, rd8(display_scratch_10));
    wr8(line_to + 1, rd8(display_scratch_11));
    wr8(line_from, rd8(slot_end_x + slot));
    wr8(line_from + 1, rd8(slot_end_y + slot));
    (void)BattleGfxMeasureLine();

    slot = rd16(animation_slot);
    turn_to_target(slot, GROW_MASK);
    if (at_target(&distance)) {
        wr16(anim_script_at, rd16(anim_script_at) + 1);
        return (struct r_a16_x16){ distance, slot };
    }

    find_step(slot, QUARTER_TURN);
    slot = rd16(animation_slot);
    place = rd16(slot_x + slot);
    place += rd16(display_scratch_13);
    wr16(slot_x + slot, place);
    find_step(slot, 0);
    slot = rd16(animation_slot);
    place = rd16(slot_y + slot);
    place += rd16(display_scratch_13);
    wr16(slot_y + slot, place);
    loop_back();
    return (struct r_a16_x16){ 0, rd16(animation_slot) };
}

/*
 * @routine C1:E7CD BattleGfxAnimLimitTurn
 * WHAT IT DOES: Finds how far a homing slot turns in this frame, and lets later turns be
 * wider.
 * HOW: The turn is the difference between the angle to the target and the slot's way, its
 * size only, and at most $60AF. While $60AF is below 16 it grows by one each time the count
 * at $60B0 has none of the mask's bits.
 * WAITS: no.
 * Entry: the slot; $85, the angle to the target; $24, the mask. Exit: $22, the turn.
 */
void BattleGfxAnimLimitTurn(u16 slot)
{
    enum { WIDEST_GROWN = 0x10 };
    u8 turn, limit;

    turn = rd8(line_angle);
    turn -= rd8(slot_direction + slot);
    if ((turn & 0x80) != 0) {
        turn = 0 - turn;
    }
    if (turn >= rd8(anim_turn_speed)) {
        turn = rd8(anim_turn_speed);
    }
    wr8(display_scratch_10, turn);

    limit = rd8(anim_turn_speed);
    if (limit < WIDEST_GROWN) {
        u8 frames;

        inc8(anim_turn_count);
        frames = rd8(anim_turn_count);
        if ((frames & rd8(display_scratch_11)) == 0) {
            inc8(anim_turn_speed);
        }
    }
}

/*
 * @routine C1:E7FB BattleGfxAnimMeasureMemberToTarget
 * WHAT IT DOES: Measures the line from the slot's party member to the slot's target.
 * HOW: The member's place with its shifts, across $61B7, $61C5 and $61D4, down $61B9 and
 * $61C7. A place with bit 8 set counts as $FF.
 * WAITS: no.
 * Entry: acc: high byte 0. Exit: as C1:6C8E: $85, the angle; $86, the distance.
 */
u16 BattleGfxAnimMeasureMemberToTarget(u16 acc)
{
    struct r_x16_y16 at = BattleGfxAnimFindOwnerRecord(acc);
    u16 place;

    place = rd16(member_x + at.y);
    place += rd16(member_leap_x + at.y);
    place += rd16(member_shift_x_b + at.y);
    wr16(display_scratch_10, place);
    place = rd16(member_y + at.y);
    place += rd16(member_leap_y + at.y);
    wr16(display_scratch_11, place);

    wr8(line_to, (rd8(display_scratch_10 + 1) & 1) != 0 ? 0xFF : rd8(display_scratch_10));
    wr8(line_to + 1, (rd8(display_scratch_11 + 1) & 1) != 0 ? 0xFF : rd8(display_scratch_11));
    wr8(line_from, rd8(slot_end_x + at.x));
    wr8(line_from + 1, rd8(slot_end_y + at.x));
    return BattleGfxMeasureLine();
}

/* Lets a member that comes to the edge of the screen turn straight to his target. */
static void turn_freely_at_edge(u16 place)
{
    enum { FIRST_INSIDE = 0x10, FIRST_OUTSIDE = 0xF0, NO_LIMIT = 0xFF };

    if (place < FIRST_INSIDE || place >= FIRST_OUTSIDE) {
        wr8(anim_turn_speed, NO_LIMIT);
    }
}

/*
 * @routine C1:E843 BattleGfxAnimHomeMember
 * WHAT IT DOES: Script command: flies the slot's party member one step toward its target,
 * turning as he goes.
 * HOW: As C1:DBA2 does with a picture, but it is the member's shifts at $61C5 and $61C7
 * that move, and the turn allowed grows every fourth frame. Within 16 dots of the screen's
 * edges, or beyond them, any turn is allowed.
 * WAITS: no.
 * Entry: acc: high byte 0. Exit: the distance when the target is reached, else 0; the slot.
 */
struct r_a16_x16 BattleGfxAnimHomeMember(u16 acc)
{
    enum { GROW_MASK = 3 };
    u16 slot, record, place;
    u8 distance;

    (void)BattleGfxAnimMeasureMemberToTarget(acc);
    slot = rd16(animation_slot);
    turn_to_target(slot, GROW_MASK);
    if (at_target(&distance)) {
        wr16(anim_script_at, rd16(anim_script_at) + 1);
        return (struct r_a16_x16){ distance, slot };
    }

    find_step(slot, QUARTER_TURN);
    record = rd16(anim_owner_record);
    place = rd16(member_leap_x + record);
    place += rd16(display_scratch_13);
    wr16(member_leap_x + record, place);
    place += rd16(member_x + record);
    place += rd16(member_shift_x_b + record);
    turn_freely_at_edge(place & 0x01FF);

    slot = rd16(animation_slot);
    find_step(slot, 0);
    record = rd16(anim_owner_record);
    place = rd16(member_leap_y + record);
    place += rd16(display_scratch_13);
    wr16(member_leap_y + record, place);
    place += rd16(member_y + record);
    place &= 0x01FF;
    wr16(display_scratch_13, place);
    turn_freely_at_edge(place);
    loop_back();
    return (struct r_a16_x16){ 0, rd16(animation_slot) };
}
