/* What a battler's new statuses do to him and to those he is tied to: death, zombies, Control, charm. */
#include "ff6.h"

enum {
    NOBODY = 0xFF,
    LAST_BATTLER = 0x12,    /* battlers are numbered by twos: 0 to 6 the members, 8 to $12 monsters */
    FIRST_MONSTER = 8,
    /* statuses at $3EE4 */
    ZOMBIE = 0x02,
    PETRIFIED = 0x40,
    DEAD = 0x80
};

/*
 * @routine C2:069B BattleAfflictionsSettle
 * WHAT IT DOES: Goes through all ten battlers after an action and settles what their statuses mean:
 * who no longer controls whom, whose hit points are gone, who has fallen, who comes back by Life 3.
 * HOW: Only battlers in the battle (flag 1 of $3AA0) and not among those still to come ($2F4E). The
 * dead and zombies have 0 hit points. The dead, petrified and zombies are entered at $3A3A and lose
 * their ties. A dead member who is number $0E sets $3A6E to 6. Those who died in the air, and
 * zombies, are not dead after all. The dead with flag 4 of $3EF9 are brought back. Then the ties of
 * Control that were marked are cut, and the party's values are copied for the display.
 * WAITS: no.
 * Entry: nothing. Exit: Y as the copying leaves it.
 */
u8 BattleAfflictionsSettle(void)
{
    for (int i = LAST_BATTLER; i >= 0; i -= 2) {
        u8 who = (u8)i;
        u16 bits;
        u8 value;

        if (!(rd8(fighter_marks + who) & 0x01)) {
            continue;
        }
        bits = rd16(battler_bit + who);
        if (bits & rd16(battlers_coming)) {
            continue;
        }
        BattleControlMarkBroken(who);
        if (rd8(fighter_states_1 + who) & (DEAD | ZOMBIE)) {
            wr8(fighter_hp + who, 0);
            wr8(fighter_hp + 1 + who, 0);
        }
        if (rd8(fighter_states_1 + who) & (DEAD | PETRIFIED | ZOMBIE)) {
            value = rd8(battler_bit + 1 + who);
            set8(monsters_fallen, value);
            (void)BattleTiesEnd(value, who, who);
        }
        if (!(rd8(fighter_states_1 + who) & DEAD)) {
            continue;
        }
        if (who < FIRST_MONSTER && rd8(battler_character + who) == 0x0E) {
            wr8(battle_end_way, 6);
        }
        BattleDeathInTheAir(who);
        if (rd8(fighter_states_1 + who) & ZOMBIE) {
            BattleDeathTakeBack(who);
        }
        if (!(rd8(fighter_states_1 + who) & DEAD)) {
            continue;
        }
        value = rd8(fighter_states_2 + 1 + who);
        if (value & 0x04) {
            BattleLifeThreeRaise(value, who);
        }
    }
    for (int i = LAST_BATTLER; i >= 0; i -= 2) {
        BattleControlCutMarked((u8)i);
    }
    return BattlePanelVitals();
}

/*
 * @routine C2:0710 BattleDeathInTheAir
 * WHAT IT DOES: A battler who falls while he is up from a Jump is not dead yet.
 * HOW: If either of his bits is in the set at $3F2C, the death is taken back and flag 4 of $3205 goes.
 * WAITS: no.
 * Entry: X the battler. Exit: nothing.
 */
void BattleDeathInTheAir(u8 x)
{
    u16 bits = rd16(battler_bit + x);

    if (bits & rd16(battlers_off_ground)) {
        BattleDeathTakeBack(x);
        clear8(battler_turn_bits + x, 0x04);
    }
}

/*
 * @routine C2:0728 BattleDeathTakeBack
 * WHAT IT DOES: Takes the dead status off a battler before it has had any effect.
 * HOW: Bit 7 of $3EE4, and flag $40 of $3204, which asks for what follows a death.
 * WAITS: no.
 * Entry: X the battler. Exit: nothing.
 */
void BattleDeathTakeBack(u8 x)
{
    clear8(fighter_states_1 + x, DEAD);
    clear8(battler_requests + x, 0x40);
}

/*
 * @routine C2:0739 BattleControlCutMarked
 * WHAT IT DOES: Ends Control between a battler and the one who controls him, or the one he controls,
 * where it was marked to end.
 * HOW: The two ties are at $32B9 and $32B8; bit 7 on one that is not $FF is the mark. The test is
 * made on the difference to $FF, so $7F would count as marked too; no slot has that number.
 * WAITS: no.
 * Entry: X the battler. Exit: nothing.
 */
void BattleControlCutMarked(u8 x)
{
    u8 master = rd8(controlled_by + x);
    u8 slave;

    if (master != NOBODY && ((u8)(master - NOBODY) & 0x80)) {
        BattleControlEnd(x, master & 0x7F);
    }
    slave = rd8(control_whom + x);
    if (slave != NOBODY && ((u8)(slave - NOBODY) & 0x80)) {
        BattleControlEnd(slave & 0x7F, x);
    }
}

/*
 * @routine C2:075B BattleControlEnd
 * WHAT IT DOES: Ends the Control of one battler over another; both start their gauges again.
 * HOW: The master loses flag $10 of $3EF9 (and in the US version flag 1 of $3E4D, which that version
 * keeps besides), both ties become $FF, and the controlled one leaves the set at $2F54.
 * WAITS: no.
 * Entry: X the one controlled, Y his master. Exit: nothing.
 */
void BattleControlEnd(u8 x, u8 y)
{
    u8 bit;

#if !JP
    clear8(battler_lasting_marks + y, 0x01);
#endif
    clear8(fighter_states_2 + 1 + y, 0x10);
    wr8(controlled_by + x, NOBODY);
    wr8(control_whom + y, NOBODY);
    bit = rd8(battler_bit + 1 + x);
    clear8(battlers_turned_round + 1, bit);
    BattleGaugeAskRestart(x);
    BattleGaugeAskRestart(y);
}

/*
 * @routine C2:0783 BattleGaugeAskRestart
 * WHAT IT DOES: Has a battler's gauge emptied and started again at the next settling.
 * HOW: Flag $40 of $3AA1 and of $3204 on, flag $80 of $3AA0 off.
 * WAITS: no.
 * Entry: X the battler. Exit: nothing.
 */
void BattleGaugeAskRestart(u8 x)
{
    BattleTurnFlagSet(0x40, x);
    set8(battler_requests + x, 0x40);
    BattleFlagsKeep(0x7F, x);
}

/*
 * @routine C2:0792 BattleFlagsKeep
 * WHAT IT DOES: Clears flags of a battler's first flag byte, $3AA0.
 * HOW: Keeps the ones in the mask. With A 16 bits wide its high byte does the same to the second flag
 * byte, $3AA1.
 * WAITS: no.
 * Entry: A the flags to keep, X the battler. Exit: nothing.
 */
void BattleFlagsKeep(u8 a, u8 x)
{
    wr8(fighter_marks + x, a & rd8(fighter_marks + x));
}

void BattleFlagsKeep_a16(u16 a, u8 x)
{
    wr16(fighter_marks + x, a & rd16(fighter_marks + x));
}

/*
 * @routine C2:0799 BattleLifeThreeRaise
 * WHAT IT DOES: Brings back a dead battler who had Life 3.
 * HOW: Spends flag 4 of $3EF9, takes him off the monsters still standing at $2F2F, and queues attack
 * $30 with command $26 at once.
 * WAITS: no.
 * Entry: A the byte at $3EF9, X the battler. Exit: nothing.
 */
void BattleLifeThreeRaise(u8 a, u8 x)
{
    u8 bit;

    wr8(fighter_states_2 + 1 + x, a & 0xFB);
    bit = rd8(battler_bit + 1 + x);
    clear8(enemies_left, bit);
    wr8(act_targets, 0x30);
    (void)BattleActNow(0x26, x);
}

/* Sets bit 7 of a tie by shifting it out and a 1 back in: two writes, as the original does. */
static void mark_tie(u32 tie)
{
    wr8(tie, (u8)(rd8(tie) << 1));
    wr8(tie, rd8(tie) >> 1 | 0x80);
}

/*
 * @routine C2:07AD BattleControlMarkBroken
 * WHAT IT DOES: Marks a battler's ties of Control to be ended when he can no longer hold or be held.
 * HOW: The statuses are dead, petrified, zombie, asleep, confused, berserk ($B0C2 of $3EE4), and
 * stopped, dancing, frozen, in a rage ($0311 of $3EF8). Bit 7 of both ties is the mark; one
 * that is $FF stays $FF.
 * WAITS: no.
 * Entry: X the battler. Exit: nothing.
 */
void BattleControlMarkBroken(u8 x)
{
    if (!BattleStatusNoneOf(x, 0x0311, 0xB0C2)) {
        mark_tie(control_whom + x);
        mark_tie(controlled_by + x);
    }
}

/*
 * @routine C2:07C8 BattleTiesEnd
 * WHAT IT DOES: Ends whatever ties a battler has to others, and his Quick, when he falls or leaves.
 * HOW: If he is the one at $33F9, whom the monster at $33F8 has gone into, that monster comes out:
 * command $24 twice, with 4 at $B8 and battler 0, then with 2 and battler 8, and both places become
 * $FF. Then two kinds of ties are cut in both directions: $336C and $336D (who takes blows for
 * whom, by a love token) and $3394 and $3395 (whom he charmed, who charmed him). If he is the one
 * with Quick, $3404 and $3402 become $FF.
 * WAITS: no.
 * Entry: X the battler, A and Y carried through. Exit: A's high byte, and Y the last battler named
 * to a cut.
 */
struct r_a16_y8 BattleTiesEnd(u16 a, u8 x, u8 y)
{
    u8 other;

    if (x == rd8(member_entered)) {
        other = rd8(monster_gone_inside);
        wr8(act_targets + 1, rd8(battler_bit + 1 + other));
        wr8(act_targets, 0x04);
        (void)BattleActNow(0x24, 0);
        wr8(act_targets, 0x02);
        a = BattleActNow(0x24, 8);
        wr8(monster_gone_inside, NOBODY);
        wr8(member_entered, NOBODY);
    }
    other = rd8(protected_by + x);
    if (!(other & 0x80)) {
        y = other;
        BattleTokenTieCut(x, other);
    }
    other = rd8(protected_one + x);
    if (!(other & 0x80)) {
        y = x;
        BattleTokenTieCut(other, x);
    }
    other = rd8(charmed_one + x);
    if (!(other & 0x80)) {
        y = other;
        BattleCharmTieCut(x, other);
    }
    other = rd8(charmed_by + x);
    if (!(other & 0x80)) {
        y = x;
        BattleCharmTieCut(other, x);
    }
    if (x == rd8(quick_battler)) {
        wr8(quick_battler, NOBODY);
        wr8(quick_turns, 0xFF);
    }
    return (struct r_a16_y8){ a, y };
}

/*
 * @routine C2:082D BattleTokenTieCut
 * WHAT IT DOES: Cuts one tie between a battler and the one who takes blows for him.
 * HOW: $FF for both.
 * WAITS: no.
 * Entry: X the one guarded, Y the guard. Exit: nothing.
 */
void BattleTokenTieCut(u8 x, u8 y)
{
    wr8(protected_by + x, NOBODY);
    wr8(protected_one + y, NOBODY);
}

/*
 * @routine C2:0836 BattleCharmTieCut
 * WHAT IT DOES: Cuts one tie of charm.
 * HOW: $FF for both.
 * WAITS: no.
 * Entry: X the one who charmed, Y the one charmed. Exit: nothing.
 */
void BattleCharmTieCut(u8 x, u8 y)
{
    wr8(charmed_one + x, NOBODY);
    wr8(charmed_by + y, NOBODY);
}
