/* status_guards.c: which bad states a battler can take at all. */
#include "battle/battle_flow.h"
#include "battle/battle_rules.h"

/*
 * @routine C2:2650 BattleSetDeathAndPoisonGuards
 * WHAT IT DOES: Sorts out the guards against sudden death and poison.
 * HOW: One who is guarded against wounds gets the mark against deadly blows instead, so that he can still fall. One who
 * takes nothing from poison as an element cannot be poisoned.
 */
void BattleSetDeathAndPoisonGuards(u8 battler)
{
    Fighter *fighter = &fighters[battler];

    fighter_marks[battler] &= (u16)~MARK_SAFE_FROM_DEATH;
    if (!(fighter->open_states & STATE_WOUND)) {
        fighter->open_states |= STATE_WOUND;
        fighter_marks[battler] |= MARK_SAFE_FROM_DEATH;
    }
    if (fighter->immune & ELEMENT_POISON) {
        fighter->open_states &= ~STATE_POISON;
    }
}

/* Of two states that push each other out, both are closed when one of them is. */
static States close_pair(States open, States pair)
{
    return (open & pair) == pair ? open : open & ~pair;
}

/*
 * @routine C2:2675 BattleSetPairedGuards
 * WHAT IT DOES: Closes the states that a battler has for good, and those that would undo them. Morph is closed too when
 * the battle's rules say that it lasts.
 */
void BattleSetPairedGuards(u8 battler)
{
    const States can_be_for_good = STATE_MUTE | STATE_BERSERK | STATE_MUDDLE | STATE_SEIZURE | STATE_REGEN | STATE_SLOW
        | STATE_HASTE | STATE_SHELL | STATE_SAFE | STATE_REFLECT | STATE_FLOAT;
    States open = fighters[battler].open_states;

    if (script_variables[VARIABLE_RULES] & RULE_MORPH_LASTS) {
        open &= ~STATE_MORPH;
    }
    open &= ~(battlers[battler].lasting_states & can_be_for_good);
    open = close_pair(open, STATE_SEIZURE | STATE_REGEN);
    open = close_pair(open, STATE_SLOW | STATE_HASTE);
    fighters[battler].open_states = open;
}

/*
 * @routine C2:26C9 BattleSetAllPairedGuards
 * WHAT IT DOES: Does the paired guards for all ten battlers.
 */
void BattleSetAllPairedGuards(void)
{
    for (u8 battler = 0; battler < BATTLERS; battler++) {
        BattleSetPairedGuards(battler);
    }
}
