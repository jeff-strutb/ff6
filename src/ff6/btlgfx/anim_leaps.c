/* Battle animations: battlers that leap to their target and back in a high arc. */
#include "ff6.h"

/*
 * A leap goes along the line at $74DA to $74DD of the slot. $74D9 has its length in steps
 * and $74D7 how many are left. Two script commands go with it: the first sets the line, the
 * second takes the steps of one frame and sends the script back until none are left.
 */
enum { FIRST_ENEMY = 4, QUARTER_TURN = 0x40, ARC_HEIGHT = 0x20 };

/* The byte `at` places after the script command at work. */
static u8 script_byte(u16 at)
{
    return rd8(rd24(anim_script_at) + at);
}

/* Sends the script back by its second parameter, for the next frame of the leap. */
static void loop_back(void)
{
    u16 distance = rd16(rd24(anim_script_at) + 1) & 0x00FF;

    wr16(display_scratch_10, distance);
    wr16(anim_script_at, rd16(anim_script_at) - distance);
}

/* Where an enemy stands in the enemies' tables of words. */
static u16 enemy_index(u8 high, u8 battler)
{
    return W(high, ((battler & 0x7F) - FIRST_ENEMY) << 1);
}

/* Sets the divider to work on $FFFF; the divisor starts it. */
static void load_dividend(void)
{
    wr8(WRDIVL, 0xFF);
    wr8(WRDIVH, 0xFF);
}

/* From the product at $26, a part of the way in 1/65536, works out how high the arc is
   there: half a turn of the sine, upward. It goes to $28, below 0. */
static void find_arc(u16 height)
{
    u8 angle;

    wr16(display_scratch_11, height);
    angle = rd8(display_scratch_12 + 1) >> 1;
    (void)BattleGfxSineTimes((u8)(angle + 0x80));
}

/* Takes this frame's steps off those left. Says whether the leap is over. */
static bool count_steps(u16 slot)
{
    u16 left = rd16(slot_distance_across + slot);

    left -= rd16(display_scratch_12);
    wr16(slot_distance_across + slot, left);
    return (left & 0x8000) != 0;
}

/*
 * @routine C1:DD55 BattleGfxAnimEnemyLeapsBack
 * WHAT IT DOES: Script command: takes the leaping enemy one frame back to where he stood.
 * HOW: C1:DDEC moves him; the arc's height is added to his upper edge here. Parameters: the
 * steps in a frame, and how far the script goes back. At the end he gets the place kept at
 * $64E8 and $64EA.
 * WAITS: no; the script comes round again in the next frame.
 * Entry: nothing. Exit: 0 and the slot.
 */
struct r_a16_x16 BattleGfxAnimEnemyLeapsBack(void)
{
    u16 enemy = BattleGfxAnimMoveLeapingEnemy(1);
    u16 slot = rd16(animation_slot);

    wr8(display_scratch_12, script_byte(0));
    wr8(display_scratch_12 + 1, 0);
    if (count_steps(slot)) {
        wr16(enemy_left_x + enemy, rd16(slot_wave_angle + slot));
        wr16(enemy_top_y + enemy, rd16(slot_leap_start_y + slot));
        wr16(anim_script_at, rd16(anim_script_at) + 1);
    } else {
        u16 top = rd16(display_scratch_3);

        top += rd16(display_scratch_13);
        wr16(enemy_top_y + enemy, top);
        loop_back();
    }
    return (struct r_a16_x16){ 0, rd16(animation_slot) };
}

/*
 * @routine C1:DDA0 BattleGfxAnimEnemyLeapsAhead
 * WHAT IT DOES: Script command: takes the leaping enemy one frame on toward his target.
 * HOW: As C1:DD55. At the end he stands without the arc, and the steps are counted anew for
 * the way back.
 * WAITS: no; the script comes round again in the next frame.
 * Entry: nothing. Exit: 0 and the slot.
 */
struct r_a16_x16 BattleGfxAnimEnemyLeapsAhead(void)
{
    u16 enemy = BattleGfxAnimMoveLeapingEnemy(0);
    u16 slot = rd16(animation_slot);

    wr8(display_scratch_12, script_byte(0));
    wr8(display_scratch_12 + 1, 0);
    if (count_steps(slot)) {
        wr16(enemy_top_y + enemy, rd16(display_scratch_3));
        wr16(slot_distance_across + slot, rd16(slot_distance_gone + slot) & 0x00FF);
        wr16(anim_script_at, rd16(anim_script_at) + 1);
    } else {
        u16 top = rd16(display_scratch_3);

        top += rd16(display_scratch_13);
        wr16(enemy_top_y + enemy, top);
        loop_back();
    }
    return (struct r_a16_x16){ 0, rd16(animation_slot) };
}

/*
 * @routine C1:DDEC BattleGfxAnimMoveLeapingEnemy
 * WHAT IT DOES: Moves a leaping enemy along his line and finds how high the arc is there.
 * HOW: $80AB and $80B7 have how far he is from where he stood; that and the place kept at
 * $64E8 and $64EA give his left and upper edge. The arc is half a turn of the sine over the
 * whole leap, 32 dots high: the steps left are multiplied by 65535 over all of them.
 * WAITS: no.
 * Entry: back: 1 to go back, 0 to go ahead, its high byte 0. Exit: the enemy's place in the
 * tables; $14, his upper edge without the arc; $28, the arc, below 0 for up.
 */
u16 BattleGfxAnimMoveLeapingEnemy(u16 back)
{
    u16 slot = rd16(animation_slot);
    u16 enemy = enemy_index(HI(back), rd8(slot_owner + slot));
    u16 away, top;

    wr16(anim_owner_record, enemy);
    wr16(display_scratch_12, W(HI(back), script_byte(0)));
    wr16(display_scratch_1, rd16(enemy_leap_across + enemy));
    wr16(display_scratch_2, rd16(enemy_leap_down + enemy));
    if (LO(back) != 0) {
        BattleGfxAnimLineBack(slot);
    } else {
        BattleGfxAnimLineAhead(slot);
    }

    slot = rd16(animation_slot);
    load_dividend();
    wr8(WRDIVB, rd8(slot_distance_gone + slot));
    enemy = rd16(anim_owner_record);
    away = rd16(display_scratch_1);
    wr16(enemy_leap_across + enemy, away);
    wr16(enemy_left_x + enemy, away + rd16(slot_wave_angle + slot));
    away = rd16(display_scratch_2);
    wr16(enemy_leap_down + enemy, away);
    top = away + rd16(slot_leap_start_y + slot);
    wr16(enemy_top_y + enemy, top);
    wr16(display_scratch_10, rd16(slot_distance_across + slot) & 0x00FF);
    wr16(display_scratch_11, rd16(RDDIVL));
    BattleGfxMultiplyWordByByteLow();
    find_arc(ARC_HEIGHT);
    wr16(display_scratch_3, top);
    return rd16(anim_owner_record);
}

/*
 * @routine C1:DE79 BattleGfxAnimEnemyOnArc
 * WHAT IT DOES: Puts the slot's enemy at a place on an arc that is given by an angle and a
 * distance. Nothing found calls it; C1:E92C is its fellow for party members.
 * HOW: The way at $74DB and the distance gone at $74D9 give the place, counted from where he
 * stood. The arc is half a turn of the sine over the length at $74DC, 32 dots high; a length
 * above 255 counts as 255.
 * WAITS: no.
 * Entry: acc: high byte 0. Exit: nothing.
 */
void BattleGfxAnimEnemyOnArc(u16 acc)
{
    u16 slot = rd16(animation_slot);
    u16 enemy = enemy_index(HI(acc), rd8(slot_owner + slot));
    u16 place;
    u8 way;

    wr16(anim_owner_record, enemy);
    wr8(display_scratch_11, rd8(slot_distance_gone + slot));
    wr8(display_scratch_11 + 1, rd8(slot_distance_gone + 1 + slot));
    way = rd8(slot_direction + slot);
    way += QUARTER_TURN;
    (void)BattleGfxSineTimes(way);
    slot = rd16(animation_slot);
    enemy = rd16(anim_owner_record);
    place = rd16(display_scratch_13);
    place += rd16(slot_wave_angle + slot);
    wr16(enemy_left_x + enemy, place);
    (void)BattleGfxSineTimes(rd8(slot_direction + slot));

    slot = rd16(animation_slot);
    load_dividend();
    if (rd8(slot_distance + 1 + slot) != 0) {
        wr8(WRDIVB, 0xFF);
    } else {
        wr8(WRDIVB, rd8(slot_distance + slot));
    }
    wr16(display_scratch_10, rd8(slot_distance_gone + slot));
    place = rd16(display_scratch_13);
    wr16(display_scratch_11, rd16(RDDIVL));
    BattleGfxMultiplyWordByByteLow();
    find_arc(ARC_HEIGHT);
    enemy = rd16(anim_owner_record);
    slot = rd16(animation_slot);
    place += rd16(display_scratch_13);
    place += rd16(slot_leap_start_y + slot);
    wr16(enemy_top_y + enemy, place);
}

/*
 * @routine C1:E0C9 BattleGfxAnimMoveLeapingMember
 * WHAT IT DOES: Moves a leaping party member along his line and puts him on the arc.
 * HOW: His shifts at $61C5 and $61C7 say how far he is from where he stood, and $61D2 how
 * high the arc is there. The slot's own picture goes with him by $74CE and $74D0, unless
 * $EBFA says that he moves alone. The arc is half a turn of the sine over the whole leap;
 * its height is the script's third parameter.
 * WAITS: no.
 * Entry: back: 1 to go back, 0 to go ahead, its high byte 0. Exit: 0.
 */
u16 BattleGfxAnimMoveLeapingMember(u16 back)
{
    struct r_x16_y16 at = BattleGfxAnimFindOwnerRecord(back);
    u16 slot, member, shift;

    wr16(display_scratch_12, W(HI(back), script_byte(0)));
    wr16(display_scratch_1, rd16(member_leap_x + at.y));
    wr16(display_scratch_2, rd16(member_leap_y + at.y));
    if (LO(back) != 0) {
        BattleGfxAnimLineBack(at.x);
    } else {
        BattleGfxAnimLineAhead(at.x);
    }

    slot = rd16(animation_slot);
    load_dividend();
    wr8(WRDIVB, rd8(slot_distance_gone + slot));
    member = rd16(anim_owner_record);
    if ((rd16(leap_moves_battler_only) & 0x00FF) != 0) {
        wr16(member_leap_x + member, rd16(display_scratch_1));
        wr16(member_leap_y + member, rd16(display_scratch_2));
    } else {
        shift = rd16(display_scratch_1);
        wr16(member_leap_x + member, shift);
        wr16(slot_offset_x + slot, shift);
        shift = rd16(display_scratch_2);
        wr16(member_leap_y + member, shift);
        wr16(slot_offset_y + slot, shift);
    }
    wr16(display_scratch_10, rd16(slot_distance_across + slot) & 0x00FF);
    wr16(display_scratch_11, rd16(RDDIVL));
    BattleGfxMultiplyWordByByteLow();
    find_arc(script_byte(2));

    member = rd16(anim_owner_record);
    slot = rd16(animation_slot);
    if ((rd16(leap_moves_battler_only) & 0x00FF) == 0) {
        shift = rd16(slot_offset_y + slot);
        shift += rd16(display_scratch_13);
        wr16(slot_offset_y + slot, shift);
    }
    wr16(member_shift_y_b + member, rd16(display_scratch_13));
    return 0;
}

/*
 * @routine C1:E170 BattleGfxAnimMemberLeapsAhead
 * WHAT IT DOES: Script command: takes the leaping party member one frame on toward his
 * target.
 * HOW: Parameters: the steps in a frame, how far the script goes back, and the arc's height.
 * At the end he stands without the arc, and the steps are counted anew for the way back.
 * WAITS: no; the script comes round again in the next frame.
 * Entry: nothing. Exit: 0 and the slot.
 */
struct r_a16_x16 BattleGfxAnimMemberLeapsAhead(void)
{
    struct r_x16_y16 at;
    u8 steps;

    (void)BattleGfxAnimMoveLeapingMember(0);
    steps = script_byte(0);
    wr8(display_scratch_12, steps);
    wr8(display_scratch_12 + 1, 0);
    at = BattleGfxAnimFindOwnerRecord(steps);
    if (count_steps(at.x)) {
        if ((rd16(leap_moves_battler_only) & 0x00FF) == 0) {
            wr16(slot_offset_y + at.x, rd16(member_leap_y + at.y));
        }
        wr16(slot_distance_across + at.x, rd16(slot_distance_gone + at.x) & 0x00FF);
        wr16(member_shift_y_b + at.y, 0);
        inc16(anim_script_at);
        inc16(anim_script_at);
    } else {
        loop_back();
    }
    return (struct r_a16_x16){ 0, rd16(animation_slot) };
}

/*
 * @routine C1:E1C6 BattleGfxAnimMemberLeapsBack
 * WHAT IT DOES: Script command: takes the leaping party member one frame back to where he
 * stood.
 * HOW: Parameters as for C1:E170. At the end all his shifts are cleared, and the slot's
 * shift down.
 * WAITS: no; the script comes round again in the next frame.
 * Entry: nothing. Exit: 0 and the slot.
 */
struct r_a16_x16 BattleGfxAnimMemberLeapsBack(void)
{
    struct r_x16_y16 at;
    u8 steps;

    (void)BattleGfxAnimMoveLeapingMember(1);
    steps = script_byte(0);
    wr8(display_scratch_12, steps);
    wr8(display_scratch_12 + 1, 0);
    at = BattleGfxAnimFindOwnerRecord(steps);
    if (count_steps(at.x)) {
        wr16(slot_offset_y + at.x, 0);
        wr16(member_shift_y_b + at.y, 0);
        wr16(member_leap_x + at.y, 0);
        wr16(member_leap_y + at.y, 0);
        inc16(anim_script_at);
        inc16(anim_script_at);
    } else {
        loop_back();
    }
    return (struct r_a16_x16){ 0, rd16(animation_slot) };
}

/*
 * @routine C1:E92C BattleGfxAnimMemberOnArc
 * WHAT IT DOES: Puts the slot's party member, and the slot's picture with him, at a place on
 * an arc that is given by an angle and a distance.
 * HOW: The way at $74DB and the distance gone at $74D9 give his shifts. The arc is half a
 * turn of the sine over the length at $74DC, 32 dots high, and goes to $61D2; a length above
 * 255 counts as 255.
 * WAITS: no.
 * Entry: the slot. Exit: 0, the slot and the member's record.
 */
struct r_a16_x16_y16 BattleGfxAnimMemberOnArc(u16 slot)
{
    struct r_x16_y16 at;
    u16 shift, member;
    u8 way;

    wr8(display_scratch_11, rd8(slot_distance_gone + slot));
    wr8(display_scratch_11 + 1, rd8(slot_distance_gone + 1 + slot));
    way = rd8(slot_direction + slot);
    way += QUARTER_TURN;
    at = BattleGfxAnimFindOwnerRecord(BattleGfxSineTimes(way));
    shift = rd16(display_scratch_13);
    wr16(member_leap_x + at.y, shift);
    wr16(slot_offset_x + at.x, shift);
    (void)BattleGfxSineTimes(rd8(slot_direction + at.x));

    slot = rd16(animation_slot);
    load_dividend();
    if (rd8(slot_distance + 1 + slot) != 0) {
        wr8(WRDIVB, 0xFF);
    } else {
        wr8(WRDIVB, rd8(slot_distance + slot));
    }
    member = rd16(anim_owner_record);
    wr16(display_scratch_10, rd8(slot_distance_gone + slot));
    shift = rd16(display_scratch_13);
    wr16(member_leap_y + member, shift);
    wr16(slot_offset_y + slot, shift);
    wr16(display_scratch_11, rd16(RDDIVL));
    BattleGfxMultiplyWordByByteLow();
    find_arc(ARC_HEIGHT);
    member = rd16(anim_owner_record);
    wr16(member_shift_y_b + member, rd16(display_scratch_13));
    return (struct r_a16_x16_y16){ 0, rd16(animation_slot), member };
}
