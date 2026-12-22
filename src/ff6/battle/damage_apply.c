/* From an attack's damage to what one target takes: defence, elements, draining, and the sums. */
#include "ff6.h"

enum {
    FIRST_MONSTER = 8,
    MOST_DAMAGE = 9999,
    /* the attack's flags at $11A2 */
    PHYSICAL = 0x01,
    REVERSES_ON_UNDEAD = 0x08,
    IGNORES_DEFENCE = 0x20,
    /* at $11A4 */
    HEALS = 0x01,
    DRAINS = 0x02,
    BY_FRACTION = 0x80
};

/* Whether two flag bytes have a bit in common. */
static bool share_a_bit(u32 a, u32 b)
{
    u8 v = rd8(a);
    return (v & rd8(b)) != 0;
}

/* Healing for harm and harm for healing. */
static void turn_round(void)
{
    u8 kind = rd8(battle_scratch_3);
    wr8(battle_scratch_3, kind ^ HEALS);
}

/* Halves the damage at $F0, high byte first. */
static void halve_damage(void)
{
    u8 high = rd8(battle_scratch_2 + 1);
    u8 low;
    wr8(battle_scratch_2 + 1, high >> 1);
    low = rd8(battle_scratch_2);
    wr8(battle_scratch_2, (u8)(low >> 1 | high << 7));
}

static void no_damage(void)
{
    wr8(battle_scratch_2, 0);
    wr8(battle_scratch_2 + 1, 0);
}

/* What the target's elements make of the damage: absorbs, is immune, resists or is weak, the first
   of these that fits. Elements shut out for the whole battle ($3EC8) do nothing at all. */
static void apply_elements(u8 target)
{
    u8 open;

    if (rd8(attack_element) == 0) {
        return;
    }
    open = (u8)~rd8(elements_switched_off);
    open &= rd8(attack_element);
    if (open == 0) {
        no_damage();
    } else if (share_a_bit(elements_absorbed + target, attack_element)) {
        turn_round();
    } else if (share_a_bit(elements_without_effect + target, attack_element)) {
        no_damage();
    } else if (share_a_bit(elements_halved + target, attack_element)) {
        halve_damage();
    } else if (share_a_bit(elements_doubled + target, attack_element)) {
        if (!(rd8(battle_scratch_2 + 1) & 0x80)) {
            u8 low = rd8(battle_scratch_2);
            wr8(battle_scratch_2, (u8)(low << 1));
            wr8(battle_scratch_2 + 1, (u8)(rd8(battle_scratch_2 + 1) << 1 | low >> 7));
        }
    }
}

/*
 * @routine C2:0B83 BattleDamageToTarget
 * WHAT IT DOES: Works out what an attack does to one target and adds it to what he takes or gets
 * back.
 * HOW: Nothing for an attack without strength ($11A6). The damage goes to $F0 and is changed by the
 * target's elements; bit 0 of $F2 says that it heals. A petrified target takes 0. An attack with
 * flag 8 of $11A2 acts otherwise on the undead: on those who are so by nature (bit 7 of $3C95)
 * nothing at all comes of it if it brings death or zombies, and it does not heal; and on them and
 * on zombies a drain is turned round. With special effect 4 at $11A9 the damage also depends on the
 * attacker's hit points.
 * WAITS: no.
 * Entry: X the attacker, Y the target. Exit: nothing.
 */
void BattleDamageToTarget(u8 x, u8 y)
{
    if (rd8(attack_power) == 0) {
        return;
    }
    if (rd8(attack_flags_3) & BY_FRACTION) {
        BattleDamageFraction(y);
    } else {
        BattleDamageDefended(x, y);
    }
    wr8(battle_scratch_3, 0);

    if (rd8(fighter_states_1 + y) & 0x40) {
        no_damage();
    } else {
        wr8(battle_scratch_3, rd8(attack_flags_3));
        if (rd8(attack_flags_1) & REVERSES_ON_UNDEAD) {
            bool undead = true;
            if (rd8(battler_nature + y) & 0x80) {
                if (rd8(attack_states) & 0x82) {
                    return;
                }
                wr8(battle_scratch_3, 0);
            } else {
                undead = (rd8(fighter_states_1 + y) & 0x02) != 0;
            }
            if (undead && (rd8(attack_flags_3) & DRAINS)) {
                turn_round();
            }
        }
        apply_elements(y);
    }

    if (rd8(attack_effect) == 4) {
        BattleDamageByHealth(x);
    }
    BattleDamageCount(x, y);
}

/*
 * @routine C2:0C2D BattleDamageCount
 * WHAT IT DOES: Enters the damage for the target, and for a drain the other way round for the
 * attacker. A weapon's blow also wakes and clears the head of the one it hits.
 * HOW: Only if no guard ($3A82, $3A83) stands before the target does a blow end sleep and
 * confusion, by putting those he has into $3DFD (unless the attack itself gives them), and mark his
 * Control to end; a zombie's blow may poison or darken. The carry that comes to the mark for the
 * attacker's last target is whether the attack is a blow, or after a zombie's blow whether that
 * gave neither poison nor darkness: nobody made it for this purpose.
 * WAITS: no.
 * Entry: X the attacker, Y the target. Exit: nothing.
 */
void BattleDamageCount(u8 x, u8 y)
{
    bool carry = (rd8(attack_flags_1) & PHYSICAL) != 0;
    u8 last;

    if (carry) {
        u8 unguarded = rd8(golem_shields);
        unguarded &= rd8(dog_shields);
        if (unguarded & 0x80) {
            u8 ended;
            if (rd8(fighter_states_1 + x) & 0x02) {
                carry = BattleZombieTouch(y);
            }
            ended = (rd8(attack_states + 1) ^ 0xA0) & 0xA0;
            ended &= rd8(fighter_states_1 + 1 + y);
            ended |= rd8(states_clear_marked_1 + 1 + y);
            wr8(states_clear_marked_1 + 1 + y, ended);
            set8(controlled_by + y, 0x80);
        }
    }
    last = rd8(attack_flags_3);
    if (last & DRAINS) {
        last = BattleDrainLimit(x, y);
        BattleRememberAttackerIfNone(y, x, carry);
        last = BattleDamageAdd(last, x, true);
    }
    (void)BattleDamageAdd(last, y, false);
}

/*
 * @routine C2:0C76 BattleDamageAdd
 * WHAT IT DOES: Adds the damage at $F0 to what a battler takes, or to what he gets back.
 * HOW: The two sums are at $33D0 and 20 bytes on; $FFFF stands for none yet, and 9999 is the most. The
 * carry turns the meaning round: with it set (the attacker's side of a drain) what harms the target
 * heals.
 * WAITS: no.
 * Entry: Y the battler, the carry as said; A only its other bits, which do nothing. Exit: A's low byte
 * the sum's.
 */
u8 BattleDamageAdd(u8 a, u8 y, bool c)
{
    bool heals = ((rd8(battle_scratch_3) & HEALS) != 0) != c;
    u16 sum;
    bool carry = false;

    (void)a;
    if (heals) {
        y += 20;
    }
    sum = rd16(damage_waiting + y);
    if (sum == 0xFFFF) {
        sum = 0;
    }
    sum = add16(sum, rd16(battle_scratch_2), &carry);
    if (carry || sum > MOST_DAMAGE) {
        sum = MOST_DAMAGE;
    }
    wr16(damage_waiting + y, sum);
    return LO(sum);
}

/*
 * @routine C2:0C9E BattleDamageDefended
 * WHAT IT DOES: The damage that is left after chance, the target's defence, and his state.
 * HOW: Starts from $11B0; with $3414 at 0 nothing more is done. Each step is damage * factor / 256
 * + 1: a random one from 224 to 255; then, unless the attack ignores defence, 255 less the defence
 * ($3BB8 for blows, $3BB9 for magic; behind a guard 192 counts as the defence); then 170 for Safe
 * against blows or Shell against magic. A blow is halved for one who defends and halved again for
 * one in the back row, magic for one who is morphed. Members halve what they do to members, except
 * by healing. Last comes the attacker's rise for each step of $BC. An attack on magic points ($11A3
 * bit 7) counts as magic.
 * WAITS: no.
 * Entry: X the attacker, Y the target. Exit: nothing; the damage at $F0.
 */
void BattleDamageDefended(u8 x, u8 y)
{
    bool blow = false;
    u8 flags;

    wr16(battle_scratch_2, rd16(attack_strength));
    if (rd8(damage_varies) == 0) {
        return;
    }
    wr8(scaled_product, BattleRandomByte() | 0xE0);
    BattleDamageScale();

    if (!(rd8(attack_flags_2) & 0x80)) {
        blow = (rd8(attack_flags_1) & PHYSICAL) != 0;
    }
    if (!(rd8(attack_flags_1) & IGNORES_DEFENCE)) {
        u8 defence = rd8(fighter_defences + 1 + y);
        if (blow) {
            defence = rd8(fighter_defences + y);
        }
        if (defence != 0xFF) {
            u8 unguarded = rd8(golem_shields);
            unguarded &= rd8(dog_shields);
            if (!(unguarded & 0x80)) {
                defence = 192;
            }
        }
        wr8(scaled_product, 255 - defence);
        BattleDamageScale();

        flags = rd8(fighter_states_2 + y);
        if (flags & (blow ? 0x40 : 0x20)) {
            wr8(scaled_product, 170);
            BattleDamageScale();
        }
        if (blow) {
            flags = rd8(fighter_marks_2 + y);
            if (flags & 0x02) {
                halve_damage();
            }
            if (flags & 0x20) {
                halve_damage();
            }
        } else if (rd8(fighter_states_2 + 1 + y) & 0x08) {
            halve_damage();
        }
    }

    if (!(rd16(attack_flags_3) & HEALS) && y < FIRST_MONSTER && x < FIRST_MONSTER) {
        wr16(battle_scratch_2, rd16(battle_scratch_2) >> 1);
    }
    wr16(battle_scratch_2, BattleRaiseDamage(rd16(battle_scratch_2)));
}

/*
 * @routine C2:0D3D BattleDamageScale
 * WHAT IT DOES: Multiplies the damage at $F0 by a fraction of 256 and adds 1.
 * HOW: The factor is at $E8.
 * WAITS: no.
 * Entry: nothing. Exit: nothing; the damage at $F0.
 */
void BattleDamageScale(void)
{
    u16 damage = (u16)(BattleScaleBy256th(rd16(battle_scratch_2)) + 1);
    wr16(battle_scratch_2, damage);
}

/*
 * @routine C2:0D4A BattleDamageRelics
 * WHAT IT DOES: Adds what the attacker's relics give to the damage: a quarter or a half more.
 * HOW: Not when healing. The flags are the word at $3C44. For a blow, flag 1 of its low byte gives a
 * quarter; for magic, flag 2 of the low byte gives a half, or else flag 2 of the high byte a quarter.
 * $FFFF is the most. An attack on magic points counts as magic.
 * WAITS: no.
 * Entry: X the attacker. Exit: nothing.
 */
void BattleDamageRelics(u8 x)
{
    bool blow = false;
    bool half = false;
    bool carry = false;
    u16 relics, more;

    if (rd8(attack_flags_3) & HEALS) {
        return;
    }
    if (!(rd8(attack_flags_2) & 0x80)) {
        blow = (rd8(attack_flags_1) & PHYSICAL) != 0;
    }
    wr16(battle_scratch_1, rd16(attack_strength));
    relics = rd16(damage_relics + x);
    if (blow) {
        if (!(relics & 0x0001)) {
            return;
        }
    } else if (relics & 0x0002) {
        half = true;
    } else if (!(relics & 0x0200)) {
        return;
    }
    if (!half) {
        u8 high = rd8(battle_scratch_1 + 1);
        u8 low;
        wr8(battle_scratch_1 + 1, high >> 1);
        low = rd8(battle_scratch_1);
        wr8(battle_scratch_1, (u8)(low >> 1 | high << 7));
    }
    more = rd16(battle_scratch_1) >> 1;
    more = add16(more, rd16(attack_strength), &carry);
    if (carry) {
        more = 0xFFFF;
    }
    wr16(attack_strength, more);
}

/*
 * @routine C2:0D87 BattleDamageFraction
 * WHAT IT DOES: The damage of an attack that takes a share of the target's hit or magic points.
 * HOW: The share is $11A6 sixteenths, of what the target has less what he is already taking, or,
 * for command 1 and attacks with flag 4 of $11A2, of the most he can have. It is at least 1.
 * WAITS: no.
 * Entry: Y the target. Exit: nothing; the damage at $F0.
 */
void BattleDamageFraction(u8 y)
{
    u16 points = rd16(damage_waiting + y);
    u16 damage;
    u8 row;
    bool of_most;

    if (points == 0xFFFF) {
        points = 0;
    }
    wr16(battle_scratch_1, points);
    row = BattleRowsForPoints(0, y).y;            /* the attacker's row is not looked at */
    wr8(scaled_product, rd8(attack_power));
    of_most = rd8(act_shown_kind) == 1;
    if (!of_most) {
        of_most = (rd8(attack_flags_1) & 0x04) != 0;
    }
    if (of_most) {
        points = rd16(fighter_hp_most + row);
    } else {
        u16 taken;
        points = rd16(fighter_hp + row);
        taken = rd16(battle_scratch_1);
        points = points >= taken ? (u16)(points - taken) : 0;
    }
    damage = BattleTakeSixteenths(points);
    if (damage == 0) {
        damage = 1;
    }
    wr16(battle_scratch_2, damage);
}

/*
 * @routine C2:0DCB BattleTakeSixteenths
 * WHAT IT DOES: A number of sixteenths of a value.
 * HOW: The 24-bit product with $E8, shifted right four times.
 * WAITS: no.
 * Entry: A the value, $E8 how many sixteenths. Exit: A.
 */
u16 BattleTakeSixteenths(u16 a)
{
    (void)BattleScaleBy256th(a);
    return BattleProductShift(3);
}

/*
 * @routine C2:0DD1 BattleProductShift
 * WHAT IT DOES: Divides the last 24-bit product by a power of two.
 * HOW: Shifts $EA into the word at $E8, one time more than asked; only $EA is written back.
 * WAITS: no.
 * Entry: A how many shifts less one. Exit: A the low word.
 */
u16 BattleProductShift(u8 a)
{
    u16 value = rd16(scaled_product);

    do {
        u16 high = rd16(scaled_product + 2);
        wr16(scaled_product + 2, high >> 1);
        value = (u16)(value >> 1 | high << 15);
        a--;
    } while (!(a & 0x80));
    return value;
}

/*
 * @routine C2:0DDD BattleRowsForPoints
 * WHAT IT DOES: Points attacker and target at their magic points instead of their hit points, if
 * that is what the attack is after.
 * HOW: The tables lie 20 bytes apart; bit 7 of $11A3 is the flag.
 * WAITS: no.
 * Entry: X and Y two battlers. Exit: X and Y their rows.
 */
struct r_x8_y8 BattleRowsForPoints(u8 x, u8 y)
{
    if (rd8(attack_flags_2) & 0x80) {
        y += 20;
        x += 20;
    }
    return (struct r_x8_y8){ x, y };
}

/*
 * @routine C2:0DED BattleDrainLimit
 * WHAT IT DOES: Limits a drain to what the one drained has, and, with bit 15 of the word at $B1
 * set, to what the other can still take.
 * HOW: Not if bit 7 of $3414 is clear. Bit 0 of $F2 turns the two round.
 * WAITS: no.
 * Entry: X the attacker, Y the target. Exit: A the last byte looked at.
 */
u8 BattleDrainLimit(u8 x, u8 y)
{
    struct r_x8_y8 row = BattleRowsForPoints(x, y);
    u8 last = rd8(damage_varies);

    if (last & 0x80) {
        u16 value;
        if (rd16(battle_scratch_3) & HEALS) {
            row = (struct r_x8_y8){ row.y, row.x };
        }
        value = rd16(fighter_hp + row.y);
        if (value < rd16(battle_scratch_2)) {
            wr16(battle_scratch_2, value);
        }
        value = rd16(battle_marks);
        if (value & 0x8000) {
            value = rd16(fighter_hp_most + row.x);
            value = (u16)(value - rd16(fighter_hp + row.x));
            if (value < rd16(battle_scratch_2)) {
                wr16(battle_scratch_2, value);
            }
        }
        last = LO(value);
    }
    BattleDrainDone();
    return last;
}

/*
 * @routine C2:0E20 BattleDrainDone
 * WHAT IT DOES: Nothing: the return that two routines share.
 * HOW: A bare return.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleDrainDone(void)
{
}

/*
 * @routine C2:0E21 BattleZombieTouch
 * WHAT IT DOES: A zombie's blow may poison the one it hits, or darken his eyes.
 * HOW: One time in 16 poison, one time in 16 darkness.
 * WAITS: no.
 * Entry: Y the target. Exit: the carry set when he got neither.
 */
bool BattleZombieTouch(u8 y)
{
    u8 roll = BattleRandomByte();

    if (roll < 0x10) {
        BattleStatusGive(0x04, y);
        return false;
    }
    if (roll < 0x20) {
        BattleStatusGive(0x01, y);
        return false;
    }
    BattleDrainDone();
    return true;
}

/*
 * @routine C2:0E32 BattleStatusGive
 * WHAT IT DOES: Enters statuses that a battler is to get from this attack.
 * HOW: Adds the bits to $3DD4, the first of the four bytes; with A 16 bits wide, to the first two.
 * WAITS: no.
 * Entry: A the statuses, Y the battler. Exit: nothing.
 */
void BattleStatusGive(u8 a, u8 y)
{
    set8(states_set_marked_1 + y, a);
}

void BattleStatusGive_a16(u16 a, u8 y)
{
    set16(states_set_marked_1 + y, a);
}

/*
 * @routine C2:0E39 BattleDamageByHealth
 * WHAT IT DOES: The damage of a weapon that is the stronger the more hit points its bearer has, and
 * which look the blow has.
 * HOW: The factor is (hit points / 256 + 1) * level / (most hit points / 256 + 1), its low byte;
 * the damage is multiplied by it, divided by 64, and 1 added. From 501 on the blow's picture at $B7
 * is $5B, from 1001 on $5C, and the display's line is written.
 * WAITS: no.
 * Entry: X the attacker. Exit: nothing; the damage at $F0.
 */
void BattleDamageByHealth(u8 x)
{
    u8 health = (u8)(rd8(fighter_hp + 1 + x) + 1);
    u16 product = BattleMultiplyBytes(W(health, rd8(fighter_level + x)));
    u8 most = (u8)(rd8(fighter_hp_most + 1 + x) + 1);
    u16 damage;

    wr8(scaled_product, LO(BattleDivide(product, most).a));
    (void)BattleScaleBy256th(rd16(battle_scratch_2));
    damage = (u16)(BattleProductShift(5) + 1);
    wr16(battle_scratch_2, damage);
    if (damage > 500) {
        wr8(act_shown_detail, damage > 1000 ? 0x5C : 0x5B);
        BattleShowAttackInstead_a16();
    }
}
