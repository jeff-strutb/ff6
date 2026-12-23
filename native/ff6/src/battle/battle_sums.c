/* battle_sums.c: the battle's sums: quotients, shares of 256, chance, and what a spell or an item does in the menu. */
#include "battle/battle_flow.h"
#include "battle/battle_rules.h"
#include "data/world_rides_tables.h"

u8 battle_random_place;

/*
 * @routine C2:474F BattleMenuSpellDamage
 * WHAT IT DOES: The strength of a spell cast from the menu.
 * HOW: One that takes a fraction of the hit points has the fraction worked out of the most the target can have, no more
 * than 9999; any other goes the way of battle.
 */
static void BattleMenuSpellDamage(u16 spell, const Character *target, u8 magic, u8 level)
{
    enum { MOST = 9999 };
    u16 points;

    BattleCopyAttackRecord(spell);
    attack.stat = magic;
    attack.level = level;
    if (!(attack.flags_3 & ATTACK_BY_FRACTION)) {
        BattlePowerOfMagic();
        return;
    }
    points = BattleAddGearBonus(target->hp_most, target->hp_bonus);
    if (points > MOST) {
        points = MOST;
    }
    attack.strength = BattleTakeSixteenths(points, attack.power);
}

/*
 * @routine C2:4778 BattleMenuItemLoad
 * WHAT IT DOES: Loads an item used from the menu.
 * HOW: As in battle, then marks the act as a physical one, so that it does not end Vanish as magic does.
 */
static void BattleMenuItemLoad(u16 item)
{
    BattleItemAsAttack(item, NOBODY, false);
    attack.flags_1 |= ATTACK_PHYSICAL;
}

/*
 * @routine C2:4730 BattleMenuWorkOutDamage
 * WHAT IT DOES: Works out for the menu what a spell or an item does to a character: hit points, and his states after
 * it.
 */
MenuActResult BattleMenuWorkOutDamage(MenuActKind kind, u16 number, const Character *target, u8 magic, u8 level)
{
    StateChanges changes = { .held = states_from_bytes(target->states, 0, 0, target->states_more) };
    MenuActResult result = { .points = 0 };

    if (kind == MENU_SPELL) {
        BattleMenuSpellDamage(number, target, magic, level);
        result.points = attack.strength;
    } else {
        BattleMenuItemLoad(number);
    }
    BattleStatesOfAttack(&changes);
    BattleSumStates(&changes);
    result.states = changes.held;
    return result;
}

/*
 * @routine C2:4792 BattleDivide
 * WHAT IT DOES: Divides a number by a small one, and gives what is left over too. By 0 it gives the most there is, and
 * the number's low eight bits are left over: the game does come to divide by a level or a rate of 0.
 */
u16 BattleDivide(u16 number, u8 by, u8 *left_over)
{
    u16 quotient = by != 0 ? number / by : 0xFFFF;
    u8 rest = by != 0 ? number % by : (u8)number;

    if (left_over != NULL) {
        *left_over = rest;
    }
    return quotient;
}

/*
 * @routine C2:47B7 BattleScaleBy256th
 * WHAT IT DOES: Takes so many 256ths of a number, which is most of what a damage formula does.
 */
u16 BattleScaleBy256th(u16 number, u8 parts)
{
    return (u16)((u32)number * parts >> 8);
}

/*
 * @routine C2:47D6 BattleHalfAsMuchAgain
 * WHAT IT DOES: Half as much again, no more than 255: a monster's magic power is raised so from its data.
 */
u8 BattleHalfAsMuchAgain(u8 number)
{
    int sum = number + number / 2;

    return sum > 0xFF ? 0xFF : (u8)sum;
}

/*
 * @routine C2:4B53 BattleTossCoin
 * WHAT IT DOES: Yes or no, evenly.
 */
bool BattleTossCoin(void)
{
    return BattleRandomByte() & 1;
}

/*
 * @routine C2:4B5A BattleRandomByte
 * WHAT IT DOES: The next random byte of the battle.
 * HOW: battle_random_place goes round through the 256 of random_table.
 */
u8 BattleRandomByte(void)
{
    battle_random_place++;
    return random_table[battle_random_place];
}

/*
 * @routine C2:4B65 BattleRandomBelow
 * WHAT IT DOES: A random number below a given one.
 */
u8 BattleRandomBelow(u8 count)
{
    return (u8)(count * BattleRandomByte() >> 8);
}
