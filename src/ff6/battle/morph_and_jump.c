/* Morph, its supply and its end, and the battler who jumps up out of reach. */
#include "ff6.h"

enum {
    NOBODY = 0xFF,
    FIRST_MONSTER = 8,
    CMD_MORPH = 3,
    CMD_REVERT = 4,
    ROW = 3                 /* bytes of one command in a member's menu */
};

/*
 * @routine C2:0AA8 BattleMorphChange
 * WHAT IT DOES: Follows a Morph, or its end: the menu's Morph becomes Revert or the other way
 * round, and the time that Morph lasts begins or ends.
 * HOW: Flag 8 of $3EF9 says which. An empty gauge, unless flag 1 of $B1 is set, first sets flags
 * $88 of $3AA0. At the end the supply is paid, nobody is marked as morphed and the commands are
 * looked over again. At the beginning, if nobody else is morphed and flag 4 of $3EBB is clear, the
 * time at $3F30 starts at $FFFF and goes down each step by $FFFF / supply / 8 + 1, at most $800;
 * with flag 2 of $3EBB by half as much.
 * WAITS: no.
 * Entry: X the battler. Exit: Y: 0, or as looking over the commands leaves it.
 */
u8 BattleMorphChange(u8 x)
{
    u8 y = 0;                       /* the count of the menu's rows, run out */
    u16 step;
    u8 place, value;
    bool over;

    if (!(rd8(battle_marks) & 0x01) && rd8(fighter_gauge + x) == 0) {
        (void)BattleClockSetFlags(0x88, x);
    }

    over = !(rd8(fighter_states_2 + 1 + x) & 0x08);
    wr8(battle_scratch_1, over ? CMD_REVERT : CMD_MORPH);
    place = LO(BattleMultiplyBytes(W(x, 6)));
    for (int row = 0; row < 4; row++) {
        value = rd8(member_commands + place);
        if (value == rd8(battle_scratch_1)) {
            wr8(member_commands + place, value ^ CMD_MORPH ^ CMD_REVERT);
        }
        place += ROW;
    }

    if (over) {
        BattleMorphSupplyPay();
        wr8(morphed_battler, NOBODY);
        wr8(member_morph_left + x, 0);
        if (x < FIRST_MONSTER) {
            y = BattleMenuCommandsJudge(x);
        }
        wr16(battle_morph_time, 0);
        return y;
    }

    if (!(rd8(morphed_battler) & 0x80)) {
        return y;
    }
    value = rd8(script_variables + 11);
    if (value & 0x04) {
        return y;
    }
    wr8(morphed_battler, x);
    wr16(battle_morph_time, 0xFFFF);
    step = BattleDivide(0xFFFF, rd8(morph_time)).a;
    if (value & 0x02) {
        step >>= 1;
    }
    step >>= 3;
    if (step >= 0x0800) {
        step = 0x07FF;
    }
    step++;
    wr16(morph_time_step, step);
    return y;
}

/*
 * @routine C2:0B36 BattleMorphSupplyPay
 * WHAT IT DOES: Takes the supply of Morph that was used up out of the store.
 * HOW: The store becomes its product with what is left of the time (its high byte), over 256. Nothing
 * when nobody is morphed.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleMorphSupplyPay(void)
{
    u8 supply, left;

    if (rd8(morphed_battler) & 0x80) {
        return;
    }
    supply = rd8(morph_time);
    left = rd8(battle_morph_time + 1);
    wr8(morph_time, HI(BattleMultiplyBytes(W(supply, left))));
}

/*
 * @routine C2:0B4A BattleJumpUp
 * WHAT IT DOES: A battler jumps: he is out of reach, and comes down after a wait.
 * HOW: Both his bits go into the set at $3F2C. In $3AA0 flag 8 goes on and $64 off. His number is
 * struck out of the list of turns at $3820 (the place where it ends is looked at at least once),
 * flag $80 of $3205 goes, and the wait is $E0.
 * WAITS: no.
 * Entry: X the battler. Exit: Y the list's end.
 */
u8 BattleJumpUp(u8 x)
{
    u16 bits = rd16(battler_bit + x);
    u8 flags, place;

    set16(battlers_off_ground, bits);
    flags = rd8(fighter_marks + x);
    wr8(fighter_marks + x, (flags & 0x9B) | 0x08);
    place = rd8(turn_list_first);
    do {
        if (x == rd8(turn_list + place)) {
            wr8(turn_list + place, NOBODY);
        }
        place++;
    } while (place < rd8(turn_list_end));
    clear8(battler_turn_bits + x, 0x80);
    wr8(turn_wait + x, 0);
    wr8(act_wait + x, 0xE0);
    return place;
}
