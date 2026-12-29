/* attack_announce.c: the attack's order for the display, and the line that names it on the screen. */
#include "battle/battle_rules.h"
#include "battle/kefka_worldfall.h"
#include "battle/kefkas_pupil.h"
#include "data/btlgfx_targets_tables.h"

/* The order last made by BattleShowAttack, which may be written over. */
static u8 order_of_attack;              /* $3A71 */

/*
 * @routine C2:35D4 BattleAttackToEntry
 * WHAT IT DOES: The attack as it now stands, as an order for the display.
 */
static DisplayOrder BattleAttackToEntry(void)
{
    return (DisplayOrder){
        .kind = SHOW_ACT, .what = act_shown_kind, .number = act_shown_number, .detail = act_shown_detail
    };
}

/*
 * @routine C2:35AD BattleShowAttack
 * WHAT IT DOES: Adds the attack as it now stands to the orders for the display, and remembers where, so that it can be
 * written over later.
 */
void BattleShowAttack(void)
{
    order_of_attack = display_order_count;
    BattleOrderAdd(BattleAttackToEntry());
}

/*
 * @routine C2:35BE BattleRewriteShown
 * WHAT IT DOES: Puts another order in the place of the one last added by BattleShowAttack.
 */
void BattleRewriteShown(DisplayOrder order)
{
    order.points = display_orders[order_of_attack].points;
    display_orders[order_of_attack] = order;
}

/*
 * @routine C2:35BB BattleShowAttackInstead
 * WHAT IT DOES: Writes over the order last added by BattleShowAttack with the attack as it now stands.
 */
void BattleShowAttackInstead(void)
{
    BattleRewriteShown(BattleAttackToEntry());
}

/*
 * @routine C2:36A6 BattleNameOfDesperation
 * WHAT IT DOES: Names the desperate attack, and makes the attack one that cannot be dodged or warded off.
 */
static u8 BattleNameOfDesperation(void)
{
    enum { DESPERATE_ATTACK = 0x55 };

    aim_at_anyone_once = true;
    attack.flags_1 &= (u8)~ATTACK_KILLS;
    attack.flags_3 |= ATTACK_NEVER_MISSES;
    return DESPERATE_ATTACK;
}

/* An esper with more than one act: each has a name of its own among the attacks'. */
static bool summons_have_own_name(u16 attack_number)
{
    return attack_number >= ATTACK_EXCALIBUR;
}

/*
 * @routine C2:3666 BattleShowAttackName
 * @routine C2:3687 BattleNameOfAttack
 * @routine C2:368A BattleNameOfChosen
 * @routine C2:368E BattleNameOfEsper
 * @routine C2:3694 BattleNameOfCommand
 * @routine C2:3697 BattleNameOfEnemyOwnAttack
 * @routine C2:36BB BattleNameOfChosenAttack
 * WHAT IT DOES: Orders the line at the top of the screen that names the attack, once for each act.
 * HOW: The kind of name says what its number is. A desperate attack and a Blitz have their names among those of the
 * spells, a summons counts from the first esper, and an enemy's own attack goes by the enemy's number.
 */
void BattleShowAttackName(u8 attacker)
{
    DisplayOrder order = { .kind = SHOW_NAME, .what = announce_kind };

    if (act_switches.name_shown) {
        return;
    }
    act_switches.name_shown = true;
    if (BattlePupilMimics(attacker)) {
        BattleOrderAdd((DisplayOrder){ .kind = SHOW_NAME, .what = ANNOUNCE_COMMAND, .number = COMMAND_MIMIC });
        return;
    }
    switch (announce_kind) {
    case ANNOUNCE_SPELL:
    case ANNOUNCE_SWORDTECH:
        order.number = act_shown_number;
        break;
    case ANNOUNCE_ITEM:
        order.number = command_given.what;
        break;
    case ANNOUNCE_SUMMON:
        if (summons_have_own_name(act_shown_number)) {
            order.what = ANNOUNCE_SPELL;
            order.number = act_shown_number;
        } else {
            order.number = esper_of_attack(act_shown_number);
        }
        break;
    case ANNOUNCE_COMMAND:
        order.number = act_shown_kind == COMMAND_SHOCK && BattleWithGoddess() ? NAME_DRAW : act_shown_kind;
        break;
    case ANNOUNCE_SPECIAL_ATTACK:
        order = (DisplayOrder){ .kind = SHOW_MONSTERS_ATTACK, .text = rage_monster[attacker] };
        break;
    case ANNOUNCE_DESPERATION:
        order.what = ANNOUNCE_SPELL;
        order.number = BattleNameOfDesperation();
        break;
    case ANNOUNCE_BLITZ:
        order.what = ANNOUNCE_SPELL;
        order.number = command_given.what;
        break;
    case ANNOUNCE_UNUSED:
    case ANNOUNCE_NOT:
        return;
    }
    BattleOrderAdd(order);
}
