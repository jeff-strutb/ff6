/* item_effects.c: using or throwing an item: its record turned into an attack, and what each tool adds. */
#include "battle/battle_commands.h"
#include "battle/battle_rules.h"
#include "data/menu_items_tables.h"

/* What an item does that is used and not thrown. One that gives magic points heals whatever else its record says. */
static void use_item(const ItemRecord *record)
{
    attack.flags_1 &= (u8)~ATTACK_PHYSICAL;
    if (record->effect != NO_ITEM_EFFECT) {
        attack.effect = EFFECT_OF_ITEMS + record->effect;
    }
    attack.states = record->states_used;
    if (record->use_flags & ITEM_USE_SHARES) {
        attack.flags_3 |= ATTACK_BY_FRACTION;
    }
    if (record->use_flags & ITEM_USE_CURES) {
        attack.flags_3 |= ATTACK_CLEARS_STATES;
    }
    if (record->use_flags & ITEM_USE_MP) {
        attack.flags_2 |= ATTACK_ON_MP;
    }
    if (record->use_flags & (ITEM_USE_MP | ITEM_USE_HP)) {
        attack.flags_3 |= ATTACK_HEALS;
    }
    if (record->use_flags & ITEM_USE_ON_UNDEAD) {
        attack.flags_1 |= ATTACK_TURNED_BY_UNDEAD;
    }
    if (attack.states & STATE_WOUND) {
        attack.flags_1 |= ATTACK_ON_FALLEN | ATTACK_TURNED_BY_UNDEAD;
    }
}

/*
 * @routine C2:2B2A BattleToolConfuse
 * WHAT IT DOES: The first tool: muddles.
 */
static void BattleToolConfuse(void)
{
    attack.states |= STATE_MUDDLE;
}

/*
 * @routine C2:2B4D BattleToolPierce
 * WHAT IT DOES: The blow takes no notice of defence.
 */
static void BattleToolPierce(void)
{
    attack.flags_1 |= ATTACK_IGNORES_DEFENCE;
}

/*
 * @routine C2:2B30 BattleToolSaw
 * WHAT IT DOES: One time in four the saw kills at a stroke, unless the target's stamina wards it off, and is shown in
 * another way. Else it cuts through defence.
 */
static void BattleToolSaw(void)
{
    enum { SHOWN_DEADLY_SAW = 8 };

    if ((BattleRandomByte() & 3) == 0) {
        act_shown_number = SHOWN_DEADLY_SAW;
        attack.power = 0;
        attack.states |= STATE_WOUND;
        attack.flags_3 = ATTACK_BY_STAMINA;
        attack.flags_1 |= ATTACK_KILLS;
    }
    BattleToolPierce();
}

/*
 * @routine C2:2B53 BattleToolWeakness
 * WHAT IT DOES: Gives the target a new weakness.
 */
static void BattleToolWeakness(void)
{
    attack.effect = EFFECT_ADD_WEAKNESS;
}

/*
 * @routine C2:2B57 BattleToolAnchor
 * WHAT IT DOES: The target will fall apart when it next moves.
 */
static void BattleToolAnchor(void)
{
    attack.effect = EFFECT_DOOM;
}

/*
 * @routine C2:2B5D BattleToolSpread
 * WHAT IT DOES: The blow is not made weaker by having many targets.
 */
static void BattleToolSpread(void)
{
    attack.flags_1 |= ATTACK_NOT_SHARED;
}

/* What each tool adds. The second and the third work by their record alone. */
static void tool_add(u16 item)
{
    enum { TOOL_CONFUSES = 0xA3, TOOL_SAW = 0xA6, TOOL_WEAKENS, TOOL_PIERCES, TOOL_DOOMS, TOOL_SPREADS };

    switch (item) {
    case TOOL_CONFUSES: BattleToolConfuse(); break;
    case TOOL_SAW: BattleToolSaw(); break;
    case TOOL_WEAKENS: BattleToolWeakness(); break;
    case TOOL_PIERCES: BattleToolPierce(); break;
    case TOOL_DOOMS: BattleToolAnchor(); break;
    case TOOL_SPREADS: BattleToolSpread(); break;
    default: break;
    }
}

/*
 * @routine C2:2A37 BattleItemAsAttack
 * WHAT IT DOES: Makes an attack out of an item that is used, thrown or worked as a tool.
 * HOW: Thrown, it is a physical blow with the thrower's strength. Used, it gives what its record says. Both are sure
 * and go past defence; only a tool can miss, and meets defence unless it is one that does not. Two scrolls add a state
 * each, thrown as well.
 */
void BattleItemAsAttack(u16 item, u8 user, bool thrown)
{
    enum { ITEM_VANISH_SCROLL = 0xAE, ITEM_IMAGE_SCROLL = 0xAF };
    const ItemRecord *record = &item_records[item];

    attack = (Attack){
        .flags_1 = ATTACK_PHYSICAL | ATTACK_IGNORES_DEFENCE,
        .flags_2 = ATTACK_NOT_REFLECTED | ATTACK_FINDS_OTHERS,
        .flags_3 = ATTACK_NEVER_MISSES,
        .power = record->power,
        .element = record->element,
        .strength = attack.strength
    };
    if (thrown) {
        attack.stat = fighters[user].strength;
        BattleTakeAttackerLevel(user);
    } else {
        use_item(record);
    }
    if (item == ITEM_VANISH_SCROLL) {
        attack.states |= STATE_VANISH;
    } else if (item == ITEM_IMAGE_SCROLL) {
        attack.states |= STATE_IMAGE;
    }
    if (record->kind == ITEM_TOOL) {
        attack.flags_1 &= (u8)~ATTACK_IGNORES_DEFENCE;
        attack.flags_3 &= (u8)~ATTACK_NEVER_MISSES;
        attack.hit_rate = record->hit_rate;
        tool_add(item);
    }
}
