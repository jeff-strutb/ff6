/* money_and_theft.c: stealing, throwing money, and the party's purse in battle. */
#include "battle/battle_commands.h"
#include "battle/battle_flow.h"
#include "battle/battle_rules.h"
#include "battle/battle_script.h"

Loot battler_loot[BATTLERS];
u16 battler_money[BATTLERS];

enum {
    MESSAGE_NOTHING_TO_STEAL = 0x01, MESSAGE_THEFT_FAILED = 0x02, MESSAGE_ITEM_STOLEN = 0x03,
    MESSAGE_NO_MONEY = 0x08, MESSAGE_MONEY_STOLEN = 0x3F
};

/*
 * @routine C2:37B6 BattleTakeMoney
 * WHAT IT DOES: Takes money out of the party's purse, or all there is if it holds less. Gives what was taken.
 */
static u16 BattleTakeMoney(u16 amount)
{
    u16 taken = (u16)(game.money < amount ? game.money : amount);

    game.money -= taken;
    return taken;
}

/* The theft came to nothing: the target takes it for a plain Fight. */
static void theft_failed(u8 target)
{
    suffered_command[target] = COMMAND_FIGHT;
}

/* Whether a member gets hold of what a monster carries: his level and 50 less the monster's level, of a hundred. */
static bool gets_hold(u8 thief, u8 target)
{
    enum { SURE = 128 };
    int chance = fighters[thief].level + 50 - fighters[target].level;

    if (chance < 0) {
        return false;
    }
    if (chance >= SURE) {
        return true;
    }
    if (fighters[thief].skill_relics & RELIC_STEALS_BETTER) {
        chance *= 2;
    }
    return BattleRandomBelow(100) < chance;
}

/* A member steals one of the two things a monster carries: the rare one one time in eight. If that place is empty he
   gets nothing. */
static void steal_item(u8 thief, u8 target)
{
    Loot *loot = &battler_loot[target];
    u8 item;

    if (loot->rare == NOTHING && loot->common == NOTHING) {
        theft_failed(target);
        return;
    }
    act_message = MESSAGE_THEFT_FAILED;
    if (!gets_hold(thief, target)) {
        theft_failed(target);
        return;
    }
    item = BattleRandomByte() < 0x20 ? loot->rare : loot->common;
    if (item == NOTHING) {
        theft_failed(target);
        return;
    }
    message_values[0] = item;
    BattleItemTakeInHand(thief, item);
    items_to_hand_back |= members_of(battler_bit(thief));
    *loot = (Loot){ NOTHING, NOTHING };
    act_message = MESSAGE_ITEM_STOLEN;
}

/* A monster takes money from the party, three times in four. It leaves it behind when it falls. */
static void steal_money(u8 thief, u8 target)
{
    enum { LEAST_STOLEN = 20, MOST_CARRIED = 0xFFFF };
    u16 taken;

    if (BattleRandomByte() >= 0xC0) {
        act_message = MESSAGE_THEFT_FAILED;
        theft_failed(target);
        return;
    }
    taken = BattleTakeMoney((u16)(fighters[thief].level * 256 + LEAST_STOLEN));
    if (taken == 0) {
        theft_failed(target);
        return;
    }
    message_values[1] = taken;
    battler_money[thief] = taken > MOST_CARRIED - battler_money[thief] ? MOST_CARRIED
                                                                       : (u16)(battler_money[thief] + taken);
    act_message = MESSAGE_MONEY_STOLEN;
}

/*
 * @routine C2:399E BattleEffectSteal
 * WHAT IT DOES: The theft itself. A member takes one of the two things a monster carries; a monster takes money from
 * the party.
 */
void BattleEffectSteal(u8 target, u8 thief)
{
    act_message = MESSAGE_NOTHING_TO_STEAL;
    if (thief < MEMBERS) {
        steal_item(thief, target);
    } else {
        steal_money(thief, target);
    }
}

/* What a monster pays: what it carries, or all there is if it carries less. */
static u16 monster_pays(u8 monster, u16 amount)
{
    u16 paid = battler_money[monster] < amount ? battler_money[monster] : amount;

    battler_money[monster] -= paid;
    return paid;
}

/*
 * @routine C2:3FB7 BattleEffectThrowMoney
 * WHAT IT DOES: An attack paid for with money: thirty for each level of the attacker. The damage is twice the sum,
 * dealt out among the targets. With no money it misses everybody, and a message says so. With nobody aimed at no money
 * is thrown.
 */
void BattleEffectThrowMoney(u8 attacker)
{
    enum { PRICE_FOR_A_LEVEL = 30 };
    u16 price = (u16)(fighters[attacker].level * PRICE_FOR_A_LEVEL);
    u16 paid;

    if (target_count == 0) {
        return;
    }
    paid = attacker < MEMBERS ? BattleTakeMoney(price) : monster_pays(attacker, price);
    if (paid == 0) {
        act_record.at.hit = 0;
        act_message = MESSAGE_NO_MONEY;
        return;
    }
    attack.strength = BattleDivide((u16)(paid * 2), target_count, NULL);
}

/*
 * @routine C2:40A1 BattleEffectLastDigitOfMoney
 * WHAT IT DOES: The last digit of the party's money becomes the number that a level must divide by to be hit.
 */
void BattleEffectLastDigitOfMoney(u8 attacker)
{
    (void)attacker;
    attack.hit_rate = (u8)(game.money % 10);
}
