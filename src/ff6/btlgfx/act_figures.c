/* Who acts on whom, and the figures that change places while somebody steps in the way. */
#include "ff6.h"

enum {
    MEMBERS = 4,
    ENEMIES = 6,
    MEMBER_RECORD = 0x20,
    ENEMY_FIGURE = 0x80       /* figure numbers: 0 to 3 members, $84 to $89 enemies */
};

static u8 act_byte(u16 i)
{
    return rd8(AT(0x7E, rd16(display_action_pointer)) + i);
}

static void copy_word(u32 to, u32 from)
{
    wr16(to, rd16(from));
}

/*
 * @routine C1:BC86 BattleGfxWhoActs
 * WHAT IT DOES: Puts the number of the figure that acts at $10: 0 to 3 for a member, $84
 * on for an enemy.
 * HOW: From the act at $2C6E, the first one of the turn: its second byte with bit 7 of
 * its first. If $62D0 is not 0 the figure comes from the bits in bytes 14 and 15 of the
 * present act record.
 * WAITS: no.
 * Entry: the high byte of A, always 0. Exit: the figure.
 */
u16 BattleGfxWhoActs(u16 a)
{
    enum { FIRST_ACT = 0x2C6E };
    u8 other = rd8(one_striker);
    u8 side;
    u8 figure;

    if (other != 0) {
        a = BattleGfxFindBlowsActor(W(HI(a), other));
    } else {
        wr16(display_scratch_1, FIRST_ACT);
        side = rd8(AT(0x7E, rd16(display_scratch_1))) & ENEMY_FIGURE;
        figure = rd8(AT(0x7E, rd16(display_scratch_1)) + 1);
        a = W(HI(a), side | figure);
    }
    wr8(display_scratch_1, LO(a));
    wr8(display_scratch_1 + 1, 0);
    return a;
}

/*
 * @routine C1:BCA3 BattleGfxWhoIsAimedAt
 * WHAT IT DOES: Puts the number of the first figure aimed at at $12: 0 to 3 for a member,
 * $84 on for an enemy.
 * HOW: The lowest bit of the enemies aimed at, $613E, or of the members, $613D, if no
 * enemy is.
 * WAITS: no.
 * Entry: the high byte of A, always 0. Exit: the figure.
 */
u16 BattleGfxWhoIsAimedAt(u16 a)
{
    u8 enemies = rd8(aimed_enemies);

    if (enemies != 0) {
        a = BattleGfxNumberOfBit(W(HI(a), enemies));
        a = W(HI(a), (u8)(LO(a) + MEMBERS) | ENEMY_FIGURE);
    } else {
        a = BattleGfxNumberOfBit(W(HI(a), rd8(aimed_members)));
    }
    wr8(display_scratch_2, LO(a));
    return a;
}

/*
 * @routine C1:BCBC BattleGfxKeepPlaces
 * WHAT IT DOES: Puts aside where every figure stands, before somebody steps in the way.
 * HOW: Across and down of the four members, then of the six enemies, in pairs from $813B;
 * then the table of the enemies' middles, feet and the members' at $800F, 60 bytes, to
 * $816B.
 * WAITS: no.
 * Entry: nothing. Exit: 0.
 */
u16 BattleGfxKeepPlaces(void)
{
    u16 pair = 0;
    u16 i;

    for (i = 0; i != MEMBERS * MEMBER_RECORD; i += MEMBER_RECORD) {
        copy_word(figure_corners_kept + pair, member_x + i);
        copy_word(figure_corners_kept + 2 + pair, member_y + i);
        pair += 4;
    }
    for (i = 0; i != ENEMIES * 2; i += 2) {
        copy_word(figure_corners_kept + pair, enemy_left_x + i);
        copy_word(figure_corners_kept + 2 + pair, enemy_top_y + i);
        pair += 4;
    }
    for (i = 0; i != 0x3C; i += 2) {
        copy_word(figure_middles_kept + i, enemy_middle_x + i);
    }
    return 0;
}

/*
 * @routine C1:BD08 BattleGfxPutPlacesBack
 * WHAT IT DOES: Puts every figure back where it stood before somebody stepped in the way.
 * HOW: The copies of BattleGfxKeepPlaces the other way round, then the list of the
 * figures from back to front is made again.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxPutPlacesBack(void)
{
    u16 pair = 0;
    u16 i;

    for (i = 0; i != MEMBERS * MEMBER_RECORD; i += MEMBER_RECORD) {
        copy_word(member_x + i, figure_corners_kept + pair);
        copy_word(member_y + i, figure_corners_kept + 2 + pair);
        pair += 4;
    }
    for (i = 0; i != ENEMIES * 2; i += 2) {
        copy_word(enemy_left_x + i, figure_corners_kept + pair);
        copy_word(enemy_top_y + i, figure_corners_kept + 2 + pair);
        pair += 4;
    }
    for (i = 0; i != 0x3C; i += 2) {
        copy_word(enemy_middle_x + i, figure_middles_kept + i);
    }
    (void)BattleGfxOrderByDepth(0);
}

/* Takes the next pair of steps from C1:BE9E to $10 and $12 and moves $22 on. */
static void take_steps(void)
{
    u16 pair = rd8(display_scratch_10);

    copy_word(display_scratch_1, protector_steps + pair);
    copy_word(display_scratch_2, protector_steps + 2 + pair);
    wr16(display_scratch_10, (u16)(rd16(display_scratch_10) + 4));
}

/* Writes the place at `base`, moved by the step at `step`, to `to`. */
static void put_stepped(u32 to, u32 base, u32 step)
{
    u16 place = rd16(base);
    u16 by = rd16(step);

    wr16(to, (u16)(place + by));
}

/* Shifts the lowest bit out of the bits at $18. */
static bool next_bit(void)
{
    u8 bits = rd8(display_scratch_5);

    wr8(display_scratch_5, bits >> 1);
    return (bits & 1) != 0;
}

/*
 * @routine C1:BD57 BattleGfxStepInTheWay
 * WHAT IT DOES: Moves the figures that protect another one to places right by it, so that
 * the strike meets them.
 * HOW: Byte 8 of the act record is the protected figure, bytes 6 and 7 the bits of the
 * members and the enemies that step in. The protected one's places go to $14 to $16 (its
 * corner) and $24 to $28 (middle, across and down, and feet). Each that steps in gets
 * them, moved by the next pair of steps from C1:BE9E: from the start of the list or from
 * its fourth pair, by the way the protected one looks. Members and enemies both begin at
 * the first pair. An enemy's corner across is taken from its middle, and its corner down
 * from its feet.
 * WAITS: no.
 * Entry: the high byte of A, always 0. Exit: 6.
 */
u16 BattleGfxStepInTheWay(u16 a)
{
    enum { OTHER_WAY = 0x0C };
    u8 kept = act_byte(8);
    u16 start;
    u16 record;
    u16 two;
    u16 figure;
    u8 looks;
    u8 other;
    u8 slot;

    if (kept < MEMBERS) {
        figure = W(HI(a), kept);
        two = W(HI(a), kept * 2);
        record = W(HI(a), kept * MEMBER_RECORD);
        copy_word(display_scratch_3, member_x + record);
        copy_word(display_scratch_4, member_y + record);
        copy_word(display_scratch_11, member_middle_x + two);
        copy_word(display_scratch_12, member_middle_y + two);
        copy_word(display_scratch_13, member_feet_y + two);
        start = rd8(member_facing_right + figure) == 0 ? 0 : OTHER_WAY;
    } else {
        two = W(HI(a), (u8)(((kept & 0x7F) - MEMBERS) * 2));
        copy_word(display_scratch_3, enemy_middle_x + two);
        copy_word(display_scratch_4, enemy_feet_y + two);
        copy_word(display_scratch_11, enemy_middle_x + two);
        copy_word(display_scratch_12, enemy_middle_y + two);
        copy_word(display_scratch_13, enemy_feet_y + two);
        looks = rd8(enemy_facing + two);
        other = rd8(enemy_mirror_now + two);
        start = ((looks ^ other) & 1) != 0 ? 0 : OTHER_WAY;
    }

    wr16(display_scratch_10, start);
    wr8(display_scratch_5, act_byte(6));
    wr8(display_scratch_6, 0);
    for (slot = 0; slot != MEMBERS; slot++) {
        if (next_bit()) {
            take_steps();
            record = slot * MEMBER_RECORD;
            two = slot * 2;
            put_stepped(member_x + record, display_scratch_3, display_scratch_1);
            put_stepped(member_y + record, display_scratch_4, display_scratch_2);
            put_stepped(member_middle_x + two, display_scratch_11, display_scratch_1);
            put_stepped(member_middle_y + two, display_scratch_12, display_scratch_2);
            put_stepped(member_feet_y + two, display_scratch_13, display_scratch_2);
        }
        (void)inc8(display_scratch_6);
    }

    wr16(display_scratch_10, start);
    wr8(display_scratch_5, act_byte(7));
    wr8(display_scratch_6, 0);
    for (slot = 0; slot != ENEMIES; slot++) {
        if (next_bit()) {
            take_steps();
            two = slot * 2;
            put_stepped(enemy_left_x + two, display_scratch_3, display_scratch_1);
            put_stepped(enemy_top_y + two, display_scratch_4, display_scratch_2);
            put_stepped(enemy_middle_x + two, display_scratch_11, display_scratch_1);
            put_stepped(enemy_middle_y + two, display_scratch_12, display_scratch_2);
            put_stepped(enemy_feet_y + two, display_scratch_13, display_scratch_2);
        }
        (void)inc8(display_scratch_6);
    }
    return ENEMIES;
}
