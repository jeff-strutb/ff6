/* What a monster's script keeps and changes: its variables, their bits, and the various small acts. */
#include "ff6.h"

enum { SHARED_VARIABLES = 0x24 };   /* numbers from here on are the monster's own one variable */

/*
 * @routine C2:1DFA BattleVariableChange
 * WHAT IT DOES: Sets, raises or lowers one of the script's variables (act $2E).
 * HOW: The top two bits of the value in B8 tell how: 00 and 01 set it, 10 adds to it, 11
 * takes away from it. They are taken off as they are looked at.
 * WAITS: no.
 * Entry: monster. Exit: the variable's number.
 */
u8 BattleVariableChange(u8 monster)
{
    enum { KEEP_OLD = 0x80, TAKE_AWAY = 0x40 };
    u8 variable = rd8(act_shown_number);
    u8 how;
    u8 amount;

    (void)BattleVariableRead(variable, monster);
    how = rd8(act_targets);
    wr8(act_targets, how & (u8)~KEEP_OLD);
    if (!(how & KEEP_OLD)) {
        clear8(act_targets, TAKE_AWAY);
        wr8(battle_scratch_1, 0);
    }
    amount = rd8(act_targets);
    if (amount & TAKE_AWAY) {
        amount = (u8)((amount ^ 0xBF) + 1);
    }
    amount = (u8)(amount + rd8(battle_scratch_1));
    wr8(battle_scratch_1, amount);
    BattleVariableWrite(amount, variable, monster);
    return variable;
}

/*
 * @routine C2:1E1A BattleVariableBitChange
 * WHAT IT DOES: Turns over, sets or clears one bit of a script variable (act $2F).
 * HOW: B6 tells which: 0 turns the bit over, 1 sets it, anything more clears it; it is
 * counted down on the way. B8 is the variable, B9 the bit's number.
 * WAITS: no.
 * Entry: monster. Exit: the variable's number.
 */
u8 BattleVariableBitChange(u8 monster)
{
    u8 value = BattleBitOfNumber(rd8(act_targets + 1));
    u8 variable = rd8(act_targets);

    (void)BattleVariableRead(variable, monster);
    if (dec8(act_shown_number) & 0x80) {
        value ^= rd8(battle_scratch_1);
    } else if (dec8(act_shown_number) & 0x80) {
        value |= rd8(battle_scratch_1);
    } else {
        value = (u8)(~value & rd8(battle_scratch_1));
    }
    BattleVariableWrite(value, variable, monster);
    return variable;
}

/*
 * @routine C2:1E38 BattleVariableWrite
 * WHAT IT DOES: Writes a script variable.
 * HOW: Below $24 it is one that all monsters share, at 3EB0; from there on the monster's own, at 3DAC.
 * WAITS: no.
 * Entry: value; variable, its number; monster. Exit: nothing.
 */
void BattleVariableWrite(u8 value, u8 variable, u8 monster)
{
    if (variable < SHARED_VARIABLES) {
        wr8(script_variables + variable, value);
    } else {
        wr8(script_own_variable + monster, value);
    }
}

/*
 * @routine C2:1E45 BattleVariableRead
 * WHAT IT DOES: Reads a script variable into EE.
 * HOW: The same places as for writing.
 * WAITS: no.
 * Entry: variable, its number; monster. Exit: false.
 */
bool BattleVariableRead(u8 variable, u8 monster)
{
    u8 value;

    if (variable < SHARED_VARIABLES) {
        value = rd8(script_variables + variable);
    } else {
        value = rd8(script_own_variable + monster);
    }
    wr8(battle_scratch_1, value);
    return false;
}

/*
 * @routine C2:1E57 BattleBitOfNumber
 * WHAT IT DOES: Makes the value that has one bit set, bit 0 for number 0.
 * HOW: Turns a carry through an 8-bit value, number + 1 times. Nine turns bring it all the
 * way round, so 8 gives 0 and 9 gives bit 0 again.
 * WAITS: no.
 * Entry: number of the bit. Exit: the value.
 */
u8 BattleBitOfNumber(u8 number)
{
    u8 bits = 0;
    bool carry = true;

    do {
        bool out = (bits & 0x80) != 0;

        bits = (u8)(bits << 1 | carry);
        carry = out;
        number--;
    } while (!(number & 0x80));
    return bits;
}

/*
 * @routine C2:1E5E BattleActVarious
 * WHAT IT DOES: Does one of the various small acts of a script (act $30).
 * HOW: B6 picks it from the table at C2:1F09; B8 goes with it.
 * WAITS: no.
 * Entry: a, its high byte handed on; monster. Exit: x and y as the act leaves them.
 */
struct r_x8_y8 BattleActVarious(u16 a, u8 monster)
{
    u8 index = (u8)(rd8(act_shown_number) << 1);
    u8 detail = rd8(act_targets);

    return BattleActVariousTable(index, W(HI(a), detail), index, monster);
}

/*
 * @routine C2:1E67 BattleActResetTimer
 * WHAT IT DOES: Starts the monster's own timer again.
 * HOW: The 16-bit count at 3DC0 becomes 0.
 * WAITS: no.
 * Entry: monster. Exit: nothing.
 */
void BattleActResetTimer(u8 monster)
{
    wr8(battler_time + monster, 0);
    wr8(battler_time + 1 + monster, 0);
}

/*
 * @routine C2:1E6F BattleActEndKindTen
 * WHAT IT DOES: Notes $0A at 3A6E.
 * HOW: 3A6E picks from the table at C2:48F5 what is done when the battle ends.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleActEndKindTen(void)
{
    BattleNoteEnd(0x0A);
}

/*
 * @routine C2:1E73 BattleActEndKindEight
 * WHAT IT DOES: Notes 8 at 3A6E.
 * HOW: The same place as the one before.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleActEndKindEight(void)
{
    BattleNoteEnd(0x08);
}

/*
 * @routine C2:1E75 BattleNoteEnd
 * WHAT IT DOES: Writes 3A6E.
 * HOW: One store.
 * WAITS: no.
 * Entry: kind. Exit: nothing.
 */
void BattleNoteEnd(u8 kind)
{
    wr8(battle_end_way, kind);
}

/*
 * @routine C2:1E79 BattleActProtect
 * WHAT IT DOES: Makes battlers safe from damage.
 * HOW: Those named are marked in 3A3C, for which damage counts as nothing.
 * WAITS: no.
 * Entry: whom, as the scripts name targets; monster. Exit: nothing.
 */
void BattleActProtect(u8 whom, u8 monster)
{
    (void)BattleScriptTargets(whom, monster, true);
    set16(safe_from_damage, rd16(act_targets));
}

/*
 * @routine C2:1E87 BattleActProtectNoMore
 * WHAT IT DOES: Lets battlers be hurt again.
 * HOW: Takes those named out of 3A3C.
 * WAITS: no.
 * Entry: whom, as the scripts name targets; monster. Exit: nothing.
 */
void BattleActProtectNoMore(u8 whom, u8 monster)
{
    (void)BattleScriptTargets(whom, monster, true);
    clear16(safe_from_damage, rd16(act_targets));
}

/*
 * @routine C2:1E95 BattleActLetAimAt
 * WHAT IT DOES: Lets the monsters named be seen and aimed at.
 * HOW: The monsters' half of the targets is added to 2F46, which every choice of targets is held against.
 * WAITS: no.
 * Entry: whom, as the scripts name targets; monster. Exit: nothing.
 */
void BattleActLetAimAt(u8 whom, u8 monster)
{
    (void)BattleScriptTargets(whom, monster, true);
    set8(monsters_in_reach, rd8(act_targets + 1));
}

/*
 * @routine C2:1E9F BattleActNoLongerAimAt
 * WHAT IT DOES: Keeps the monsters named from being seen and aimed at.
 * HOW: The monsters' half of the targets is taken out of 2F46.
 * WAITS: no.
 * Entry: whom, as the scripts name targets; monster. Exit: nothing.
 */
void BattleActNoLongerAimAt(u8 whom, u8 monster)
{
    (void)BattleScriptTargets(whom, monster, true);
    clear8(monsters_in_reach, rd8(act_targets + 1));
}

/*
 * @routine C2:1EA9 BattleActJoinParty
 * WHAT IT DOES: Makes the one who acts a member of the player's party for good.
 * HOW: Sets bit 3 of 1EDF. The character's entry at 1850 gets bit 6 (there to be used), the
 * party's number from 1A6D and his place in it; only the row and what is above it stay.
 * WAITS: no.
 * Entry: member, his slot. Exit: the character's number in 1850.
 */
u8 BattleActJoinParty(u8 member)
{
    u8 who;
    u8 entry;

    set8(battler_joined_marks, 0x08);
    who = rd8(place_record + member);
    entry = (u8)((rd8(character_flags + who) | 0x40) & 0xE0);
    entry |= rd8(party_number);
    wr8(battle_scratch_1, entry);
    entry = (u8)(member << 2);
    entry |= rd8(battle_scratch_1);
    wr8(character_flags + who, entry);
    return who;
}

/*
 * @routine C2:1EC7 BattleActResetBattleTimer
 * WHAT IT DOES: Starts the battle's own timer again.
 * HOW: The 16-bit count at 3A44 becomes 0.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleActResetBattleTimer(void)
{
    wr8(battle_time, 0);
    wr8(battle_time + 1, 0);
}

/*
 * @routine C2:1ECE BattleActFastGauge
 * WHAT IT DOES: Makes the monster's time gauge fill at once, if those named are there.
 * HOW: The high byte of its speed at 3AC8 becomes $FF.
 * WAITS: no.
 * Entry: whom, as the scripts name targets; monster. Exit: nothing.
 */
void BattleActFastGauge(u8 whom, u8 monster)
{
    if (BattleScriptTargets(whom, monster, true)) {
        wr8(gauge_step + 1 + monster, 0xFF);
    }
}

/* Carry the act out on the monster itself. */
static struct r_x8_y8 act_on_self(u8 target, u8 monster)
{
    return (struct r_x8_y8){ target, BattleStrikeSelf(target, monster) };
}

/*
 * @routine C2:1EDA BattleActLoseState
 * WHAT IT DOES: Takes a state off the monster itself.
 * HOW: Sets out the state named in B8, with bit 2 of 11A4 for taking away.
 * WAITS: no.
 * Entry: a; monster. Exit: x the monster, y as the act leaves it.
 */
struct r_x8_y8 BattleActLoseState(u16 a, u8 monster)
{
    u8 target = BattleActSetOutState(a, monster);

    set8(attack_flags_3, 0x04);
    return act_on_self(target, monster);
}

/*
 * @routine C2:1EE5 BattleActGainState
 * WHAT IT DOES: Gives the monster itself a state.
 * HOW: Sets out the state named in B8.
 * WAITS: no.
 * Entry: a; monster. Exit: x the monster, y as the act leaves it.
 */
struct r_x8_y8 BattleActGainState(u16 a, u8 monster)
{
    return act_on_self(BattleActSetOutState(a, monster), monster);
}

/*
 * @routine C2:1EEB BattleActSetOutState
 * WHAT IT DOES: Sets out an act that changes one state.
 * HOW: The plain settings of a command, then the bit for the state numbered in B8 among
 * the four bytes at 11AA. The act passes as command $12.
 * WAITS: no.
 * Entry: a; monster. Exit: the monster.
 */
u8 BattleActSetOutState(u16 a, u8 monster)
{
    struct r_a8_x8 state;

    (void)BattleLoadBareCommand(a);
    state = BattleBitInTable(rd8(act_targets), false);
    wr8(attack_states + state.x, state.a | rd8(attack_states + state.x));
    wr8(act_shown_kind, 0x12);
    return monster;
}

/*
 * @routine C2:1F00 BattleActHide
 * WHAT IT DOES: Takes the monster off the field.
 * HOW: Sets bit 5 of 3EF9.
 * WAITS: no.
 * Entry: monster. Exit: nothing.
 */
void BattleActHide(u8 monster)
{
    wr8(fighter_states_2 + 1 + monster, rd8(fighter_states_2 + 1 + monster) | 0x20);
    BattleActNothing();
}

/*
 * @routine C2:1F08 BattleActNothing
 * WHAT IT DOES: Nothing.
 * HOW: Returns.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleActNothing(void)
{
}
