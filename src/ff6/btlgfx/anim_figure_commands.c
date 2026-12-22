/*
 * Animation script commands that ask about the figures of a blow, move them, or turn them.
 * $5B points into the script, $7AF6 is the slot whose script it is, times 16.
 */
#include "ff6.h"

enum {
    MEMBER_BYTES = 0x20,       /* a member's record at $61xx or $2Exx */
    MEMBERS_END = 4 * MEMBER_BYTES
};

/* Adds the script's byte, with a's high byte above it, to the place in the script. */
static void skip_ahead(u16 a, u32 byte_at)
{
    u16 at;

    wr16(display_scratch_10, W(HI(a), rd8(byte_at)));
    at = rd16(anim_script_at);
    wr16(anim_script_at, at + rd16(display_scratch_10));
}

/*
 * @routine C2:AFF8 BattleGfxSkipIfAsDrawn
 * WHAT IT DOES: Script command: goes over a stretch of the script unless the slot's pictures
 * are flagged.
 * HOW: The flag is the top bit of the slot's byte at $6F88. The operand is the number of
 * bytes to go over.
 * WAITS: no.
 * Entry: the high byte of A, always 0. Exit: that byte with the flags below it if nothing is
 * skipped, else 0.
 */
u16 BattleGfxSkipIfAsDrawn(u16 a)
{
    u8 flags;

    inc16(anim_script_at);
    flags = rd8(slot_hand + rd16(animation_slot));
    if ((flags & 0x80) != 0) {
        return W(HI(a), flags);
    }
    skip_ahead(a, rd24(anim_script_at));
    return 0;
}

/*
 * @routine C2:B017 BattleGfxSkipUnlessHome
 * WHAT IT DOES: Script command: goes over a stretch of the script unless the one who is
 * struck is a party member in his place.
 * HOW: An enemy is always skipped for, a member if his byte at $61AE is not 0. The operand is
 * the number of bytes to go over.
 * WAITS: no.
 * Entry: the high byte of A, always 0. Exit: that byte with 0 below it, or 0.
 */
u16 BattleGfxSkipUnlessHome(u16 a)
{
    u8 struck = rd8(slot_target + rd16(animation_slot));
    u16 result = 0;

    if ((struck & 0x80) != 0 || rd8(member_stepped_out + W(HI(a), struck)) != 0) {
        skip_ahead(a, rd24(anim_script_at) + 1);
    } else {
        result = W(HI(a), 0);
    }
    inc16(anim_script_at);
    return result;
}

/*
 * @routine C2:B03E BattleGfxSkipIfEC10
 * WHAT IT DOES: Script command: goes over a stretch of the script if $EC10 is not 0.
 * HOW: The operand is the number of bytes to go over. The slot is read and not used.
 * WAITS: no.
 * Entry: the high byte of A, always 0. Exit: that byte with 0 below it, or 0.
 */
u16 BattleGfxSkipIfEC10(u16 a)
{
    inc16(anim_script_at);
    (void)rd16(animation_slot);
    if (rd8(jump_blows_to_come) == 0) {
        return W(HI(a), 0);
    }
    skip_ahead(a, rd24(anim_script_at));
    return 0;
}

/*
 * @routine C2:AF61 BattleGfxMoveEnemyAway
 * WHAT IT DOES: Script command: moves the enemy that is struck 256 lines up, off the screen,
 * and keeps where it was.
 * HOW: Clears the six words at $8057 first and gives that enemy's -8. Its line goes to
 * $ECB4 and its number, times 2, to $ECB6. Nothing more is done for a party member.
 * WAITS: no.
 * Entry: nothing. Exit: the member's number, or 0.
 */
u16 BattleGfxMoveEnemyAway(void)
{
    u8 struck;
    u16 enemy, line;

    for (u16 i = 0; i != 0x000C; i++) {
        wr8(enemy_foot_offset + i, 0);
    }
    struck = rd8(slot_target + rd16(animation_slot));
    if ((struck & 0x80) == 0) {
        return struck;
    }
    enemy = LO(((struck & 0x0F) - 4) * 2);
    wr16(enemy_foot_offset + enemy, 0xFFF8);
    line = rd16(enemy_top_y + enemy);
    wr16(moved_enemy_y, line);
    wr16(enemy_top_y + enemy, line - 0x0100);
    wr16(moved_enemy, enemy);
    return 0;
}

/*
 * @routine C2:B281 BattleGfxSwapEnds
 * WHAT IT DOES: Script command: makes the one who strikes and the one who is struck change
 * parts, with their places.
 * HOW: Exchanges the slot's bytes $6A38 and $6A39, and the pair of words at $6F7E with the
 * pair at $6F82.
 * WAITS: no.
 * Entry: nothing. Exit: 0.
 */
u16 BattleGfxSwapEnds(void)
{
    u16 slot = rd16(animation_slot);
    u8 striker = rd8(slot_owner + slot);
    u16 start_x, start_y;

    wr8(slot_owner + slot, rd8(slot_target + slot));
    wr8(slot_target + slot, striker);
    start_x = rd16(slot_start_x + slot);
    start_y = rd16(slot_start_y + slot);
    wr16(slot_start_x + slot, rd16(slot_end_x + slot));
    wr16(slot_start_y + slot, rd16(slot_end_y + slot));
    wr16(slot_end_y + slot, start_y);
    wr16(slot_end_x + slot, start_x);
    return 0;
}

/*
 * @routine C2:B2B4 BattleGfxTurnParty
 * WHAT IT DOES: Script command: turns every party member about.
 * HOW: Turns over the mirror bit at $61BE and the side at $7B10, and drops the pose asked for
 * at $61C0.
 * WAITS: no.
 * Entry: nothing. Exit: $80.
 */
u16 BattleGfxTurnParty(void)
{
    u16 member = 0;

    for (u16 i = 0; i != MEMBERS_END; i += MEMBER_BYTES) {
        wr8(member_asked_pose_row + i, 0);
        wr8(member_flips + i, rd8(member_flips + i) ^ 0x40);
        wr8(member_facing_right + member, rd8(member_facing_right + member) ^ 0x01);
        member++;
    }
    return MEMBERS_END;
}

/* Shifts all members and has those who are not barred by $2EBD take a row of poses. */
static void walk_party(u16 step, u8 poses)
{
    for (u16 i = 0; i != MEMBERS_END; i += MEMBER_BYTES) {
        wr16(member_ground_x + i, rd16(member_ground_x + i) + step);
        if ((rd8(member_roulette_barred + i) & 0xC0) == 0) {
            wr8(member_asked_pose_row + i, poses);
        }
    }
}

/*
 * @routine C2:B2D5 BattleGfxPartyStepsDown
 * WHAT IT DOES: Script command: takes 4 from the shift of every party member at $61C9.
 * HOW: Those without bits 6 and 7 at $2EBD are asked for pose row 4.
 * WAITS: no.
 * Entry: nothing. Exit: 0.
 */
u16 BattleGfxPartyStepsDown(void)
{
    walk_party((u16)-4, 4);
    return 0;
}

/*
 * @routine C2:B303 BattleGfxPartyStepsUp
 * WHAT IT DOES: Script command: adds 4 to the shift of every party member at $61C9.
 * HOW: Those without bits 6 and 7 at $2EBD are asked for pose row 3.
 * WAITS: no.
 * Entry: nothing. Exit: 0.
 */
u16 BattleGfxPartyStepsUp(void)
{
    walk_party(4, 3);
    return 0;
}

/* The struck member's index into the kept places, below a's high byte. */
static u16 kept_place(u16 a)
{
    u8 struck = rd8(slot_target + rd16(animation_slot));

    return W(HI(a), struck << 1);
}

/*
 * @routine C2:B331 BattleGfxCarryMember
 * WHAT IT DOES: Script command: puts the member who is struck where the slot's flight starts,
 * 48 lines higher, and keeps his place.
 * HOW: His place goes to $6256 and $625E, one word for each member.
 * WAITS: no.
 * Entry: the high byte of A, always 0, goes into the index. Exit: 0.
 */
u16 BattleGfxCarryMember(u16 a)
{
    u16 member = BattleGfxSlotTargetMember(a);
    u16 kept = kept_place(a);
    u16 slot;

    wr16(carried_member_x + kept, rd16(member_x + member));
    wr16(carried_member_y + kept, rd16(member_y + member));
    slot = rd16(animation_slot);
    wr16(member_x + member, rd16(slot_start_x + slot));
    wr16(member_y + member, rd16(slot_start_y + slot) - 0x0030);
    return 0;
}

/*
 * @routine C2:B361 BattleGfxPutMemberDown
 * WHAT IT DOES: Script command: puts the member of C2:B331 back in his place.
 * HOW: Takes the kept place and clears the four shifts that are added to it.
 * WAITS: no.
 * Entry: the high byte of A, always 0, goes into the index. Exit: 0.
 */
u16 BattleGfxPutMemberDown(u16 a)
{
    u16 member = BattleGfxSlotTargetMember(a);
    u16 kept = kept_place(a);

    wr16(member_x + member, rd16(carried_member_x + kept));
    wr16(member_leap_x + member, 0);
    wr16(member_shift_x_b + member, 0);
    wr16(member_y + member, rd16(carried_member_y + kept));
    wr16(member_leap_y + member, 0);
    wr16(member_shift_y_b + member, 0);
    return 0;
}

/*
 * @routine C2:B38C BattleGfxBendLinesUpward
 * WHAT IT DOES: Script command: slants the first layer's lines, more and more for each line
 * up from where the slot's flight starts.
 * HOW: The operand, with its sign, is added to the slot's word at $74D9, the slant in 256ths
 * of a point per line. For 64 lines upward the slant is summed up at $12; its whole points go
 * over to $16, which is written as the line's scroll at $43F5. If the slot is mirrored
 * ($6F87) they are taken off instead of added. A start less than 64 lines from the top
 * makes the index wrap, and the store then lands in bank $7F.
 * WAITS: no.
 * Entry: nothing. Exit: 0.
 */
u16 BattleGfxBendLinesUpward(void)
{
    enum { LINES = 0x0040 };
    u16 slot = rd16(animation_slot);
    u8 more = rd8(rd24(anim_script_at) + 1);
    u16 slant, sum, whole, scroll, line;
    bool mirrored;

    wr8(display_scratch_1, more);
    wr8(display_scratch_1 + 1, (more & 0x80) != 0 ? 0xFF : 0);
    inc16(anim_script_at);
    slant = rd16(slot_distance_gone + slot);
    slant += rd16(display_scratch_1);
    wr16(slot_distance_gone + slot, slant);
    wr16(display_scratch_1, slant);
    wr16(display_scratch_2, 0);
    wr16(display_scratch_4, 0);
    wr16(display_scratch_5, LINES);
    mirrored = (rd16(slot_facing + slot) & 0x00FF) != 0;
    line = (u16)((rd16(slot_start_y + slot) & 0x00FF) << 2);
    do {
        sum = rd16(display_scratch_2);
        wr16(display_scratch_2, sum + rd16(display_scratch_1));
        whole = rd16(display_scratch_2 + 1) & 0x00FF;
        if (mirrored) {
            wr16(display_scratch_2 + 1, whole);
            scroll = rd16(display_scratch_4);
            scroll -= rd16(display_scratch_2 + 1);
        } else {
            scroll = whole + rd16(display_scratch_4);
        }
        wr16(display_scratch_4, scroll);
        wr16(display_scratch_2 + 1, 0);
        wr16(scroll_table_a + line, scroll);
        line -= 4;
    } while (dec16(display_scratch_5) != 0);
    return 0;
}

/* Half the height of the target and half that of the slot's picture, in points. */
static void half_heights(u16 a, u16 slot)
{
    wr16(display_scratch_1, (u16)(W(HI(a), rd8(slot_target_size + 1 + slot)) << 2));
    wr16(display_scratch_2, (u16)((rd16(slot_height + slot) & 0x00FF) << 3));
}

/*
 * @routine C2:B999 BattleGfxAlignTops
 * WHAT IT DOES: Script command: moves the slot so that its picture begins at the target's
 * upper edge.
 * HOW: Down by 8 times the slot's height at $6A30, up by 4 times the target's at $74D3.
 * WAITS: no.
 * Entry: the high byte of A, always 0. Exit: 0.
 */
u16 BattleGfxAlignTops(u16 a)
{
    u16 slot = rd16(animation_slot);
    u16 y;

    half_heights(a, slot);
    y = rd16(slot_y + slot);
    y += rd16(display_scratch_2);
    y -= rd16(display_scratch_1);
    wr16(slot_y + slot, y);
    return 0;
}

/*
 * @routine C2:B9C0 BattleGfxAlignBottoms
 * WHAT IT DOES: Script command: moves the slot so that its picture ends at the target's lower
 * edge.
 * HOW: Down by 4 times the target's height at $74D3, up by 8 times the slot's at $6A30.
 * WAITS: no.
 * Entry: the high byte of A, always 0. Exit: 0.
 */
u16 BattleGfxAlignBottoms(u16 a)
{
    u16 slot = rd16(animation_slot);
    u16 y;

    half_heights(a, slot);
    y = rd16(slot_y + slot);
    y += rd16(display_scratch_1);
    y -= rd16(display_scratch_2);
    wr16(slot_y + slot, y);
    return 0;
}
