/* The battle program's sums: products, quotients, chance, and damage for the menu. */
#include "ff6.h"

/* The next of the 256 random bytes. */
static u8 next_random(void)
{
    u8 next;

    inc8(battle_random_place);
    next = rd8(battle_random_place);
    return rd8(random_table + next);
}

/*
 * @routine C2:4730 BattleMenuWorkOutDamage
 * WHAT IT DOES: Works out for the menu what a spell or an item does to a character.
 * HOW: Loads the act by the table at C2:474B, then sorts the statuses into those that come
 * and those that go. The data bank is $7E meanwhile and is put back.
 * WAITS: no.
 * Entry: the act's number; which kind, 0 a spell and 2 an item. Exit: the damage at attack_strength,
 * the statuses at states_to_clear_1 to (states_to_set_2 + 1).
 */
void BattleMenuWorkOutDamage(u8 act, u8 kind)
{
    BattleMenuDamageLoadTable(kind, act, kind, false);
    BattleStatesOfAttack();
    BattleSumStates();
}

/*
 * @routine C2:474F BattleMenuSpellDamage
 * WHAT IT DOES: The strength of a spell cast from the menu.
 * HOW: Loads the spell. One that takes a fraction of the hit points has the fraction worked
 * out of the most the target can have, no more than 9999; any other goes the way of battle.
 * WAITS: no.
 * Entry: the spell. Exit: the damage at attack_strength.
 */
void BattleMenuSpellDamage(u8 spell)
{
    enum { TAKES_FRACTION = 0x80, MOST = 9999 };
    u8 strength;
    u16 points;

    (void)BattleCopyAttackRecord(spell);
    if (!(rd8(attack_flags_3) & TAKES_FRACTION)) {
        BattlePowerOfMagic();
        return;
    }
    strength = rd8(attack_power);
    wr8(scaled_product, strength);
    points = BattleAddGearBonus(rd16(spell_target_hp_most));
    if (points > MOST) {
        points = MOST;
    }
    points = BattleTakeSixteenths(points);
    wr16(attack_strength, points);
}

/*
 * @routine C2:4778 BattleMenuItemLoad
 * WHAT IT DOES: Loads an item used from the menu.
 * HOW: As in battle, then marks the act as a physical one.
 * WAITS: no.
 * Entry: the item; which way it is loaded and the carry with it. Exit: the act at attack_aim.
 */
void BattleMenuItemLoad(u8 item, u8 kind, bool carry)
{
    (void)BattleItemAsAttack(item, kind, carry);
    set8(attack_flags_1, 0x01);
}

/*
 * @routine C2:4781 BattleMultiplyBytes
 * WHAT IT DOES: Multiplies two bytes.
 * HOW: The hardware multiplier, both factors in one 16-bit write.
 * WAITS: no; a few cycles for the multiplier.
 * Entry: one factor in each byte. Exit: the product.
 */
u16 BattleMultiplyBytes(u16 factors)
{
    wr16(WRMPYA, factors);
    return rd16(RDMPYL);
}

/* Divides on the hardware: the low byte of what is left over, then the quotient. */
static u16 divide(u16 number, u8 by, u8 *left_over)
{
    wr16(WRDIVL, number);
    wr8(WRDIVB, by);
    *left_over = rd8(RDMPYL);
    return rd16(RDDIVL);
}

/*
 * @routine C2:4792 BattleDivide
 * WHAT IT DOES: Divides a word by a byte.
 * HOW: The hardware divider. By 0 it gives $FFFF, and what is left over is the low byte of the
 * number. With 16-bit registers it does the same and keeps the whole of Y.
 * WAITS: no; a few cycles for the divider.
 * Entry: the number; what to divide by. Exit: the quotient; what is left over in X.
 */
struct r_a16_x16 BattleDivide(u16 number, u8 by)
{
    u8 left_over;
    u16 quotient = divide(number, by, &left_over);

    return (struct r_a16_x16){quotient, left_over};
}

struct r_a16_x16 BattleDivide_a16x16(u16 number, u8 by)
{
    u8 left_over;
    u16 quotient = divide(number, by, &left_over);

    return (struct r_a16_x16){quotient, left_over};
}

/*
 * @routine C2:47B7 BattleScaleBy256th
 * WHAT IT DOES: Takes so many 256ths of a word, which is most of what a damage formula does.
 * HOW: Two products of bytes laid over each other. The whole 24-bit product stays at scaled_product,
 * its upper two bytes at (scaled_product + 1) are the answer.
 * WAITS: no.
 * Entry: the word; the 256ths at scaled_product. Exit: the word times that, divided by 256.
 */
u16 BattleScaleBy256th(u16 number)
{
    u8 part;
    u16 product, sum;

    wr8(scaled_product + 2, 0);
    wr8(scaled_product + 1, LO(number));
    part = rd8(scaled_product);
    product = BattleMultiplyBytes(W(HI(number), part));
    wr16(scaled_product_part, product);
    product = BattleMultiplyBytes(rd16(scaled_product));
    wr16(scaled_product, product);
    sum = rd16(scaled_product_part);
    sum = (u16)(sum + rd16(scaled_product + 1));
    wr16(scaled_product + 1, sum);
    return sum;
}

/*
 * @routine C2:47D6 BattleHalfAsMuchAgain
 * WHAT IT DOES: Half as much again: a monster's magic power is raised so from its data.
 * HOW: The number and its half, no more than 255.
 * WAITS: no.
 * Entry: the number. Exit: the sum.
 */
u8 BattleHalfAsMuchAgain(u8 number)
{
    int sum = number + number / 2;

    return sum > 0xFF ? 0xFF : (u8)sum;
}

/*
 * @routine C2:4B53 BattleTossCoin
 * WHAT IT DOES: Yes or no, evenly.
 * HOW: The low bit of the next random byte.
 * WAITS: no.
 * Entry: nothing. Exit: the bit, as the carry. A is kept.
 */
bool BattleTossCoin(void)
{
    return BattleRandomByte() & 1;
}

/*
 * @routine C2:4B5A BattleRandomByte
 * WHAT IT DOES: The next random byte of the battle.
 * HOW: battle_random_place counts through the 256 bytes at C0:FD00. Entered with 16-bit index registers it
 * takes (battle_random_place + 1) as the high byte of the place too, and so reads past the table when that is
 * not 0.
 * WAITS: no.
 * Entry: nothing. Exit: the byte. X is kept.
 */
u8 BattleRandomByte(void)
{
    return next_random();
}

u8 BattleRandomByte_x16(void)
{
    u16 next;

    inc8(battle_random_place);
    next = rd16(battle_random_place);
    return rd8(random_table + next);
}

/*
 * @routine C2:4B65 BattleRandomBelow
 * WHAT IT DOES: A random number below a given one.
 * HOW: The number times a random byte, divided by 256.
 * WAITS: no.
 * Entry: how many numbers there are to choose from, in the low byte. Exit: 0 to one less,
 * under the high byte of A as it came.
 */
u16 BattleRandomBelow(u16 count)
{
    u8 chance = next_random();
    u16 product = BattleMultiplyBytes(W(LO(count), chance));

    return W(HI(count), HI(product));
}
