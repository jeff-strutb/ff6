/* Each party member's spell list in battle: which spells stay, what they cost, which are dimmed. */
#include "ff6.h"

/*
 * A member's list has 79 entries of 4 bytes: the spell, a flag byte whose top bit dims
 * it, whom it is aimed at, and its cost. Entry 0 is the summons, 1 to 54 are magic, 55
 * to 78 lore. $F2 points at the entries' spells and $F4 at their costs.
 */
enum { ENTRY_BYTES = 4, LAST_ENTRY = 78, FIRST_LORE = 55, NOTHING = 0xFF };

static u32 through(u32 pointer, u16 offset)
{
    return AT(0x7E, rd16(pointer)) + offset;
}

/*
 * @routine C2:568D BattleSpellListBuild
 * WHAT IT DOES: Fits the common spell list to one party member: puts the summons in,
 * takes out what the member cannot cast, and works out the costs.
 * HOW: The esper worn gives entry 0 its target and cost and is also noted at $3344. Then
 * an index into the table at C2:575D says how the other entries are judged: 0 for actor
 * 12 keeps them all, 2 for the actors above him drops them all, 4 for the others keeps
 * the lores and the magic the member knows, by the member's 54 learning bytes, which $F0
 * points at. The entries are gone through from the last to the first by the routines
 * that follow. The esper's cost is halved or set to 1 by the same relics as a spell's.
 * WAITS: no.
 * Entry: x the member's slot times 2. Exit: nothing.
 */
void BattleSpellListBuild(u8 x)
{
    enum { KEEP_ALL = 0, DROP_ALL = 2, KEEP_KNOWN = 4, KNOWS_ALL = 12, SPELLS = 54 };
    u16 list, judge;
    u8 slot = x, esper, actor;

    wr8(states_held_1, rd8(damage_relics + 1 + slot));
    wr8(states_to_clear_2, 0);
    list = rd16(member_spell_list + slot);
    wr16(battle_scratch_3, list);
    wr16(states_to_clear_1, (u16)(list + 3));

    esper = rd8(character_esper + rd16(member_record + slot));
    wr8(states_to_clear_2 + 1, esper);
    if (!(esper & 0x80)) {
        u16 aim_and_cost;

        wr8(member_esper + slot, esper);
        list = rd16(battle_scratch_3);
        wr8(battle_work_ram + list, esper);
        aim_and_cost = BattleSpellAimAndCost((u8)(esper + 0x36));
        wr8(battle_work_ram + 2 + list, LO(aim_and_cost));
        wr8(member_esper_aim + slot, LO(aim_and_cost));
        wr8(battle_work_ram + 3 + list, BattleSpellCostByRelic(HI(aim_and_cost)));
    }

    actor = rd8(battler_character + slot);
    if (actor == KNOWS_ALL) {
        judge = KEEP_ALL;
    } else if (actor > KNOWS_ALL) {
        judge = DROP_ALL;
    } else {
        judge = KEEP_KNOWN;
        wr16(battle_scratch_2, (u16)(BattleMultiplyBytes(W(actor, SPELLS)) + 0x1A6E));
    }
    BattleSpellListJudgeEntry(judge, LAST_ENTRY * ENTRY_BYTES, slot);
}

/*
 * @routine C2:56E9 BattleSpellListJudgeEntry
 * WHAT IT DOES: Decides whether one entry of a member's spell list stays.
 * HOW: An empty entry is cleared; any other goes to the way of judging chosen for the
 * member, with the carry set for a lore.
 * WAITS: no.
 * Entry: x the way of judging, y the entry's offset, s1 the member's slot times 2. Exit:
 * nothing.
 */
void BattleSpellListJudgeEntry(u16 x, u16 y, u8 s1)
{
    u8 spell = rd8(through(battle_scratch_3, y));

    if (spell == NOTHING) {
        BattleSpellListDropEntry(x, y, s1);
        return;
    }
    BattleSpellListJudgeTable(x, spell, x, y, y >= FIRST_LORE * ENTRY_BYTES, s1);
}

/*
 * @routine C2:56F6 BattleSpellListNextEntry
 * WHAT IT DOES: Goes on to the entry before this one; after entry 1 it notes how many
 * spells the member has.
 * HOW: Entry 0, the summons, is not judged.
 * WAITS: no.
 * Entry: x the way of judging, y the entry's offset, s1 the member's slot times 2. Exit:
 * nothing.
 */
void BattleSpellListNextEntry(u16 x, u16 y, u8 s1)
{
    y = (u16)(y - ENTRY_BYTES);
    if (y != 0) {
        BattleSpellListJudgeEntry(x, y, s1);
        return;
    }
    wr8(member_spells_known + s1, rd8(states_to_clear_2));
}

/*
 * @routine C2:5704 BattleSpellListKeepIfKnown
 * WHAT IT DOES: Keeps the entry if it is a lore or a spell the member has learned.
 * HOW: A learned spell's byte among the 54 at $F0 is $FF; below that it is how far the
 * learning has come.
 * WAITS: no.
 * Entry: a the spell, x the way of judging, y the entry's offset, c set for a lore, s1
 * the member's slot times 2. Exit: nothing.
 */
void BattleSpellListKeepIfKnown(u16 a, u16 x, u16 y, bool c, u8 s1)
{
    if (c) {
        BattleSpellListKeepEntry(x, y, c, s1);
        return;
    }
    if (rd8(through(battle_scratch_2, a)) == 0xFF) {
        BattleSpellListKeepEntry(x, y, c, s1);
        return;
    }
    BattleSpellListDropEntry(x, y, s1);
}

/*
 * @routine C2:570E BattleSpellListDropEntry
 * WHAT IT DOES: Empties the entry.
 * HOW: Cost 0, spell $FF; then the next entry.
 * WAITS: no.
 * Entry: x the way of judging, y the entry's offset, s1 the member's slot times 2. Exit:
 * nothing.
 */
void BattleSpellListDropEntry(u16 x, u16 y, u8 s1)
{
    wr8(through(states_to_clear_1, y), 0);
    wr8(through(battle_scratch_3, y), NOTHING);
    BattleSpellListNextEntry(x, y, s1);
}

/*
 * @routine C2:5716 BattleSpellListKeepEntry
 * WHAT IT DOES: Keeps the entry and gives it the cost this member pays.
 * HOW: Counts it at $F6 unless it is a lore; then the next entry.
 * WAITS: no.
 * Entry: x the way of judging, y the entry's offset, c set for a lore, s1 the member's slot
 * times 2. Exit: nothing.
 */
void BattleSpellListKeepEntry(u16 x, u16 y, bool c, u8 s1)
{
    u8 cost;

    if (!c) {
        inc8(states_to_clear_2);
    }
    cost = rd8(through(states_to_clear_1, y));
    cost = BattleSpellCostByRelic(cost);
    wr8(through(states_to_clear_1, y), cost);
    BattleSpellListNextEntry(x, y, s1);
}

/*
 * @routine C2:5723 BattleSpellAimAndCost
 * WHAT IT DOES: Looks up whom a spell is aimed at and what it costs.
 * HOW: The first and the sixth of the spell's 14 bytes at C4:6AC0.
 * WAITS: no.
 * Entry: a the spell. Exit: the aim in the low byte, the cost in the
 * high.
 */
u16 BattleSpellAimAndCost(u8 a)
{
    u16 record = BattleMultiplyBytes(W(a, 14));
    u8 cost = rd8(attack_cost + record);
    u8 aim = rd8(attack_records + record);

    return W(cost, aim);
}

/*
 * @routine C2:5736 BattleSpellCostByRelic
 * WHAT IT DOES: Works out what a spell costs a member with cost-saving relics.
 * HOW: Bit 5 of $F8 halves the cost, rounding up; bit 6 makes it 1. A cost of 255 halved
 * wraps to 0.
 * WAITS: no.
 * Entry: a the cost. Exit: the cost to pay.
 */
u8 BattleSpellCostByRelic(u8 a)
{
    u8 cost = a;
    u8 relics = rd8(states_held_1);

    if (relics & 0x20) {
        cost = (u8)((u8)(cost + 1) >> 1);
    }
    if (relics & 0x40) {
        cost = 1;
    }
    return cost;
}

/* Shifts a flag into the top of a byte of memory; the byte's old bits move down. */
static void push_top_bit(u32 place, bool flag)
{
    u8 old = rd8(place);

    wr8(place, (u8)(flag << 7 | old >> 1));
}

/*
 * @routine C2:5763 BattleSpellListDim
 * WHAT IT DOES: Marks which entries of a party member's spell list cannot be cast now.
 * HOW: $3A4C becomes the magic points plus 1, at most 255, and bit 7 of $EF says whether
 * the member is an imp. The answer for each entry is shifted into the top of its flag
 * byte. The summons are also out if this member has used them already.
 * WAITS: no.
 * Entry: x the slot times 2, monsters are left alone. Exit: nothing.
 */
void BattleSpellListDim(u8 x)
{
    bool dim = true;
    u8 enough, member;
    u16 entry;
    int left;

    if (x >= 8) {
        return;
    }
    enough = 0xFF;
    if (rd8(fighter_mp + 1 + x) == 0) {
        u8 points = rd8(fighter_mp + x);
        if (points != 0xFF) {
            enough = (u8)(points + 1);
        }
    }
    wr8(act_mp_cost, enough);
    wr8(battle_scratch_1 + 1, (u8)(rd8(fighter_states_1 + x) << 2));

    member = rd8(battler_bit + x);
    entry = rd16(member_spell_list + x);
    if (!(rd8(summons_used) & member)) {
        dim = BattleSpellCannotCast(entry);
    }
    push_top_bit(battle_work_ram + 1 + entry, dim);
    for (left = LAST_ENTRY; left > 0; left--) {
        entry = (u16)(entry + ENTRY_BYTES);
        dim = BattleSpellCannotCast(entry);
        push_top_bit(battle_work_ram + 1 + entry, dim);
    }
}

/*
 * @routine C2:57AA BattleSpellCannotCast
 * WHAT IT DOES: Tells whether an entry of a spell list cannot be cast now.
 * HOW: An empty entry cannot. An imp can cast nothing but spell $23. The rest is whether
 * the cost is below $3A4C, the magic points plus 1.
 * WAITS: no.
 * Entry: x the entry's address in bank $7E. Exit: c set if it cannot be cast.
 */
bool BattleSpellCannotCast(u16 x)
{
    enum { IMP_SPELL = 0x23 };
    u8 spell = rd8(battle_work_ram + x);
    u8 cost;

    if (spell & 0x80) {
        return true;
    }
    if ((rd8(battle_scratch_1 + 1) & 0x80) && spell != IMP_SPELL) {
        return true;
    }
    cost = rd8(battle_work_ram + 3 + x);
    return cost >= rd8(act_mp_cost);
}
