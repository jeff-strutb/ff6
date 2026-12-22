/* Stealing, throwing money, and the party's purse in battle. */
#include "ff6.h"

enum { FIRST_ENEMY = 8, NO_ITEM = 0xFF };

/*
 * @routine C2:37B6 BattleTakeMoney
 * WHAT IT DOES: Takes money out of the party's purse, or all there is if it holds less.
 * HOW: A 24-bit subtraction at $1860. $EE is left with the low word of the money there was.
 * WAITS: no.
 * Entry: the sum wanted. Exit: the sum taken; true if that is nothing.
 */
struct r_a16_z BattleTakeMoney(u16 amount)
{
    bool enough = true;
    u16 before = rd16(party_money);

    wr16(battle_scratch_1, before);
    wr16(party_money, sub16(before, amount, &enough));
    wr8(party_money + 2, sub8(rd8(party_money + 2), 0, &enough));
    if (!enough) {
        amount = rd16(battle_scratch_1);
        wr16(party_money, 0);
        wr16(party_money + 1, 0);
    }
    return (struct r_a16_z){ amount, amount == 0 };
}

/* The theft came to nothing: the target forgets the command. */
static void theft_failed(u8 target)
{
    wr8(suffered_command + target, 0);
}

/* A party member steals one of the two things an enemy carries. */
static void steal_item(u8 thief, u8 target)
{
    u16 carried = rd16(rare_loot + target);
    u16 edge;
    bool sure;
    u8 item;

    if (carried == 0xFFFF) {
        theft_failed(target);
        return;
    }
    inc8(act_message);
    edge = rd8(fighter_level + thief) + 0x33;
    sure = edge > 0xFF;
    if (!sure) {
        u8 level = rd8(fighter_level + target);

        if (edge < level + 1) {
            theft_failed(target);
            return;
        }
        edge = (u8)(edge - level - 1);
        sure = (edge & 0x80) != 0;
    }
    if (!sure) {
        u8 roll;

        wr8(battle_scratch_1, LO(edge));
        if (rd8(damage_relics + 1 + thief) & 0x01) {
            wr8(battle_scratch_1, (u8)(rd8(battle_scratch_1) << 1));
        }
        roll = LO(BattleRandomBelow(W(HI((u16)(carried + 1)), 100)));
        if (roll >= rd8(battle_scratch_1)) {
            theft_failed(target);
            return;
        }
    }
    /* one time in eight the first of the two, which is the rare one */
    item = rd8(rare_loot + (u8)(target + (BattleRandomByte() < 0x20 ? 0 : 1)));
    if (item == NO_ITEM) {
        theft_failed(target);
        return;
    }
    wr8(message_values, item);
    wr8(battler_item_held + thief, item);
    set8(items_to_hand_back, rd8(battler_bit + thief));
    wr8(rare_loot + target, NO_ITEM);
    wr8(common_loot + target, NO_ITEM);
    inc8(act_message);
}

/*
 * @routine C2:399E BattleEffectSteal
 * WHAT IT DOES: The theft itself. A party member takes one of the two things an enemy carries; an
 * enemy takes money from the party.
 * HOW: The message at $3401 is 1 nothing to steal, 2 failed, 3 stolen, $3F money stolen. The chance for
 * a member is his level plus 50 less the target's in a hundred, twice that with bit 0 of the relic
 * effects at $3C45; from 128 on he cannot fail. An enemy succeeds three times in four and asks for
 * 256 times its level plus 20. The money goes to what the enemy leaves behind at $3D98.
 * WAITS: no.
 * Entry: y the target, the thief from the stack. Exit: nothing.
 */
void BattleEffectSteal(u8 y, u8 thief)
{
    enum { MESSAGE_MONEY_STOLEN = 0x3F };
    bool full = false;
    struct r_a16_z taken;
    u16 hoard;

    wr8(act_message, 1);
    if (thief < FIRST_ENEMY) {
        steal_item(thief, y);
        return;
    }
    wr8(message_values + 5, 0);
    inc8(act_message);
    if (BattleRandomByte() >= 0xC0) {
        theft_failed(y);
        return;
    }
    dec8(act_message);
    taken = BattleTakeMoney(W(rd8(fighter_level + thief), 20));
    if (taken.z) {
        theft_failed(y);
        return;
    }
    wr16(message_values + 3, taken.a);
    hoard = add16(taken.a, rd16(battler_money + thief), &full);
    wr16(battler_money + thief, full ? 0xFFFF : hoard);
    wr8(act_message, MESSAGE_MONEY_STOLEN);
}

/*
 * @routine C2:3FB7 BattleEffectThrowMoney
 * WHAT IT DOES: An attack paid for with money: thirty for each level of the attacker. The damage is
 * twice the sum, shared among the targets. With no money it misses everybody, with message 8.
 * HOW: Members pay from the party's purse, enemies from what they carry at $3D98.
 * WAITS: no.
 * Entry: y the attacker. Exit: nothing.
 */
void BattleEffectThrowMoney(u8 y)
{
    enum { MESSAGE_NO_MONEY = 0x08 };
    u16 price = BattleMultiplyBytes(W(rd8(fighter_level + y), 30));
    u16 paid;
    bool broke;

    if (y < FIRST_ENEMY) {
        struct r_a16_z purse = BattleTakeMoney(price);

        broke = purse.z;
        paid = purse.a;
    } else {
        u16 held;

        wr16(battle_scratch_1, price);
        held = rd16(battler_money + y);
        broke = held == 0;
        paid = 0;
        if (!broke) {
            u16 wanted = rd16(battle_scratch_1);
            u16 rest = 0;

            if (held >= wanted) {
                rest = (u16)(held - wanted);
            } else {
                wr16(battle_scratch_1, rd16(battler_money + y));
            }
            wr16(battler_money + y, rest);
            paid = rd16(battle_scratch_1);
        }
    }
    if (broke) {
        wr16(act_record_hit, 0);
        wr8(act_message, MESSAGE_NO_MONEY);
        return;
    }
    wr8(scaled_product, 2);
    (void)BattleScaleBy256th(paid);
    {
        u16 doubled = rd16(scaled_product);
        u8 targets = rd8(target_count);
        wr16(attack_strength, BattleDivide(doubled, targets).a);
    }
}

/*
 * @routine C2:40A1 BattleEffectLastDigitOfMoney
 * WHAT IT DOES: Makes the last digit of the party's money the number of the attack at $11A8, which
 * for attacks on levels is the number a level must divide by.
 * HOW: Two divisions by ten, the second with the first one's remainder in front.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleEffectLastDigitOfMoney(void)
{
    u8 top = rd8(party_money + 2);
    u8 middle = rd8(party_money + 1);
    u8 rest = LO(BattleDivide(W(top, middle), 10).x);

    wr8(attack_hit_rate, LO(BattleDivide(W(rest, rd8(party_money)), 10).x));
    BattleAttackEffectReturnTwo();
}
