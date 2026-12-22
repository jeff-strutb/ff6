/* Battle animations: script commands that place party members and turn them. */
#include "ff6.h"

/*
 * An animation slot has 16 bytes in each of its tables: at $6A38 who acts, at $6F7E the
 * place it starts from and at $6F82 the one it goes to, at $6F87 which way it faces. A
 * party member has 32 bytes from $61AE on: his place at $61B7 and $61B9, and two pairs of
 * shifts that are added to it.
 */

enum { MEMBER_SIZE = 0x20 };

/* The byte `at` places after the number of the script command at work. */
static u8 script_byte(u16 at)
{
    return rd8(rd24(anim_script_at) + at);
}

/* Where a member is seen, across: his place with both shifts. */
static u16 seen_across(u16 member)
{
    u16 across = rd16(member_x + member);

    across += rd16(member_leap_x + member);
    return (u16)(across + rd16(member_shift_x_b + member));
}

/* The same, down. */
static u16 seen_down(u16 member)
{
    u16 down = rd16(member_y + member);

    down += rd16(member_leap_y + member);
    return (u16)(down + rd16(member_shift_y_b + member));
}

/* Puts a signed byte of the script in a word whose high byte is 0. */
static void signed_byte(u16 at, u32 word)
{
    u8 value = script_byte(at);

    if ((value & 0x80) != 0) {
        dec8(word + 1);
    }
    wr8(word, value);
}

/* Puts a member at a place across and takes his shifts away. */
static void set_across(u16 member, u16 across)
{
    wr16(member_x + member, across);
    wr16(member_leap_x + member, 0);
    wr16(member_shift_x_b + member, 0);
}

/* The same, down. */
static void set_down(u16 member, u16 down)
{
    wr16(member_y + member, down);
    wr16(member_leap_y + member, 0);
    wr16(member_shift_y_b + member, 0);
}

/* Asks for the poses that suit the way the slot goes, out of a table of two times eight. */
static u16 pose_by_way(u32 table)
{
    u16 angle = BattleGfxAnimFlightDirection();
    struct r_x16_y16 at = BattleGfxSlotActingMember(angle);
    u8 row = rd8(slot_facing + at.x) != 0 ? 8 : 0;
    u8 pose;

    wr8(display_scratch_1, row);
    pose = rd8(table + W(HI(angle), (LO(angle) >> 5) + row));
    wr8(member_asked_pose_row + at.y, pose);
    return W(HI(angle), pose);
}

/*
 * @routine C2:BBFA BattleGfxClearSlotOffset
 * WHAT IT DOES: Puts an animation slot back on its place.
 * HOW: Zeroes the two words that are added to it.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxClearSlotOffset(void)
{
    u16 slot = rd16(animation_slot);

    wr16(slot_offset_x + slot, 0);
    wr16(slot_offset_y + slot, 0);
}

/*
 * @routine C2:C1B3 BattleGfxScriptPoseByWayB
 * WHAT IT DOES: Script command: gives the member who acts poses $18 to $1B, the one that
 * suits the way he is about to go.
 * HOW: The angle from the slot's start to its goal in steps of an eighth of a turn, and
 * which way he faces, pick from the table at C2:C1A3.
 * WAITS: no.
 * Entry: nothing. Exit: the pose.
 */
u16 BattleGfxScriptPoseByWayB(void)
{
    return pose_by_way(way_poses_b);
}

/*
 * @routine C2:C1D6 BattleGfxScriptShiftGoal
 * WHAT IT DOES: Script command: moves the slot's goal by a way across and a way down.
 * HOW: Two signed parameters. For a slot that faces the other way the way across is turned
 * round. The original also reads the slot's start at $6F7E and $6F80, for nothing.
 * WAITS: no.
 * Entry: nothing. Exit: 0.
 */
u16 BattleGfxScriptShiftGoal(void)
{
    u16 across, down, slot;

    wr8(display_scratch_1 + 1, 0);
    wr8(display_scratch_2 + 1, 0);
    signed_byte(1, display_scratch_1);
    signed_byte(2, display_scratch_2);
    slot = rd16(animation_slot);
    if (LO(rd16(slot_facing + slot)) != 0) {
        wr16(display_scratch_1, (u16)(0 - rd16(display_scratch_1)));
    }
    across = rd16(slot_end_x + slot);
    wr16(slot_end_x + slot, (u16)(across + rd16(display_scratch_1)));
    down = rd16(slot_end_y + slot);
    wr16(slot_end_y + slot, (u16)(down + rd16(display_scratch_2)));
    inc16(anim_script_at);
    inc16(anim_script_at);
    return 0;
}

/*
 * @routine C2:C247 BattleGfxScriptPoseByWay
 * WHAT IT DOES: Script command: gives the member who acts poses 2 to 5, the one that suits
 * the way he is about to go.
 * HOW: As C2:C1B3, with the table at C2:C237.
 * WAITS: no.
 * Entry: nothing. Exit: the pose.
 */
u16 BattleGfxScriptPoseByWay(void)
{
    return pose_by_way(way_poses);
}

/*
 * @routine C2:C26A BattleGfxScriptPutMemberAt
 * WHAT IT DOES: Script command: puts the member who acts at a place on the screen.
 * HOW: The two parameters are the place across and down; his shifts are taken away.
 * WAITS: no.
 * Entry: the high byte of A, always 0. Exit: 0.
 */
u16 BattleGfxScriptPutMemberAt(u16 a)
{
    u8 across, down;
    u16 member;

    across = script_byte(1);
    wr8(display_scratch_1, across);
    down = script_byte(2);
    wr8(display_scratch_2, down);
    wr8(display_scratch_1 + 1, 0);
    wr8(display_scratch_2 + 1, 0);
    member = BattleGfxSlotActingMember(W(HI(a), down)).y;
    set_across(member, across);
    set_down(member, down);
    inc16(anim_script_at);
    inc16(anim_script_at);
    return 0;
}

/*
 * @routine C2:C29F BattleGfxSlotTargetMember
 * WHAT IT DOES: The record of the party member the slot is aimed at.
 * HOW: His number at $6A39 times 32.
 * WAITS: no.
 * Entry: the high byte of A, always 0. Exit: the record's offset, also at $7AF8.
 */
u16 BattleGfxSlotTargetMember(u16 a)
{
    u16 slot = rd16(animation_slot);

    return BattleGfxMemberRecord(W(HI(a), rd8(slot_target + slot)));
}

/*
 * @routine C2:C2A7 BattleGfxSlotActingMember
 * WHAT IT DOES: The slot at work and the record of the party member who acts in it.
 * HOW: His number at $6A38 times 32.
 * WAITS: no.
 * Entry: the high byte of A, always 0. Exit: x, the slot; y, the record's offset, also at
 * $7AF8.
 */
struct r_x16_y16 BattleGfxSlotActingMember(u16 a)
{
    u16 slot = rd16(animation_slot);
    u16 member = BattleGfxMemberRecord(W(HI(a), rd8(slot_owner + slot)));

    return (struct r_x16_y16){ slot, member };
}

/*
 * @routine C2:C2AD BattleGfxMemberRecord
 * WHAT IT DOES: Turns a party member's number into the offset of his record.
 * HOW: Times 32 in eight bits, so an enemy's bit 7 falls out.
 * WAITS: no.
 * Entry: a, the number, high byte 0. Exit: the offset, also at $7AF8.
 */
u16 BattleGfxMemberRecord(u16 a)
{
    u16 member = W(HI(a), (u8)(LO(a) << 5));

    wr16(anim_owner_record, member);
    return member;
}

/*
 * @routine C2:C2B7 BattleGfxScriptGoalAtCharacter
 * WHAT IT DOES: Script command: makes the place where a character stands the slot's goal.
 * HOW: The parameter is his number, looked for at $2EC6; the first member is taken if he is
 * not in the party. The goal is his place with both shifts.
 * WAITS: no.
 * Entry: nothing. Exit: 0.
 */
u16 BattleGfxScriptGoalAtCharacter(void)
{
    enum { MEMBERS = 4 };
    u8 who = script_byte(1);
    u16 place = 0;
    u16 member;
    u16 slot;

    wr8(display_scratch_1, who);
    while (place != MEMBERS && rd8(member_character + place * MEMBER_SIZE) != who) {
        place++;
    }
    if (place == MEMBERS) {
        place = 0;
    }
    member = (u16)(place * MEMBER_SIZE);
    slot = rd16(animation_slot);
    wr16(slot_end_x + slot, seen_across(member));
    wr16(slot_end_y + slot, seen_down(member));
    inc16(anim_script_at);
    return 0;
}

/* Where the places that the scripts have set aside begin for the member who acts. */
static u16 kept_place(u16 a, u16 slot)
{
    return W(HI(a), (u8)(rd8(slot_owner + slot) << 2));
}

/*
 * @routine C2:C303 BattleGfxScriptGoalAtKeptPlace
 * WHAT IT DOES: Script command: makes the place set aside for the member who acts the
 * slot's goal.
 * HOW: Two words from $6236, four bytes to a member.
 * WAITS: no.
 * Entry: the high byte of A, always 0. Exit: 0.
 */
u16 BattleGfxScriptGoalAtKeptPlace(u16 a)
{
    u16 slot = rd16(animation_slot);
    u16 kept = kept_place(a, slot);

    wr16(slot_end_x + slot, rd16(member_kept_across + kept));
    wr16(slot_end_y + slot, rd16(member_kept_down + kept));
    return 0;
}

/*
 * @routine C2:C31E BattleGfxScriptKeepPlace
 * WHAT IT DOES: Script command: sets the place of the member who acts aside.
 * HOW: Copies it, without his shifts, to $6236.
 * WAITS: no.
 * Entry: the high byte of A, always 0. Exit: 0.
 */
u16 BattleGfxScriptKeepPlace(u16 a)
{
    struct r_x16_y16 at = BattleGfxSlotActingMember(a);
    u16 kept = kept_place(a, at.x);

    wr16(member_kept_across + kept, rd16(member_x + at.y));
    wr16(member_kept_down + kept, rd16(member_y + at.y));
    return 0;
}

/*
 * @routine C2:C339 BattleGfxScriptBackToKeptPlace
 * WHAT IT DOES: Script command: puts the member who acts back at the place set aside.
 * HOW: Copies it from $6236 and takes his shifts away.
 * WAITS: no.
 * Entry: the high byte of A, always 0. Exit: 0.
 */
u16 BattleGfxScriptBackToKeptPlace(u16 a)
{
    struct r_x16_y16 at = BattleGfxSlotActingMember(a);
    u16 kept = kept_place(a, at.x);

    set_across(at.y, rd16(member_kept_across + kept));
    set_down(at.y, rd16(member_kept_down + kept));
    return 0;
}

/*
 * @routine C2:C362 BattleGfxScriptStayHere
 * WHAT IT DOES: Script command: makes the place where the member who acts is seen just now
 * his place for good, and the slot's start.
 * HOW: Adds both shifts to it and takes them away.
 * WAITS: no.
 * Entry: the high byte of A, always 0. Exit: 0.
 */
u16 BattleGfxScriptStayHere(u16 a)
{
    struct r_x16_y16 at = BattleGfxSlotActingMember(a);
    u16 across = seen_across(at.y);
    u16 down;

    wr16(member_x + at.y, across);
    wr16(slot_start_x + at.x, across);
    wr16(member_leap_x + at.y, 0);
    wr16(member_shift_x_b + at.y, 0);
    down = seen_down(at.y);
    wr16(member_y + at.y, down);
    wr16(slot_start_y + at.x, down);
    wr16(member_leap_y + at.y, 0);
    wr16(member_shift_y_b + at.y, 0);
    return 0;
}

/*
 * @routine C2:C39B BattleGfxScriptFaceWay
 * WHAT IT DOES: Script command: has the member who acts look to the right, or to the left.
 * HOW: The parameter is 0 for left. When he looks that way already nothing is done; else
 * $7B10 and the slot's own byte are set and his picture is mirrored.
 * WAITS: no.
 * Entry: the high byte of A, always 0. Exit: that byte, or 0 once he was turned to the left;
 * the low byte says nothing.
 */
u16 BattleGfxScriptFaceWay(u16 a)
{
    u16 slot = rd16(animation_slot);
    u8 high = HI(a);
    u16 member;
    u8 way;
    u8 looks;

    wr16(anim_script_at, (u16)(rd16(anim_script_at) + 1));
    member = W(high, rd8(slot_owner + slot));
    way = script_byte(0);
    looks = rd8(member_facing_right + member);
    if ((way != 0) == (looks != 0)) {
        return W(high, looks);
    }
    if (way == 0) {
        high = 0;
    }
    looks = way != 0;
    wr8(member_facing_right + member, looks);
    wr8(slot_facing + slot, looks);
    BattleGfxMirrorMember(W(high, rd8(slot_owner + slot)));
    return W(high, looks);
}

/*
 * @routine C2:C3D5 BattleGfxMirrorMember
 * WHAT IT DOES: Mirrors a party member's figure.
 * HOW: Turns bit 6 of his flips at $61BE round.
 * WAITS: no.
 * Entry: a, the member, high byte 0. Exit: nothing.
 */
void BattleGfxMirrorMember(u16 a)
{
    u16 member = W(HI(a), LO(a) << 5);

    wr8(member_flips + member, rd8(member_flips + member) ^ 0x40);
}
