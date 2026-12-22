/* The battle's doors from the other programs, and the loop that runs a battle from beginning to end. */
#include "ff6.h"

enum {
    NOBODY = 0xFF,          /* no battler, no list entry */
    NEGATIVE = 0x80
};

/* Takes bits out of a flag byte and says whether any of them was set. */
static bool take_flag(u32 flags, u8 bits)
{
    u8 old = rd8(flags);
    wr8(flags, (u8)(old & ~bits));
    return (old & bits) != 0;
}

/*
 * The next battler of a waiting list: `first` and `end` are the places of the
 * list's two ends, one byte each that goes round at 256. Entries struck out
 * hold $FF and are passed over. False when the list has run dry.
 */
static bool next_waiting(u32 first, u32 end, u32 list, u8 *battler)
{
    for (;;) {
        u8 at = rd8(first);
        u8 entry;
        if (at == rd8(end)) {
            return false;
        }
        inc8(first);
        entry = rd8(list + at);
        if (!(entry & NEGATIVE)) {
            *battler = entry;
            return true;
        }
    }
}

/*
 * @routine C2:0000 BattleDoorFight
 * WHAT IT DOES: Door to a whole battle, for the field and world programs.
 * HOW: A jump, so that the caller's address does not depend on what follows.
 * WAITS: as the battle does.
 * Entry: nothing. Exit: nothing, when the battle is over.
 */
void BattleDoorFight(void)
{
    BattleStart();
}

/*
 * @routine C2:0003 BattleDoorTimePasses
 * WHAT IT DOES: Door to the step that lets battle time pass, for the battle's display program.
 * HOW: A jump.
 * WAITS: no.
 * Entry: nothing. Exit: A as the step leaves it.
 */
u16 BattleDoorTimePasses(void)
{
    return BattleClockTick();
}

/*
 * @routine C2:0006 BattleDoorEquipmentStats
 * WHAT IT DOES: Door to the sum of a character's own values and his equipment, for the menu and
 * the field.
 * HOW: A jump. X and Y are 16 bits wide here; the sum saves both and puts them back.
 * WAITS: no.
 * Entry: A the character's number. Exit: nothing.
 */
void BattleDoorEquipmentStats(u8 a)
{
    BattleEquipmentSum_x16(a);
}

/*
 * @routine C2:0009 BattleDoorMenuDamage
 * WHAT IT DOES: Door to the battle's reckoning of a cure or of damage outside a battle, for the menu.
 * HOW: A jump.
 * WAITS: no.
 * Entry: A what is used, X which of the reckonings. Exit: nothing.
 */
void BattleDoorMenuDamage(u8 a, u8 x)
{
    BattleMenuWorkOutDamage(a, x);
}

/*
 * @routine C2:000C BattleStart
 * WHAT IT DOES: Runs a battle: puts the statuses and the remembered commands in order, then sets
 * the battle up and plays it.
 * HOW: Sets bytes to 8 bits wide and the data bank to $7E, wipes what the setup expects to be
 * clean, and runs on into the setup.
 * WAITS: as the battle does.
 * Entry: nothing. Exit: nothing, when the battle is over.
 */
void BattleStart(void)
{
    BattleClearLastingState();
    (void)BattleSetUpAndRun();
}

/*
 * @routine C2:0016 BattleSetUpAndRun
 * WHAT IT DOES: Sets a battle up from its formation and plays it. The arena and battles that
 * follow one upon another come back here for the next one.
 * HOW: The setup, then the loop.
 * WAITS: as the battle does.
 * Entry: nothing. Exit: A and Y as the battle's end leaves them.
 */
struct r_a16_y8 BattleSetUpAndRun(void)
{
    return BattleLoop(BattleOpen());
}

/*
 * @routine C2:0019 BattleLoop
 * WHAT IT DOES: The battle's heart. Each time round it lets the display run a frame, puts the
 * party's gear in order, and then does the first of these that there is to do: an action that must
 * come at once, a counterattack, the end of the battle, a battler whose gauge has filled and who
 * gets ready, or a battler whose turn has come.
 * HOW: Three lists of waiting battlers go round 256 places each: $3920 for counterattacks, $3720
 * for full gauges, $3820 for turns. $3407 and $3406 hold a battler whose own queue still has more
 * in it, who goes before the list. The jobs jump out and come back to the loop's beginning by
 * themselves. The random number place moves on by one each time round. The count at $3402 that has
 * reached 0 becomes $FF. Flag 4 of $3A46 empties the party's queues, new dead ($3A3A) are taken
 * off the list of those standing, and flag $20 of $B0 has the enemies' names written again.
 * WAITS: a frame each time round, in the display program.
 * Entry: Y, only carried from job to job. Exit: only when the battle is over, seen by the check for
 * its end, which drops the loop's own frame.
 */
struct r_a16_y8 BattleLoop(u8 y)
{
    for (;;) {
        struct r_a16_x8_c gear;
        struct r_a16_y8_drop over;
        u16 a;
        u8 x, value, battler;

        inc8(battle_random_place);
        if (rd8(quick_turns) == 0) {
            dec8(quick_turns);
        }
        a = BattleDisplayCall(0x01);
        gear = BattleApplyNewEquipment(a, false);     /* the carry only passes through */
        a = gear.a;
        x = gear.x;
        value = rd8(menus_to_refresh);
        if (value != 0) {
            struct r_a16_x8 menus = BattleRefreshMemberMenus(W(HI(a), value));
            a = menus.a;
            x = menus.x;
        }

        value = rd8(forced_action);
        if (value != NOBODY) {
            return BattleTakeForcedCommand(value, x);
        }
        if (take_flag(aim_exceptions, 0x04)) {
            y = BattlePartyQueuesEmpty(y);
            continue;
        }

        /* counterattacks. Of A only the high byte outlives the jobs' first steps */
        battler = rd8(answer_battler);
        if (!(battler & NEGATIVE) || next_waiting(counter_list_first, counter_list_end, counter_list, &battler)) {
            return BattleAnswerTake(W(HI(a), battler), battler, y);
        }

        value = rd8(monsters_fallen);
        value &= rd8(enemies_left);
        if (value != 0) {
            clear8(enemies_left, value);
            continue;
        }
        if (take_flag(battle_start_marks, 0x20)) {
            y = BattleMonsterListMake();
            a = BattleDisplayCall(0x06);
        }
        clear8(battle_start_marks, 0x04);
        over = BattleCheckEnd(W(HI(a), 0x04), y);
        y = over.y;
        if (over.drop) {
            return (struct r_a16_y8){ over.a, y };
        }

        for (int i = 3; i >= 0; i--) {
            wr8(answer_scripts_left + (u32)i, 0xFF);
        }
        clear8(battle_marks, 0x01);
        if (next_waiting(ready_list_first, ready_list_end, ready_list, &battler)) {
            return BattleStartWait(battler, y);
        }
        battler = rd8(turn_battler);
        if (!(battler & NEGATIVE) || next_waiting(turn_list_first, turn_list_end, turn_list, &battler)) {
            return BattleTurnTake(W(HI(over.a), battler), battler, y);
        }
        wr8(end_held_off, 0);
    }
}

/*
 * @routine C2:00C5 BattleCloseDisplay
 * WHAT IT DOES: The last step of a battle: has the display program close the battle.
 * HOW: Request 9. The flags saved when the battle began are pulled here and the return is the
 * battle's own.
 * WAITS: as the display's request does.
 * Entry: nothing. Exit: A as the display request leaves it.
 */
u16 BattleCloseDisplay(void)
{
    return BattleDisplayCall(0x09);
}

/*
 * @routine C2:00CC BattleRefreshMemberMenus
 * WHAT IT DOES: Has the display draw the command menu again for each party member whose bit is set
 * at $3A58, and takes the bit out.
 * HOW: From the fourth member to the first; the member's number goes to $10 for request $0B.
 * WAITS: as the display's requests do.
 * Entry: A's high byte is only carried through. Exit: A as the last step left it, X $FE.
 */
struct r_a16_x8 BattleRefreshMemberMenus(u16 a)
{
    for (int member = 6; member >= 0; member -= 2) {
        u8 bit = rd8(battler_bit + (u32)member);
        a = W(HI(a), bit);
        if (take_flag(menus_to_refresh, bit)) {
            wr8(display_call_member, (u8)member);
            wr8(display_call_member, rd8(display_call_member) >> 1);
            a = BattleDisplayCall(0x0B);
        }
    }
    return (struct r_a16_x8){ a, 0xFE };
}
