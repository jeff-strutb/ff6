/* attack_memory.c: what battlers remember of who struck them and with what, and what Strago learns from it. */
#include "battle/battle_flow.h"
#include "battle/battle_rules.h"

u8 lores_seen[3];

/*
 * @routine C2:361B BattleRememberAttacker
 * WHAT IT DOES: Notes who attacked a battler last in this act; if somebody is noted already, a coin decides between
 * them.
 */
void BattleRememberAttacker(u8 attacker, u8 target)
{
    if (last_hit[target].in_this_act && !BattleTossCoin()) {
        return;
    }
    last_hit[target] = (LastHit){ .by = attacker, .in_this_act = true };
}

/*
 * @routine C2:362F BattleRememberAttackerIfNone
 * WHAT IT DOES: Notes who attacked a battler, unless somebody of this act is noted already. Noted as not of this act it
 * is only a hint, which a later one replaces.
 */
void BattleRememberAttackerIfNone(u8 attacker, u8 target, bool in_this_act)
{
    if (!last_hit[target].in_this_act) {
        last_hit[target] = (LastHit){ .by = attacker, .in_this_act = in_this_act };
    }
}

/*
 * @routine C2:35E3 BattleRememberAttack
 * WHAT IT DOES: Writes down for a target who attacked him and how, for scripts that answer attacks: the command, the
 * attack and the item if there were any, the element, each with the one who did it.
 */
void BattleRememberAttack(u8 attacker, u8 target)
{
    Suffered *suffered = &fighters[target].suffered;

    BattleRememberAttacker(attacker, target);
    attacked_by[target] = attacker;
    suffered_command[target] = command_given.command;
    if (attack_used != NOTHING) {
        suffered->attack = attack_used;
        suffered->attack_by = attacker;
    }
    if (item_used != NOTHING) {
        suffered->item = item_used;
        suffered->item_by = attacker;
    }
    suffered->element = attack.element;
    suffered->element_by = attacker;
}

/*
 * @routine C2:36D6 BattleStragoSeesLore
 * WHAT IT DOES: Lets Strago learn a lore he has just seen used.
 * HOW: The attack must be one that can be learnt, and he must be there and able to see and think. Those not known yet
 * are noted, and the end of the battle works through them.
 */
void BattleStragoSeesLore(void)
{
    enum { FIRST_LORE = 0x8B };
    const States cannot_learn = STATE_DARK | STATE_ZOMBIE | STATE_PETRIFY | STATE_WOUND | STATE_BERSERK | STATE_MUDDLE
        | STATE_SLEEP | STATE_STOP | STATE_RAGE | STATE_FREEZE | STATE_HIDDEN;
    u8 strago = member_of_character[CHARACTER_STRAGO];
    int lore = act_shown_number - FIRST_LORE;

    if (!(attack.flags_2 & ATTACK_CAN_BE_LEARNT)) {
        return;
    }
    if (strago == NOBODY || !BattleStatusNoneOf(strago, cannot_learn)) {
        return;
    }
    if (lore >= 0 && lore < LORES && !bit_get(game.lores, lore)) {
        bit_put(lores_seen, lore, true);
    }
}

/*
 * @routine C2:3852 BattleMarkDead
 * WHAT IT DOES: Marks a battler to be wounded when the states are next put in force, and notes him as another's
 * attacker if that one has none.
 */
void BattleMarkDead(u8 battler, u8 noted_on, bool in_this_act)
{
    BattleRememberAttackerIfNone(battler, noted_on, in_this_act);
    fighters[battler].states_to_set |= STATE_WOUND;
}

/*
 * @routine C2:384A BattleTakeOutOfFight
 * WHAT IT DOES: Marks a battler to be hidden and to die.
 */
void BattleTakeOutOfFight(u8 battler, u8 noted_on, bool in_this_act)
{
    fighters[battler].states_to_set |= STATE_HIDDEN;
    BattleMarkDead(battler, noted_on, in_this_act);
}
