/* The questions a monster's script can ask. Each answers yes (true) or no. */
#include "ff6.h"

/*
 * The question's number is at 3A2D and its two values are at 3A2E and 3A2F. Questions
 * about battlers leave those they are true for in FC, where the next attacks aim.
 */
enum { LAST_SLOT = 0x12, NOBODY = 0x80 };

/*
 * @routine C2:1BB7 BattleAskHitPointsBelow
 * WHAT IT DOES: Is somebody at or below so many hit points ($06)?
 * HOW: Of those named by the first value one is taken; the second value counts in steps of 128.
 * WAITS: no.
 * Entry: monster. Exit: y the one looked at, c the answer.
 */
struct r_y8_c BattleAskHitPointsBelow(u8 monster)
{
    struct r_a8_y8_c who = BattleAskAnybody(monster);
    u16 limit;

    if (!who.c) {
        return (struct r_y8_c){ who.y, false };
    }
    limit = (u16)(rd8(script_step + 3) << 7);
    return (struct r_y8_c){ who.y, limit >= rd16(fighter_hp + who.y) };
}

/*
 * @routine C2:1BC8 BattleAskMagicPointsBelow
 * WHAT IT DOES: Is somebody at or below so many magic points ($07)?
 * HOW: The second value is the number itself.
 * WAITS: no.
 * Entry: monster. Exit: y the one looked at, c the answer.
 */
struct r_y8_c BattleAskMagicPointsBelow(u8 monster)
{
    struct r_a8_y8_c who = BattleAskAnybody(monster);
    u16 limit;

    if (!who.c) {
        return (struct r_y8_c){ who.y, false };
    }
    limit = rd8(script_step + 3);
    return (struct r_y8_c){ who.y, limit >= rd16(fighter_mp + who.y) };
}

/*
 * @routine C2:1BD7 BattleAskHasState
 * WHAT IT DOES: Is anybody in a certain state ($08)?
 * HOW: The second value is the state's number: 0 to 15 are in the word at 3EE4, 16 and on
 * in the one at 3EF8. For the later ones only those in 3A74 count. Everyone without the
 * state is taken out of FC, and of the rest one is left by chance.
 * WAITS: no.
 * Entry: monster. Exit: a, y as they were left (y $FE after the look through), c the answer.
 */
struct r_a8_y8_c BattleAskHasState(u8 monster)
{
    enum { LATER_STATES = 0x10 };
    struct r_a8_y8_c who = BattleAskAnybody(monster);
    u8 state;
    u16 marks;
    int slot;

    if (!who.c) {
        return who;
    }
    if (rd8(script_step + 3) >= LATER_STATES) {
        u16 present = rd16(members_able);

        wr16(states_to_set_1, present & rd16(states_to_set_1));
    }
    state = rd8(script_step + 3);
    wr8(script_step + 3, state & (u8)~LATER_STATES);
    wr16(states_held_2, (state & LATER_STATES) ? PTR(fighter_states_2) : PTR(fighter_states_1));
    wr16(battle_scratch_1, BattleScriptBitOfNumber_a16(rd8(script_step + 3)));
    for (slot = LAST_SLOT; slot >= 0; slot -= 2) {
        u16 states = rd16(AT(0x7E, rd16(states_held_2)) + (u32)slot);

        if (!(states & rd16(battle_scratch_1))) {
            clear16(states_to_set_1, rd16(battler_bit + slot));
        }
    }
    marks = rd16(states_to_set_1);
    if (marks == 0) {
        return (struct r_a8_y8_c){ 0, 0xFE, false };
    }
    marks = BattlePickOneBit(marks);
    wr16(states_to_set_1, marks);
    return (struct r_a8_y8_c){ LO(marks), 0xFE, true };
}

/*
 * @routine C2:1C26 BattleAskLacksState
 * WHAT IT DOES: Is nobody in a certain state ($09)?
 * HOW: The answer of the question before, turned round.
 * WAITS: no.
 * Entry: monster. Exit: y as it was left, c the answer.
 */
struct r_y8_c BattleAskLacksState(u8 monster)
{
    struct r_a8_y8_c r = BattleAskHasState(monster);

    return (struct r_y8_c){ r.y, BattleAnswerTurnedRound(r.a, r.c) };
}

/*
 * @routine C2:1C2C BattleAskWeakTo
 * WHAT IT DOES: Is somebody weak to an element ($1A)?
 * HOW: 3BE0 holds the elements each battler is weak to, a bit for each.
 * WAITS: no.
 * Entry: monster. Exit: y the one looked at, c the answer.
 */
struct r_y8_c BattleAskWeakTo(u8 monster)
{
    struct r_a8_y8_c who = BattleAskAnybody(monster);
    u8 weak;

    if (!who.c) {
        return (struct r_y8_c){ who.y, false };
    }
    weak = rd8(elements_doubled + who.y);
    return (struct r_y8_c){ who.y, (weak & rd8(script_step + 3)) != 0 };
}

/*
 * @routine C2:1C3B BattleAskHitByItem
 * WHAT IT DOES: Was the monster last struck with a certain item ($03)?
 * HOW: The place looked at is 20 bytes past the one for commands; one of the 20 is added
 * by the next routine. The carry comes in clear.
 * WAITS: no.
 * Entry: monster; carry, false. Exit: y whoever did it, c the answer.
 */
struct r_y8_c BattleAskHitByItem(u8 monster, bool carry)
{
    return BattleAskHitBySpell(add8(monster, 0x13, &carry));
}

/*
 * @routine C2:1C3F BattleAskHitBySpell
 * WHAT IT DOES: Was the monster last struck by a certain spell ($02)?
 * HOW: The place looked at is one byte past the one for commands.
 * WAITS: no.
 * Entry: place, the monster's slot or 19 past it. Exit: y whoever did it, c the answer.
 */
struct r_y8_c BattleAskHitBySpell(u8 place)
{
    return BattleAskHitByCommand((u8)(place + 1));
}

/*
 * @routine C2:1C40 BattleAskHitByCommand
 * WHAT IT DOES: Was the monster last struck by a certain command ($01)?
 * HOW: 3290 names who did it and 3D48 with what. Either of the two values will do. The one
 * who did it becomes the target.
 * WAITS: no.
 * Entry: place, the monster's slot, or further on for spells and items. Exit: y whoever
 * did it, c the answer.
 */
struct r_y8_c BattleAskHitByCommand(u8 place)
{
    u8 who = rd8(attacked_by + place);

    if (!(who & NOBODY)) {
        u8 what = rd8(suffered_command + place);

        if (what == rd8(script_step + 2) || what == rd8(script_step + 3)) {
            return (struct r_y8_c){ who, BattleAnswerYesAimAt(who) };
        }
    }
    return (struct r_y8_c){ who, false };
}

/*
 * @routine C2:1C55 BattleAnswerYesAimAt
 * WHAT IT DOES: Answers yes and aims at one battler.
 * HOW: His bit goes to FC.
 * WAITS: no.
 * Entry: who, his slot. Exit: true.
 */
bool BattleAnswerYesAimAt(u8 who)
{
    wr16(states_to_set_1, rd16(battler_bit + who));
    return true;
}

/*
 * @routine C2:1C5E BattleAskHitByElement
 * WHAT IT DOES: Was the monster last struck with a certain element ($04)?
 * HOW: The place looked at is 21 bytes past the one for commands; the value has a bit for
 * each element. The carry comes in clear, and a no hands on the carry of that sum.
 * WAITS: no.
 * Entry: monster; carry, false. Exit: y whoever did it, c the answer.
 */
struct r_y8_c BattleAskHitByElement(u8 monster, bool carry)
{
    u8 place = add8(monster, 0x15, &carry);
    u8 who = rd8(attacked_by + place);

    if (!(who & NOBODY)) {
        u8 elements = rd8(suffered_command + place);

        if (elements & rd8(script_step + 2)) {
            return (struct r_y8_c){ who, BattleAnswerYesAimAt(who) };
        }
    }
    return (struct r_y8_c){ who, carry };
}

/*
 * @routine C2:1C70 BattleAskHurt
 * WHAT IT DOES: Did anybody hurt the monster ($05)?
 * HOW: 327C names who took hit points or magic points from it last; he becomes the target.
 * WAITS: no.
 * Entry: monster; carry, false, handed on as the no. Exit: y whoever did it, c the answer.
 */
struct r_y8_c BattleAskHurt(u8 monster, bool carry)
{
    u8 who = rd8(hurt_by + monster);

    if (who & NOBODY) {
        return (struct r_y8_c){ who, carry };
    }
    wr16(states_to_set_1, rd16(battler_bit + who));
    return (struct r_y8_c){ who, true };
}

/*
 * @routine C2:1C7F BattleAskBattleTimer
 * WHAT IT DOES: Has the battle lasted long enough ($16)?
 * HOW: Looks at the battle's own timer, 3A44.
 * WAITS: no.
 * Entry: nothing. Exit: the answer.
 */
bool BattleAskBattleTimer(void)
{
    return BattleTimerReached(rd16(battle_time));
}

/*
 * @routine C2:1C86 BattleAskOwnTimer
 * WHAT IT DOES: Has the monster been there long enough ($0B)?
 * HOW: Looks at the monster's timer at 3DC0.
 * WAITS: no.
 * Entry: monster. Exit: the answer.
 */
bool BattleAskOwnTimer(u8 monster)
{
    return BattleTimerReached(rd16(battler_time + monster));
}

/*
 * @routine C2:1C8B BattleTimerReached
 * WHAT IT DOES: Has a timer reached the question's 16-bit value?
 * HOW: Half the timer is compared.
 * WAITS: no.
 * Entry: timer. Exit: the answer.
 */
bool BattleTimerReached(u16 timer)
{
    return (u16)(timer >> 1) >= rd16(script_step + 2);
}

/*
 * @routine C2:1C90 BattleAskVariableAtLeast
 * WHAT IT DOES: Is a variable at least so much ($0D)?
 * HOW: The first value is the variable's number.
 * WAITS: no.
 * Entry: monster. Exit: a the variable, c the answer.
 */
struct r_a8_c BattleAskVariableAtLeast(u8 monster)
{
    u8 value;

    (void)BattleVariableRead(rd8(script_step + 2), monster);
    value = rd8(battle_scratch_1);
    return (struct r_a8_c){ value, value >= rd8(script_step + 3) };
}

/*
 * @routine C2:1C9C BattleAskVariableBelow
 * WHAT IT DOES: Is a variable less than so much ($0C)?
 * HOW: The other question, turned round.
 * WAITS: no.
 * Entry: monster. Exit: the answer.
 */
bool BattleAskVariableBelow(u8 monster)
{
    struct r_a8_c r = BattleAskVariableAtLeast(monster);

    return BattleAnswerTurnedRound(r.a, r.c);
}

/*
 * @routine C2:1CA2 BattleAskVariableBitSet
 * WHAT IT DOES: Is a bit of a variable set ($14)?
 * HOW: The first value is the variable's number, the second the bit's.
 * WAITS: no.
 * Entry: monster. Exit: a the bit, c the answer.
 */
struct r_a8_c BattleAskVariableBitSet(u8 monster)
{
    u8 bit = LO(BattleScriptBitOfNumber(rd8(script_step + 3)));
    bool yes = BattleVariableRead(rd8(script_step + 2), monster);

    if (bit & rd8(battle_scratch_1)) {
        yes = true;
    }
    return (struct r_a8_c){ bit, yes };
}

/*
 * @routine C2:1CB4 BattleAskVariableBitClear
 * WHAT IT DOES: Is a bit of a variable clear ($15)?
 * HOW: The other question, turned round.
 * WAITS: no.
 * Entry: monster. Exit: the answer.
 */
bool BattleAskVariableBitClear(u8 monster)
{
    struct r_a8_c r = BattleAskVariableBitSet(monster);

    return BattleAnswerTurnedRound(r.a, r.c);
}

/*
 * @routine C2:1CBA BattleAskLevelAtLeast
 * WHAT IT DOES: Is somebody's level at least so much ($0F)?
 * HOW: 3B18 holds the levels.
 * WAITS: no.
 * Entry: monster. Exit: a the level, y the one looked at, c the answer.
 */
struct r_a8_y8_c BattleAskLevelAtLeast(u8 monster)
{
    struct r_a8_y8_c who = BattleAskAnybody(monster);

    if (who.c) {
        who.a = rd8(fighter_level + who.y);
        who.c = who.a >= rd8(script_step + 3);
    }
    return who;
}

/*
 * @routine C2:1CC6 BattleAskLevelBelow
 * WHAT IT DOES: Is somebody's level less than so much ($0E)?
 * HOW: The other question, turned round; so it is also yes when there is nobody to look at.
 * WAITS: no.
 * Entry: monster. Exit: y the one looked at, c the answer.
 */
struct r_y8_c BattleAskLevelBelow(u8 monster)
{
    struct r_a8_y8_c r = BattleAskLevelAtLeast(monster);

    return (struct r_y8_c){ r.y, BattleAnswerTurnedRound(r.a, r.c) };
}

/*
 * @routine C2:1CCC BattleAskOneKindLeft
 * WHAT IT DOES: Is only one kind of monster left ($10)?
 * HOW: 3ECA counts them.
 * WAITS: no.
 * Entry: nothing. Exit: the answer.
 */
bool BattleAskOneKindLeft(void)
{
    return rd8(panel_name_total) <= 1;
}

/*
 * @routine C2:1CD2 BattleAskIsOneOf
 * WHAT IT DOES: Is the monster itself one of those named ($19)?
 * HOW: The first value has a bit for each of the six places.
 * WAITS: no.
 * Entry: monster; carry, false, handed on as the no. Exit: the answer.
 */
bool BattleAskIsOneOf(u8 monster, bool carry)
{
    u8 mark = rd8(battler_bit + 1 + monster);

    return (mark & rd8(script_step + 2)) != 0 || carry;
}

/*
 * @routine C2:1CDC BattleAskMonstersThere
 * WHAT IT DOES: Are all the monsters named still there ($11)?
 * HOW: 3A75 has the marks of those standing.
 * WAITS: no.
 * Entry: monster, meant when none is named. Exit: the answer.
 */
bool BattleAskMonstersThere(u8 monster)
{
    BattleNameItselfIfNone(monster);
    return BattleAllNamedAmong(rd8(monsters_able));
}

/*
 * @routine C2:1CE4 BattleAskMonstersGone
 * WHAT IT DOES: Are all the monsters named gone ($12)?
 * HOW: 3A73 less 3A75 are the ones who have fallen. Asking this also lets the steps after
 * it be carried out when the monster itself is the one who fell (F8).
 * WAITS: no.
 * Entry: monster, meant when none is named. Exit: the answer.
 */
bool BattleAskMonstersGone(u8 monster)
{
    u8 known;

    wr8(states_held_1, 0);
    BattleNameItselfIfNone(monster);
    known = rd8(formation_monsters);
    return BattleAllNamedAmong(known ^ rd8(monsters_able));
}

/*
 * @routine C2:1CEF BattleAllNamedAmong
 * WHAT IT DOES: Are all the monsters named among those given?
 * HOW: Compares the marks they share with the marks named.
 * WAITS: no.
 * Entry: marks. Exit: the answer.
 */
bool BattleAllNamedAmong(u8 marks)
{
    marks &= rd8(script_step + 2);
    return marks == rd8(script_step + 2);
}

/*
 * @routine C2:1CFA BattleAskHowManyStand
 * WHAT IT DOES: Do so many characters, or so few monsters, still stand ($13)?
 * HOW: With a first value of 0 the characters (3A76) must be at least the second value;
 * otherwise the monsters (3A77) at most that many.
 * WAITS: no.
 * Entry: nothing. Exit: the answer.
 */
bool BattleAskHowManyStand(void)
{
    u8 count;

    if (rd8(script_step + 2) == 0) {
        count = rd8(members_able_count);
        return count >= rd8(script_step + 3);
    }
    count = rd8(script_step + 3);
    return count >= rd8(foes_able_count);
}

/*
 * @routine C2:1D0D BattleAskNobodyJoined
 * WHAT IT DOES: Is bit 3 of 1EDF still clear ($18)?
 * HOW: The bit is set when a battler joins the party for good in a battle.
 * WAITS: no.
 * Entry: carry, false, handed on as the no. Exit: the answer.
 */
bool BattleAskNobodyJoined(bool carry)
{
    if (rd8(battler_joined_marks) & 0x08) {
        return carry;
    }
    return true;
}

/*
 * @routine C2:1D16 BattleAskFormation
 * WHAT IT DOES: Is this a certain battle ($1B)?
 * HOW: The two values make the battle's number, compared with 11E0.
 * WAITS: no.
 * Entry: nothing. Exit: the answer.
 */
bool BattleAskFormation(void)
{
    u16 asked = rd16(script_step + 2);

    return asked == rd16(battle_number);
}

/*
 * @routine C2:1D22 BattleAskAlways
 * WHAT IT DOES: Always yes ($1C).
 * HOW: Clears F8, so that the steps after it are carried out in any case.
 * WAITS: no.
 * Entry: nothing. Exit: true.
 */
bool BattleAskAlways(void)
{
    wr8(states_held_1, 0);
    return true;
}

/*
 * @routine C2:1D26 BattleAnswerTurnedRound
 * WHAT IT DOES: Turns an answer round.
 * HOW: Turns the carry into bit 0, flips it and turns it back.
 * WAITS: no.
 * Entry: a, which leaves no trace; answer. Exit: the other answer.
 */
bool BattleAnswerTurnedRound(u8 a, bool answer)
{
    (void)a;
    BattleAskNothing();
    return !answer;
}

/*
 * @routine C2:1D2C BattleAskNothing
 * WHAT IT DOES: Nothing: the questions that have no meaning, and a shared return.
 * HOW: Returns.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleAskNothing(void)
{
}

/*
 * @routine C2:1D2D BattleScriptBitOfNumber
 * WHAT IT DOES: Makes the value that has one bit set, bit 0 for number 0.
 * HOW: Turns a carry through an 8-bit value, number + 1 times; from 8 on it comes round
 * with a 0 between. The question about states comes in with a 16-bit A, and then it is a
 * 16-bit value with room for all sixteen.
 * WAITS: no.
 * Entry: number of the bit. Exit: the value.
 */
u16 BattleScriptBitOfNumber(u8 number)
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

u16 BattleScriptBitOfNumber_a16(u8 number)
{
    u16 bits = 0;
    bool carry = true;

    do {
        bool out = (bits & 0x8000) != 0;

        bits = (u16)(bits << 1 | carry);
        carry = out;
        number--;
    } while (!(number & 0x80));
    return bits;
}

/*
 * @routine C2:1D34 BattleAskAnybody
 * WHAT IT DOES: Is anybody of those named there ($17)? The questions about battlers begin with it.
 * HOW: The first value names them as C2:1F25 reads it. They go to FC, and the last of them
 * is the one to look at. For the monster itself ($36) the characters' half of FC is then
 * emptied; the original does it twice, where the monsters' half may have been meant.
 * WAITS: no.
 * Entry: monster. Exit: a the first value, y the one to look at, c the answer.
 */
struct r_a8_y8_c BattleAskAnybody(u8 monster)
{
    enum { ITSELF = 0x36 };
    u8 whom = rd8(script_step + 2);
    bool found = BattleScriptTargets(whom, monster, true);
    u8 who = monster;

    if (found) {
        u16 marks = rd16(act_targets);

        wr16(states_to_set_1, marks);
        who = BattleSlotOfBit(marks);
    }
    if (whom == ITSELF) {
        wr8(states_to_set_1, 0);
        wr8(states_to_set_1, 0);
    }
    return (struct r_a8_y8_c){ whom, who, found };
}

/*
 * @routine C2:1DEE BattleNameItselfIfNone
 * WHAT IT DOES: Names the monster itself where a question names no monster.
 * HOW: An empty 3A2E gets the monster's bit.
 * WAITS: no.
 * Entry: monster. Exit: nothing.
 */
void BattleNameItselfIfNone(u8 monster)
{
    if (rd8(script_step + 2) == 0) {
        wr8(script_step + 2, rd8(battler_bit + 1 + monster));
    }
}
