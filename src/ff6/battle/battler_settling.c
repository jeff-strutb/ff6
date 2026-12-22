/* After each action: every battler's asked-for changes to his gauge, speed, queue and menu are made. */
#include "ff6.h"

enum {
    NOBODY = 0xFF,
    LAST_BATTLER = 0x12,
    FIRST_MONSTER = 8
};

/* Shifts a set of requests left by one and gives the one that came out at the top. */
static bool next_request(u32 requests)
{
    u8 old = rd8(requests);
    wr8(requests, (u8)(old << 1));
    return (old & 0x80) != 0;
}

/*
 * What was asked for on one battler. The requests at $3204 are flag 1 a Jump
 * that begins; then from the top down $80 the spell list, $40 the queue emptied
 * and flag $80 of $3AA1 set, $20 the condemned's count, $10 that count ended,
 * 8 a member's commands looked over, 4 the gauge's speed, 2 a Morph or its end.
 * All are shifted out, so the byte is 0 afterwards.
 */
static u8 do_requests(u8 who, u8 y)
{
    u32 requests = battler_requests + who;
    u8 flags = rd8(requests);

    if (flags == 0) {
        return y;
    }
    if (flags & 0x01) {
        y = BattleJumpUp(who);
    }
    if (next_request(requests)) {
        BattleSpellListDim(who);
    }
    if (next_request(requests)) {
        y = BattleQueueEmpty(who);
        BattleTurnFlagSet(0x80, who);
    }
    if (next_request(requests)) {
        BattleCondemnedCountSet(who);
    }
    if (next_request(requests)) {
        BattleCondemnedCountClear(who);
    }
    if (next_request(requests) && who < FIRST_MONSTER) {
        y = BattleMenuCommandsJudge(who);
    }
    if (next_request(requests)) {
        y = BattleGaugeSpeedSet(who);
    }
    if (next_request(requests)) {
        y = BattleMorphChange(who);
    }
    (void)next_request(requests);
    return y;
}

/*
 * @routine C2:083F BattleSettleAll
 * WHAT IT DOES: Goes through all ten battlers and makes the changes that were asked for on each. Then,
 * asked for or not, it settles whether a member may open his menu, whether the gauge may run, and
 * whether the relics cast something now that he is near death.
 * HOW: From the last battler to the first; those not in the battle (flag 1 of $3AA0) are passed over.
 * Bit 7 of $32E0 is dropped. The dead and those with flag $40 of $3AA1 have their gauge emptied. The
 * requests come next. One whom flags $50 of $3AA0 hold up is no longer defending. Of A only the high
 * byte goes from step to step.
 * WAITS: as the display's requests do.
 * Entry: Y only carried through. Exit: Y.
 */
u8 BattleSettleAll(u8 y)
{
    for (int i = LAST_BATTLER; i >= 0; i -= 2) {
        u8 who = (u8)i;

        if (!(rd8(fighter_marks + who) & 0x01)) {
            continue;
        }
        wr8(last_hit_by + who, (u8)(rd8(last_hit_by + who) << 1));
        wr8(last_hit_by + who, rd8(last_hit_by + who) >> 1);
        if ((rd8(fighter_states_1 + who) & 0x80) || (rd8(fighter_marks_2 + who) & 0x40)) {
            BattleGaugeEmpty(who);
        }
        y = do_requests(who, y);
        y = BattleSettleMenuReady(who, y);
        BattleSettleGaugeRuns(who);
        if (rd8(fighter_marks + who) & 0x50) {
            BattleDefendEnd(who);
        }
        BattleNearDeathRelics(who);
    }
    BattleSettleDone();
    return y;
}

/*
 * @routine C2:08C5 BattleSettleDone
 * WHAT IT DOES: Nothing: the return that three routines share.
 * HOW: A bare return.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleSettleDone(void)
{
}

/*
 * The checks before a battler may act again. The first group keeps flag $10
 * of $3AA0 on, the second flag $40. True when he has been waiting (flag $80 of
 * $3AA1) with an action in his queue.
 */
static bool may_act_again(u8 x)
{
    u8 quick, flags;

    quick = rd8(quick_battler);
    if (!(quick & 0x80) && x != rd8(quick_battler)) {
        return false;
    }
    if (rd8(fighter_states_1 + x) & 0xC0) {
        return false;
    }
    if (rd8(fighter_states_2 + x) & 0x10) {
        return false;
    }
    BattleFlagsKeep(0xEF, x);
    if (!(rd8(controlled_by + x) & 0x80)) {
        return false;
    }
    if (rd8(fighter_states_1 + 1 + x) & 0x80) {
        return false;
    }
    if (rd8(fighter_states_2 + 1 + x) & 0x02) {
        return false;
    }
    if (!(rd8(seized_by + x) & 0x80)) {
        return false;
    }
    BattleFlagsKeep(0xBF, x);
    flags = rd8(fighter_marks_2 + x);
    if (!(flags & 0x80)) {
        return false;
    }
    wr8(fighter_marks_2 + x, flags & 0x7F);
    return rd8(turn_queue + x) != NOBODY;
}

/*
 * @routine C2:08C6 BattleSettleGaugeRuns
 * WHAT IT DOES: Says whether a battler's gauge may run and whether he may act; one who was only held up
 * goes back on the list he was waiting in.
 * HOW: Flags $50 of $3AA0 go on. $10 comes off if nobody else has Quick and he is not dead, petrified
 * or stopped; $40 as well if he is not controlled, asleep, frozen or seized. If flag $80 of $3AA1
 * says he was passed over and his queue is not empty, flag 1 there chooses between the list of
 * turns and the list of full gauges.
 * WAITS: no.
 * Entry: X the battler. Exit: nothing.
 */
void BattleSettleGaugeRuns(u8 x)
{
    (void)BattleClockSetFlags(0x50, x);
    if (!may_act_again(x)) {
        BattleSettleDone();
        return;
    }
    if (rd8(fighter_marks_2 + x) & 0x01) {
        BattleQueueTurn(x);
    } else {
        BattleQueueGetReady(x);
    }
}

/* Whether a member takes commands from the player at all. */
static bool chooses_himself(u8 who)
{
    if (rd8(battler_character + who) == 0x0D) {
        return false;
    }
    if (!(rd8(script_start + 1 + who) & 0x80)) {
        return false;
    }
    return rd8(colosseum_match) == 0;
}

/*
 * @routine C2:091F BattleSettleMenuReady
 * WHAT IT DOES: Opens or shuts a party member's command menu, as his state allows.
 * HOW: Not for monsters, for member number $0D, for a member with a script, or in the arena. Flag 2 of
 * $3AA0 goes on, and $88 more for the one with Quick. The menu is shut if he is leaving ($2F4C),
 * seized, charmed, or dead, petrified, a zombie, asleep, confused, berserk, dancing, in a rage or
 * hidden. If he can choose, his gauge is full (flag $80) and nothing is queued, flag 8 is set and the
 * menu asked for.
 * WAITS: as the display's request does.
 * Entry: X the battler, Y carried through. Exit: Y: the battler once his statuses were checked,
 * else the caller's.
 */
u8 BattleSettleMenuReady(u8 x, u8 y)
{
    u8 value;

    if (x >= FIRST_MONSTER) {
        BattleSettleDone();
        return y;
    }
    if (!chooses_himself(x)) {
        BattleSettleDone();
        return y;
    }

    wr8(battle_scratch_1, 0x02);
    if (x == rd8(quick_battler)) {
        set8(battle_scratch_1, 0x88);
    }
    (void)BattleClockSetFlags(rd8(battle_scratch_1), x);
    value = rd8(battler_bit + x);
    if (value & rd8(battlers_going)) {
        BattleMenuShut(x);
        return y;
    }
    value = rd8(seized_by + x);
    value &= rd8(charmed_by + x);
    if (!(value & 0x80)) {
        BattleMenuShut(x);
        return y;
    }
    if (!BattleStatusNoneOf(x, 0x2101, 0xB0C2)) {
        BattleMenuShut(x);
        return x;
    }

    if ((rd8(fighter_marks + x) & 0x80) && (rd8(turn_queue + x) & 0x80)) {
        set8(fighter_marks + x, 0x08);
        BattleClockOpenWindow(x);
        return x;
    }
    BattleMenuDone();
    return x;
}

/*
 * @routine C2:0977 BattleGaugeEmpty
 * WHAT IT DOES: Empties a battler's gauge and shuts his menu.
 * HOW: Clears flags $2C of $3AA0 and $40 of $3AA1, both bytes at once, puts the gauge's high byte to 1,
 * and goes on.
 * WAITS: as the display's request does.
 * Entry: X the battler. Exit: nothing.
 */
void BattleGaugeEmpty(u8 x)
{
    BattleFlagsKeep_a16(0xBFD3, x);
    wr8(fighter_gauge + x, 1);
    BattleMenuShut(x);
}

/*
 * @routine C2:0986 BattleMenuShut
 * WHAT IT DOES: Shuts a battler's command menu.
 * HOW: Clears flags 6 of $3AA0. If he is not hidden, not leaving, and his gauge was full (flag $80),
 * that flag goes too and he waits in the list of full gauges again. For a member the display is told
 * his number at $10 with request 3.
 * WAITS: as the display's request does.
 * Entry: X the battler. Exit: nothing.
 */
void BattleMenuShut(u8 x)
{
    u8 keep = 0xF9;

    if (!(rd8(fighter_states_2 + 1 + x) & 0x20)) {
        u8 bit = rd8(battler_bit + x);

        if (!(bit & rd8(battlers_going)) && (rd8(fighter_marks + x) & 0x80)) {
            keep = 0x79;
            BattleQueueGetReady(x);
        }
    }
    BattleFlagsKeep(keep, x);
    if (x >= FIRST_MONSTER) {
        BattleMenuDone();
        return;
    }
    wr8(display_call_member, x >> 1);
    (void)BattleDisplayCall(0x03);
}

/*
 * @routine C2:09B4 BattleCondemnedCountSet
 * WHAT IT DOES: Sets the count a condemned battler has left.
 * HOW: 81 less the attacker's level and less a random number below that level, but at least 20.
 * WAITS: no.
 * Entry: X the battler. Exit: nothing.
 */
void BattleCondemnedCountSet(u8 x)
{
    u8 drawn = LO(BattleRandomBelow(rd8(attack_level)));
    u8 taken = (u8)(drawn + rd8(attack_level));
    u8 count;

    wr8(battle_scratch_1, taken);
    taken = rd8(battle_scratch_1);
    if (taken <= 60) {
        count = (u8)(60 - taken + 21);      /* 20, and the carry of the subtraction */
    } else {
        count = 20;
    }
    wr8(doom_timer + x, count);
    BattleMenuDone();
}

/*
 * @routine C2:09CD BattleMenuDone
 * WHAT IT DOES: Nothing: the return that three routines share.
 * HOW: A bare return.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleMenuDone(void)
{
}

/*
 * @routine C2:09CE BattleCondemnedCountClear
 * WHAT IT DOES: Ends a battler's count.
 * HOW: 0 at $3B05.
 * WAITS: no.
 * Entry: X the battler. Exit: nothing.
 */
void BattleCondemnedCountClear(u8 x)
{
    wr8(doom_timer + x, 0);
}

/*
 * @routine C2:09D2 BattleGaugeSpeedSet
 * WHAT IT DOES: Reckons how fast a battler's gauge fills, from his speed, Haste or Slow, and for
 * monsters the battle speed the player chose.
 * HOW: 32 for Slow, 84 for Haste, 64 for neither; that is kept at $3ADD for the other timers. One and a
 * half times that, times speed + 20, over 16. For a monster speed + 20 is first multiplied by
 * $3A90 and its high byte taken.
 * WAITS: no.
 * Entry: X the battler. Exit: Y the 32, 64 or 84.
 */
u8 BattleGaugeSpeedSet(u8 x)
{
    u8 statuses = rd8(fighter_states_2 + x);
    u8 pace, speed;
    u16 step;

    if (statuses & 0x04) {
        pace = 0x20;
    } else if (statuses & 0x08) {
        pace = 0x54;
    } else {
        pace = 0x40;
    }
    wr8(battler_clock_speed + x, pace);
    speed = (u8)(rd8(fighter_speed + x) + 20);
    if (x >= FIRST_MONSTER) {
        speed = HI(BattleMultiplyBytes(W(speed, rd8(monster_gauge_speed))));
    }
    step = BattleMultiplyBytes(W(speed, pace + (pace >> 1)));
    step >>= 4;
    wr16(gauge_step + x, step);
    return pace;
}

/*
 * @routine C2:0A0F BattleQueueEmpty
 * WHAT IT DOES: Throws away everything a battler has queued and takes him off the list of full gauges.
 * HOW: Unlinks entries until the queue's head is $FF, and strikes his number out of $3720 between its
 * two ends (the place where it ends is looked at at least once). A gauge whose high byte is 0
 * becomes $FF and flags $2C of $3AA0 go. For a member command $2C is queued.
 * WAITS: no.
 * Entry: X the battler. Exit: Y the list's end.
 */
u8 BattleQueueEmpty(u8 x)
{
    u8 place;

    do {
        BattleQueueDropFirst(x);
    } while (!(rd8(turn_queue + x) & 0x80));

    place = rd8(ready_list_first);
    do {
        if (x == rd8(ready_list + place)) {
            wr8(ready_list + place, NOBODY);
        }
        place++;
    } while (place < rd8(ready_list_end));

    if (rd8(fighter_gauge + x) == 0) {
        dec8(fighter_gauge + x);
        BattleFlagsKeep(0xD3, x);
    }
    if (x >= FIRST_MONSTER) {
        BattleFlagsDone();
        return place;
    }
    (void)BattleActNow(0x2C, x);
    return place;
}

/*
 * @routine C2:0A41 BattleDefendEnd
 * WHAT IT DOES: Takes flag 2 of $3AA1, defending, off a battler.
 * HOW: Through the routine below.
 * WAITS: no.
 * Entry: X the battler. Exit: nothing.
 */
void BattleDefendEnd(u8 x)
{
    BattleStateFlagsKeep(0xFD, x);
}

/*
 * @routine C2:0A43 BattleStateFlagsKeep
 * WHAT IT DOES: Clears flags of a battler's second flag byte, $3AA1.
 * HOW: Keeps the ones in the mask.
 * WAITS: no.
 * Entry: A the flags to keep, X the battler. Exit: nothing.
 */
void BattleStateFlagsKeep(u8 a, u8 x)
{
    wr8(fighter_marks_2 + x, a & rd8(fighter_marks_2 + x));
    BattleFlagsDone();
}

/*
 * @routine C2:0A49 BattleFlagsDone
 * WHAT IT DOES: Nothing: the return that two routines share.
 * HOW: A bare return.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleFlagsDone(void)
{
}

/*
 * @routine C2:0A4A BattleNearDeathRelics
 * WHAT IT DOES: When a battler comes near death, casts what his relics promise: Safe, Shell,
 * Reflect.
 * HOW: Not with flag $10 of $3AA0. Once only: flag 2 of $3205 is spent when the near death status
 * (flag 2 of $3EE5) is seen. The low three bits of $3C59 are the relics, for spells $25, $1C and
 * $24, each queued at once as command $26.
 * WAITS: no.
 * Entry: X the battler. Exit: nothing.
 */
void BattleNearDeathRelics(u8 x)
{
    static const u8 spells[3] = { 0x25, 0x1C, 0x24 };
    u8 relics;

    if (rd8(fighter_marks + x) & 0x10) {
        return;
    }
    if (!(rd8(fighter_states_1 + 1 + x) & 0x02) || !(rd8(battler_turn_bits + x) & 0x02)) {
        return;
    }
    wr8(battler_turn_bits + x, rd8(battler_turn_bits + x) ^ 0x02);
    relics = rd8(near_death_relics + x);
    for (int i = 0; i < 3; i++) {
        if (relics & 0x01) {
            wr8(act_targets, spells[i]);
            (void)BattleActNow(0x26, x);
        }
        relics >>= 1;
    }
}

/*
 * @routine C2:0A91 BattlePartyQueuesEmpty
 * WHAT IT DOES: Throws away what the party members who still stand have queued.
 * HOW: Those whose bit is set at $3A74 and who are not up from a Jump ($3F2C).
 * WAITS: no.
 * Entry: Y carried through. Exit: Y.
 */
u8 BattlePartyQueuesEmpty(u8 y)
{
    for (int member = 6; member >= 0; member -= 2) {
        u8 bit = rd8(battler_bit + (u32)member);
        if ((bit & rd8(members_able)) && !(bit & rd8(battlers_off_ground))) {
            y = BattleQueueEmpty((u8)member);
        }
    }
    return y;
}
