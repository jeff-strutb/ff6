/* spell_menu_list.c: each member's spell list in battle: which spells stay, what they cost, which are dimmed. */
#include "battle/battle_flow.h"
#include "battle/battle_rules.h"
#include "data/battle_rules_tables.h"

/*
 * @routine C2:5723 BattleSpellAimAndCost
 * WHAT IT DOES: Looks up whom an attack is aimed at and what it costs.
 */
SpellCost BattleSpellAimAndCost(u16 attack)
{
    return (SpellCost){ .aim = attack_records[attack].aim, .mp_cost = attack_records[attack].mp_cost };
}

/*
 * @routine C2:5736 BattleSpellCostByRelic
 * WHAT IT DOES: What a spell costs a member with his relics: with one of them half, rounded up, with another 1.
 */
static u8 cost_with_relics(u8 member, u8 cost)
{
    if (fighters[member].skill_relics & RELIC_ONE_MP) {
        return 1;
    }
    if (fighters[member].skill_relics & RELIC_HALF_MP) {
        return (u8)((cost + 1) / 2);
    }
    return cost;
}

/* When Kefka is played nobody is with him but Terra, and he has Locke's row. */
const u8 *BattleSpellsOf(u8 character)
{
    enum { KEFKAS_ROW = 1 };

    if (character == CHARACTER_KEFKA) {
        return game.spells[KEFKAS_ROW];
    }
    return character < MAGIC_USERS ? game.spells[character] : NULL;
}

/*
 * @routine C2:56E9 BattleSpellListJudgeEntry
 * @routine C2:5704 BattleSpellListKeepIfKnown
 * WHAT IT DOES: Whether an entry stays in a member's list.
 * HOW: Gogo keeps all that anybody in the party knows, and the guests after him nothing. The others keep the lores and
 * the spells they have learnt.
 */
static bool entry_stays(u8 character, u8 spell, bool is_lore)
{
    const u8 *spells = BattleSpellsOf(character);

    if (spell == NOTHING || (spells == NULL && character != CHARACTER_GOGO)) {
        return false;
    }
    return character == CHARACTER_GOGO || is_lore || spells[spell] == SPELL_LEARNT;
}

/*
 * @routine C2:568D BattleSpellListBuild
 * @routine C2:56F6 BattleSpellListNextEntry
 * @routine C2:570E BattleSpellListDropEntry
 * @routine C2:5716 BattleSpellListKeepEntry
 * WHAT IT DOES: Fits the common spell list to one member: puts his esper in, takes out what he cannot cast, works out
 * the costs, and counts his spells.
 */
void BattleSpellListBuild(u8 member)
{
    SpellListEntry *list = member_spell_lists[member];
    u8 esper = member_character(member)->esper;

    if (esper != NOTHING) {
        SpellCost summon = BattleSpellAimAndCost(attack_of_esper(esper));

        member_esper[member] = esper;
        battlers[member].esper_aim = summon.aim;
        list[SPELL_LIST_SUMMON].spell = esper;
        list[SPELL_LIST_SUMMON].aim = summon.aim;
        list[SPELL_LIST_SUMMON].cost = cost_with_relics(member, summon.mp_cost);
    }

    member_spells_known[member] = 0;
    for (int n = SPELL_LIST_SPELLS; n < SPELL_LIST_ENTRIES; n++) {
        bool is_lore = n >= SPELL_LIST_LORES;

        if (!entry_stays(battlers[member].character, list[n].spell, is_lore)) {
            list[n].spell = NOTHING;
            list[n].cost = 0;
            continue;
        }
        list[n].cost = cost_with_relics(member, list[n].cost);
        if (!is_lore) {
            member_spells_known[member]++;
        }
    }
}

/*
 * @routine C2:5763 BattleSpellListDim
 * @routine C2:57AA BattleSpellCannotCast
 * WHAT IT DOES: Marks which entries of a member's spell list cannot be cast now. Monsters are left alone.
 * HOW: Not an empty one, nor one that costs more points than he has, nor his esper when he has called it already; and
 * an imp can cast nothing but Imp.
 */
void BattleSpellListDim(u8 battler)
{
    enum { SPELL_IMP = 0x23 };
    SpellListEntry *list;
    bool is_imp;

    if (battler >= MEMBERS) {
        return;
    }
    list = member_spell_lists[battler];
    is_imp = (fighters[battler].states & STATE_IMP) != 0;
    for (int n = 0; n < SPELL_LIST_ENTRIES; n++) {
        list[n].barred = list[n].spell == NOTHING || (is_imp && list[n].spell != SPELL_IMP)
            || list[n].cost > fighters[battler].mp;
    }
    if (summons_used >> battler & 1) {
        list[SPELL_LIST_SUMMON].barred = true;
    }
}
