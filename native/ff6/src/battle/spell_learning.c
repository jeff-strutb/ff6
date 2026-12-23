/* spell_learning.c: learning magic from gear and espers after a battle. */
#include "battle/battle_flow.h"
#include "data/menu_items_tables.h"

/*
 * @routine C2:604B BattleLearnSpell
 * WHAT IT DOES: Brings a spell nearer to being known by the magic points won.
 * HOW: At 100 it is marked as just learnt.
 */
static void learn_spell(u8 character, u8 spell, u8 rate)
{
    enum { FULLY = 100 };
    u8 *progress = &game.spells[character][spell];
    int reached = *progress + rate * winnings.magic_points;

    if (rate == 0 || *progress == SPELL_LEARNT) {
        return;
    }
    *progress = reached >= FULLY ? SPELL_JUST_LEARNT : (u8)reached;
    if (winnings.party_learns) {
        winnings.points_count = true;
    }
}

/*
 * @routine C2:5FEF BattleLearnFromGear
 * WHAT IT DOES: Lets a member learn from what he wears, and wears the curse off the shield.
 * HOW: The cursed shield counts the battles won with it; with the 256th it turns into the one it was.
 */
void BattleLearnFromGear(u8 member)
{
    enum { ITEM_CURSED_SHIELD = 0x66, ITEM_SHIELD_FREED = 0x67 };
    Character *character = member_character(member);

    for (int place = 0; place < GEAR_PLACES; place++) {
        u16 item = character->gear[place];

        if (item == NOTHING) {
            continue;
        }
        if (item == ITEM_CURSED_SHIELD) {
            script_variables[VARIABLE_CURSED_SHIELD]++;
            if (script_variables[VARIABLE_CURSED_SHIELD] == 0) {
                winnings.curse_broken = true;
                item = ITEM_SHIELD_FREED;
                character->gear[place] = item;
            }
        }
        learn_spell(battlers[member].character, item_records[item].learn_spell, item_records[item].learn_rate);
    }
}

/*
 * @routine C2:602A BattleLearnFromEsper
 * WHAT IT DOES: Lets a member learn from the esper he wears.
 */
void BattleLearnFromEsper(u8 member)
{
    u8 esper = member_character(member)->esper;

    if (esper == NOTHING) {
        return;
    }
    for (int n = 0; n < ESPER_LESSONS; n++) {
        u8 spell = esper_records[esper].lessons[n].spell;

        if (spell != NOTHING) {
            learn_spell(battlers[member].character, spell, esper_records[esper].lessons[n].rate);
        }
    }
}

/*
 * @routine C2:6133 BattleLearnedSpellsTell
 * WHAT IT DOES: Tells which spells a character has just learnt, from the last to the first; from then on they are
 * known. message_values[1] is the member.
 */
Flow BattleLearnedSpellsTell(u8 character)
{
    enum { LOOKING, TELLING };
    struct { u8 seen; } *k;             /* how many of the spells have been looked at */
    FlowStep *step = FLOW_ENTER(k);

    for (;;) {
        if (step->at == LOOKING) {
            u8 spell;

            if (k->seen == SPELLS) {
                return flow_done();
            }
            k->seen++;
            spell = (u8)(SPELLS - k->seen);
            if (game.spells[character][spell] != SPELL_JUST_LEARNT) {
                continue;
            }
            game.spells[character][spell] = SPELL_LEARNT;
            message_values[0] = spell;
            step->at = TELLING;
        }
        if (BattleSayLine(LINE_SPELL) == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        step->at = LOOKING;
    }
}
