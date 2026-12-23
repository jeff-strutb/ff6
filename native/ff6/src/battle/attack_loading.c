/* attack_loading.c: brings in the attack behind a command: its figures, how it is aimed, the item it uses. */
#include "battle/battle_rules.h"
#include "data/menu_items_tables.h"

Attack attack;
u16 item_used;
u8 act_aim;
u8 act_aim_rules;

/*
 * @routine C2:2966 BattleCopyAttackRecord
 * WHAT IT DOES: Makes an attack the one the battle works on.
 */
void BattleCopyAttackRecord(u16 number)
{
    const AttackRecord *record = &attack_records[number];

    attack.aim = record->aim;
    attack.element = record->element;
    attack.flags_1 = record->flags_1;
    attack.flags_2 = record->flags_2;
    attack.flags_3 = record->flags_3;
    attack.flags_4 = record->flags_4;
    attack.mp_cost = record->mp_cost;
    attack.power = record->power;
    attack.hit_rate = record->hit_rate;
    attack.effect = record->effect;
    attack.states = record->states;
}

/*
 * @routine C2:2754 BattleLoadAttackAim
 * WHAT IT DOES: Loads an attack and the way it is aimed: the command's own way, or the attack's when the command leaves
 * it to that. Three of the attack's flags add rules for its targets.
 */
static void BattleLoadAttackAim(u16 number)
{
    BattleCopyAttackRecord(number);
    if (act_aim == AIM_OF_ITS_ATTACK) {
        act_aim = attack.aim;
    }
    if (attack.flags_1 & ATTACK_ON_FALLEN) {
        act_aim_rules |= AIM_RULE_FALLEN;
    }
    if (attack.flags_1 & ATTACK_AIMS_AFRESH) {
        act_aim_rules |= AIM_RULE_AFRESH;
    }
    if (attack.flags_1 & ATTACK_NOT_AT_PARTY) {
        act_aim_rules |= AIM_RULE_NOT_PARTY;
    }
}

/*
 * @routine C2:2752 BattleLoadPlainAttack
 * WHAT IT DOES: For commands with no attack of their own: the bare blow.
 */
static void BattleLoadPlainAttack(void)
{
    enum { BARE_BLOW = 0xEE };

    BattleLoadAttackAim(BARE_BLOW);
}

/*
 * @routine C2:274D BattleLoadSpell
 * WHAT IT DOES: For magic and everything else that is an attack by number. The number is kept for those who answer it.
 */
static void BattleLoadSpell(u16 number)
{
    attack_used = number;
    BattleLoadAttackAim(number);
}

/* Whether an item may be used on the fallen: one that does something about wounds, stone or zombies. Gear and tools do
   nothing of the kind by themselves; a spell cast from gear brings its own rule. */
static bool works_on_fallen(const ItemRecord *record)
{
    return record->kind == ITEM_FOR_USE
        && (record->states_used & (STATE_WOUND | STATE_PETRIFY | STATE_ZOMBIE)) != 0;
}

/*
 * @routine C2:271A BattleLoadItemAim
 * WHAT IT DOES: Notes the item being used, and how it is aimed.
 */
static void BattleLoadItemAim(u16 item)
{
    item_used = item;
    act_aim = item_records[item].aim;
    if (!works_on_fallen(&item_records[item])) {
        act_aim_rules &= (u8)~AIM_RULE_FALLEN;
    }
}

/*
 * @routine C2:273C BattleLoadItem
 * WHAT IT DOES: Gear that holds a spell casts it, and some of it is not used up by that. Potions and the like have no
 * attack of their own. True for those.
 */
static bool BattleLoadItem(u16 item)
{
    enum { FIRST_POTION = 0xE6 };

    BattleLoadItemAim(item);
    if (item >= FIRST_POTION && item < FIRST_NEW_ITEM) {
        return true;
    }
    if (!item_records[item].used_up_by_spell) {
        battle_marks.item_kept = true;
    }
    BattleLoadSpell(item_records[item].spell);
    return false;
}

/*
 * @routine C2:2708 BattleLoadTool
 * WHAT IT DOES: Some tools are really attacks, the rest work as items. True for those.
 */
static bool BattleLoadTool(u16 tool)
{
    for (int n = TOOL_ATTACKS - 1; n >= 0; n--) {
        if (tool == tool_attacks[n].item) {
            BattleLoadSpell(tool_attacks[n].attack);
            return false;
        }
    }
    BattleLoadItemAim(tool);
    return true;
}

/*
 * @routine C2:26D3 BattleLoadCommand
 * WHAT IT DOES: Loads what a battle command does: how it may be aimed and the attack it stands for. True when there is
 * no attack yet, for an item or tool that works by itself.
 * HOW: A command that is not the players' takes the bare blow, aimed at the other side.
 */
bool BattleLoadCommand(u8 command, u16 what)
{
    CommandLoader loader = LOAD_PLAIN;

    act_aim_rules = 0;
    act_aim = AIM_OTHER_SIDE;
    if (command < COMMAND_LOADS) {
        act_aim_rules = command_loads[command].rules;
        act_aim = command_data[command].aim;
        loader = command_loads[command].loader;
    }
    switch (loader) {
    case LOAD_ITEM:
        return BattleLoadItem(what);
    case LOAD_TOOL:
        return BattleLoadTool(what);
    case LOAD_ATTACK:
        BattleLoadSpell(what);
        return false;
    case LOAD_PLAIN:
        break;
    }
    BattleLoadPlainAttack();
    return false;
}

/*
 * @routine C2:298D BattleLoadBareAttack
 * WHAT IT DOES: Loads a command, then strips it: sure to hit, no special effect, no level or strength.
 */
void BattleLoadBareAttack(u8 command, u16 what)
{
    BattleLoadCommand(command, what);
    attack.flags_3 |= ATTACK_NEVER_MISSES;
    attack.effect = EFFECT_NONE;
    attack.level = 0;
    attack.stat = 0;
}

/*
 * @routine C2:298A BattleLoadBareCommand
 * WHAT IT DOES: Loads the command now being carried out as one without power of its own.
 */
void BattleLoadBareCommand(u16 what)
{
    BattleLoadBareAttack(command_given.command, what);
}
