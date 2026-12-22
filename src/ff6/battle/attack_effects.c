/* What an attack's special effect does before it strikes: once for the attack, whoever it is aimed at. */
#include "ff6.h"

enum {
    FIRST_ENEMY = 8,            /* battlers below this are party members */
    LAST_BATTLER = 0x12,
    /* $11A2 */
    IGNORE_DEFENCE = 0x20,
    NOT_SHARED = 0x40,          /* the damage is not divided among several targets */
    /* $11A3 */
    ON_MP = 0x80,
    /* $11A4 */
    HEALS = 0x01,
    DRAINS = 0x02,
    CANNOT_MISS = 0x20
};

/*
 * @routine C2:3E7D BattleAttackEffect
 * WHAT IT DOES: Carries out the attack's special effect that comes before the blow.
 * HOW: $11A9, twice the effect's number, picks the routine from the table at C2:42E1.
 * WAITS: no.
 * Entry: x the attacker, c goes on to the effect. Exit: nothing.
 */
void BattleAttackEffect(u8 x, bool c)
{
    u8 effect = rd8(attack_effect);

    BattleAttackEffectTable(effect, x, c);
    BattleAttackNoEffect();
}

/*
 * @routine C2:3E8A BattleAttackNoEffect
 * WHAT IT DOES: Nothing: the entry for attacks without an effect before the blow.
 * HOW: Returns.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleAttackNoEffect(void)
{
}

/*
 * @routine C2:3E8B BattleAttackMaySteal
 * WHAT IT DOES: Half the time the blow of this weapon also steals.
 * HOW: Changes the effect to $A4, stealing, and a plain fight to command 6.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleAttackMaySteal(void)
{
    enum { EFFECT_STEAL = 0xA4, COMMAND_FIGHT = 0x00, COMMAND_CAPTURE = 0x06 };

    if (BattleTossCoin()) {
        return;
    }
    wr8(attack_effect, EFFECT_STEAL);
    if (rd8(act_shown_kind) == COMMAND_FIGHT) {
        wr8(act_shown_kind, COMMAND_CAPTURE);
    }
}

/*
 * @routine C2:3EA0 BattleAttackBySteps
 * WHAT IT DOES: Makes the damage the number of steps the party has walked, divided by the attack's power.
 * HOW: The steps are 24 bits at $1866, so the division is done in two parts. From 65536 on
 * the damage is 65535.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleAttackBySteps(void)
{
    struct r_a16_x16 upper, lower;
    u16 steps;
    u8 power;

    wr8(damage_varies, 0);
    wr16(attack_strength, 0xFFFF);
    steps = rd16(party_steps + 1);
    power = rd8(attack_power);
    upper = BattleDivide(steps, power);
    if (HI(upper.a) != 0) {
        return;
    }
    wr8(attack_strength + 1, LO(upper.a));
    steps = W(upper.x, rd8(party_steps));
    power = rd8(attack_power);
    lower = BattleDivide(steps, power);
    wr8(attack_strength, LO(lower.a));
}

/*
 * @routine C2:3ECA BattleAttackMpBlowMayBreak
 * WHAT IT DOES: A weapon that spends MP for a stronger blow and may break doing it.
 * HOW: A number from 0 to the last digit of the attacker's HP is drawn, and 0 breaks it, unless bit 0 of
 * $B1 or bit 2 of $3AA0 forbids. A broken weapon loses its strength at $3B68; which hand it is
 * goes by bit 0 of $3A70. If the hand's entry in the menu holds item $17 it is emptied, with
 * message $44. The blow with MP follows either way.
 * WAITS: no.
 * Entry: y the attacker. Exit: nothing.
 */
void BattleAttackMpBlowMayBreak(u8 y)
{
    enum { MENU_ITEM = 5, OTHER_HAND = 20, BREAKABLE = 0x17, NO_ITEM = 0xFF, MESSAGE_BROKEN = 0x44 };
    struct r_a16_x16 tenth;
    u8 hp_high, hp_low, hand, entry;

    if (rd8(battle_marks) & 0x01) {
        BattleAttackMpBlow(y);
        return;
    }
    if (rd8(fighter_marks + y) & 0x04) {
        BattleAttackMpBlow(y);
        return;
    }
    hp_high = rd8(fighter_hp + 1 + y);
    hp_low = rd8(fighter_hp + y);
    tenth = BattleDivide(W(hp_high, hp_low), 10);
    if (LO(BattleRandomBelow(W(HI(tenth.a), tenth.x + 1))) != 0) {
        BattleAttackMpBlow(y);
        return;
    }
    inc8(hands_changed + (y >> 1));
    wr8(battle_scratch_1, LO(BattleMultiplyBytes(W(y >> 1, MENU_ITEM))));
    hand = y;
    if (!(rd8(strikes_left) & 0x01)) {
        hand++;
        wr8(battle_scratch_1, (u8)(rd8(battle_scratch_1) + OTHER_HAND));
    }
    wr8(weapon_power + hand, 0);
    entry = rd8(battle_scratch_1);
    if (rd8(right_hand_items + entry) == BREAKABLE) {
        wr8(right_hand_items + entry, NO_ITEM);
        wr8(right_hand_items + 1 + entry, NO_ITEM);
        wr8(right_hand_items + 3 + entry, 0);
        wr8(act_message, MESSAGE_BROKEN);
    }
    BattleAttackMpBlow(y);
}

/*
 * @routine C2:3F22 BattleAttackMpBlow
 * WHAT IT DOES: Spends 12 to 19 MP to make the blow a mortal one.
 * HOW: BattleSpendMpForBlow with 12.
 * WAITS: no.
 * Entry: y the attacker. Exit: nothing.
 */
void BattleAttackMpBlow(u8 y)
{
    BattleSpendMpForBlow(12, y);
}

/*
 * @routine C2:3F24 BattleSpendMpForBlow
 * WHAT IT DOES: Spends MP to make the blow a mortal one.
 * HOW: The price is a plus 0 to 7. Nothing happens without a target, if bit 1 of $B2 is set, or if the
 * attacker has too little MP. Bit 1 of $B3 is cleared for a mortal blow.
 * WAITS: no.
 * Entry: a the least price, y the attacker. Exit: nothing.
 */
void BattleSpendMpForBlow(u8 a, u8 y)
{
    u16 price, mp;

    wr8(battle_scratch_1, a);
    if (rd8(act_switches) & 0x02) {
        return;
    }
    if (rd8(target_count) == 0) {
        return;
    }
    price = BattleRandomByte() & 0x07;
    price = (u8)(price + rd8(battle_scratch_1));
    wr16(battle_scratch_1, price);
    mp = rd16(fighter_mp + y);
    if (mp < rd16(battle_scratch_1)) {
        return;
    }
    wr16(fighter_mp + y, (u16)(mp - rd16(battle_scratch_1)));
    clear16(act_switches, 0x0200);
}

/*
 * @routine C2:3F50 BattleAttackDearMpBlow
 * WHAT IT DOES: Spends 28 to 35 MP to make the blow a mortal one.
 * HOW: BattleSpendMpForBlow with 28.
 * WAITS: no.
 * Entry: y the attacker. Exit: nothing.
 */
void BattleAttackDearMpBlow(u8 y)
{
    BattleSpendMpForBlow(28, y);
}

/*
 * @routine C2:3F54 BattleAttackOwnHp
 * WHAT IT DOES: Makes the damage the attacker's HP, whatever the target's defence.
 * HOW: Sets the two bits of $11A2 and takes the damage from $3BF4.
 * WAITS: no.
 * Entry: y the attacker. Exit: nothing.
 */
void BattleAttackOwnHp(u8 y)
{
    set8(attack_flags_1, IGNORE_DEFENCE | NOT_SHARED);
    wr8(damage_varies, 0);
    wr16(attack_strength, rd16(fighter_hp + y));
}

/*
 * @routine C2:3F65 BattleAttackOwnHpAsLimit
 * WHAT IT DOES: Keeps the attacker's HP at $3A36.
 * HOW: Copies the word at $3BF4. While it is not zero, plain blows at the party are blocked by it.
 * WAITS: no.
 * Entry: y the attacker. Exit: nothing.
 */
void BattleAttackOwnHpAsLimit(u8 y)
{
    wr16(golem_hit_points, rd16(fighter_hp + y));
}

/*
 * @routine C2:3F6E BattleAttackDrainMp
 * WHAT IT DOES: The blow draws MP from the target to the attacker.
 * HOW: Marks the damage as MP and falls into BattleAttackDrain.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleAttackDrainMp(void)
{
    set8(attack_flags_2, ON_MP);
    BattleAttackDrain();
}

/*
 * @routine C2:3F73 BattleAttackDrain
 * WHAT IT DOES: What the blow takes from the target goes to the attacker; the undead turn it round.
 * HOW: Bit 3 of $11A2 and bit 1 of $11A4.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleAttackDrain(void)
{
    set8(attack_flags_1, 0x08);
    set8(attack_flags_3, DRAINS);
}

/*
 * @routine C2:3F7E BattleAttackHeals
 * WHAT IT DOES: The blow heals instead of hurting, whatever the target's defence.
 * HOW: Bit 5 of $11A2 and bit 0 of $11A4.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleAttackHeals(void)
{
    set8(attack_flags_1, IGNORE_DEFENCE);
    set8(attack_flags_3, HEALS);
}

/*
 * @routine C2:3F89 BattleAttackAddLostHp
 * WHAT IT DOES: Adds the HP the attacker has lost to the damage, whatever the target's defence.
 * HOW: The most he can have less what he has. The sum can pass 65535 and start over.
 * WAITS: no.
 * Entry: y the attacker. Exit: nothing.
 */
void BattleAttackAddLostHp(u8 y)
{
    u16 lost;

    set8(attack_flags_1, IGNORE_DEFENCE);
    lost = rd16(fighter_hp_most + y);
    lost = (u16)(lost - rd16(fighter_hp + y));
    wr16(attack_strength, (u16)(lost + rd16(attack_strength)));
}

/*
 * @routine C2:3F9F BattleAttackMayRaiseWind
 * WHAT IT DOES: Half the time the weapon casts attack $65 in place of its blow.
 * HOW: The blow has no strength then, and the attack waits at $3400.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleAttackMayRaiseWind(void)
{
    if (BattleRandomByte() >= 0x80) {
        BattleAttackEffectReturn();
        return;
    }
    wr8(attack_power, 0);
    BattleQueueFollowingAttack(0x65);
}

/*
 * @routine C2:3FAD BattleAttackCallAnyEsper
 * WHAT IT DOES: Calls an esper chosen by chance.
 * HOW: BattleRandomEsper names it, and it waits as the next attack.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleAttackCallAnyEsper(void)
{
    BattleQueueFollowingAttack(BattleRandomEsper());
}

/*
 * @routine C2:3FB0 BattleQueueFollowingAttack
 * WHAT IT DOES: Makes an attack follow this one.
 * HOW: Its number goes to $3400, and $3A70 counts one more blow.
 * WAITS: no.
 * Entry: a the attack. Exit: nothing.
 */
void BattleQueueFollowingAttack(u8 a)
{
    wr8(attack_waiting, a);
    inc8(strikes_left);
    BattleAttackEffectReturn();
}

/*
 * @routine C2:3FB6 BattleAttackEffectReturn
 * WHAT IT DOES: Nothing: the way out for the effects beside it.
 * HOW: Returns.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleAttackEffectReturn(void)
{
}

/*
 * @routine C2:3FFC BattleAttackSacrifice
 * WHAT IT DOES: The attacker gives his life in the attack: its strength is his HP, and he is himself among
 * the targets.
 * HOW: The attack is shown once on himself and once on the targets, by filling its record twice.
 * Then his bit joins the targets at $A4.
 * WAITS: no.
 * Entry: y the attacker. Exit: nothing.
 */
void BattleAttackSacrifice(u8 y)
{
    u16 targets;

    wr8(strength_steps, 0);
    set8(battle_start_marks, 0x10);
    wr8(damage_varies, 0);
    targets = rd16(act_record_hit);
    wr16(act_targets, rd16(battler_bit + y));
    BattleActRecordFill(y);
    BattleActRecordAdd();
    wr16(act_targets, targets);
    BattleActRecordFill(y);
    wr16(act_record_hit, targets | rd16(battler_bit + y));
    wr16(attack_strength, rd16(fighter_hp + y));
    BattleShowAttack_a16();
}

/*
 * @routine C2:402C BattleAttackOneToFourStrokes
 * WHAT IT DOES: The attack strikes one to four times, each time at a target drawn anew.
 * HOW: The animation is that of attack $7D; the number of strokes less one goes to $3405.
 * WAITS: no.
 * Entry: y the attacker. Exit: nothing.
 */
void BattleAttackOneToFourStrokes(u8 y)
{
    wr8(act_shown_number, 0x7D);
    BattleAttackStrokes(BattleRandomByte() & 0x03, y);
}

/*
 * @routine C2:4037 BattleAttackEightStrokes
 * WHAT IT DOES: The attack strikes eight times, each time at a target drawn anew.
 * HOW: Gives 7 to BattleAttackStrokes.
 * WAITS: no.
 * Entry: y the attacker. Exit: nothing.
 */
void BattleAttackEightStrokes(u8 y)
{
    BattleAttackStrokes(7, y);
}

/*
 * @routine C2:4039 BattleAttackStrokes
 * WHAT IT DOES: Sets the number of strokes of an attack that strikes several times.
 * HOW: The count at $3405 and the attacker's bit at $A6, which makes BattleBounceAttack do the rest.
 * WAITS: no.
 * Entry: a the strokes less one, y the attacker. Exit: nothing.
 */
void BattleAttackStrokes(u8 a, u8 y)
{
    wr8(strokes_left, a);
    wr16(act_record_bounced, rd16(battler_bit + y));
}

/*
 * @routine C2:4044 BattleAttackPierce
 * WHAT IT DOES: The blow is never a mortal one but the target's defence does not count.
 * HOW: Bit 5 of $11A2 and bit 1 of $B2.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleAttackPierce(void)
{
    set8(attack_flags_1, IGNORE_DEFENCE);
    set8(act_switches, 0x02);
}

/*
 * @routine C2:404E BattleAttackEscape
 * WHAT IT DOES: Takes the party out of the battle.
 * HOW: $3A6E gets 2, the way the battle ends. Where bit 2 of $B1 forbids it there is message $0A and no
 * target.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleAttackEscape(void)
{
    if (!(rd8(battle_marks) & 0x04)) {
        wr8(battle_end_way, 0x02);
        return;
    }
    wr8(act_message, 0x0A);
    BattleAttackNoTargets();
}

/*
 * @routine C2:4061 BattleAttackPickFallenMember
 * WHAT IT DOES: Aims the attack at a member who is a zombie, stone or wounded. If there is none it keeps its
 * target while two members or more stand, else it has none.
 * HOW: The last one found counts, which is the first in order; those in the bits at $3F2C are passed over.
 * WAITS: no.
 * Entry: y the attacker. Exit: nothing.
 */
void BattleAttackPickFallenMember(u8 y)
{
    int member;
    u8 found;

    wr8(battle_scratch_1, 0);
    for (member = 6; member >= 0; member -= 2) {
        u32 at = (u32)member;

        if ((rd8(fighter_marks + at) & 0x01) && (rd8(fighter_states_1 + at) & 0xC2)) {
            u8 bit = rd8(battler_bit + at);

            if (!(bit & rd8(battlers_off_ground))) {
                wr8(battle_scratch_1, bit);
            }
        }
    }
    found = rd8(battle_scratch_1);
    if (found == 0) {
        if (rd8(members_able_count) >= 2) {
            BattleAttackEffectReturnTwo();
        } else {
            BattleAttackNoTargets();
        }
        return;
    }
    wr8(act_targets, found);
    wr8(act_targets + 1, 0);
    BattleActRecordFill(y);
}

/*
 * @routine C2:4095 BattleAttackMayFizzle
 * WHAT IT DOES: The attack has no target in 106 of 256 cases.
 * HOW: A number of 150 or more takes the targets away.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleAttackMayFizzle(void)
{
    if (BattleRandomByte() < 0x96) {
        BattleAttackEffectReturnTwo();
        return;
    }
    BattleAttackNoTargets();
}

/*
 * @routine C2:409C BattleAttackNoTargets
 * WHAT IT DOES: Takes all targets away from the attack.
 * HOW: Clears $A4 and $A5.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleAttackNoTargets(void)
{
    wr8(act_record_hit, 0);
    wr8(act_record_hit + 1, 0);
}

/*
 * @routine C2:40BA BattleAttackEffectReturnTwo
 * WHAT IT DOES: Nothing: the way out for the effects beside it.
 * HOW: Returns.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleAttackEffectReturnTwo(void)
{
}

/*
 * @routine C2:40BB BattleAttackShowAsCommand22
 * WHAT IT DOES: Used by a member, the attack is shown as command $22.
 * HOW: Changes $B5 and sets bit 4 of the record at $A0. Enemies keep theirs.
 * WAITS: no.
 * Entry: y the attacker. Exit: nothing.
 */
void BattleAttackShowAsCommand22(u8 y)
{
    if (y >= FIRST_ENEMY) {
        BattleAttackEffectReturnTwo();
        return;
    }
    wr8(act_shown_kind, 0x22);
    set8(act_record_flags, 0x10);
}

/*
 * @routine C2:40C8 BattleAttackWhereEscapeBarred
 * WHAT IT DOES: In battles that cannot be left (bit 2 of $B1) the attack does nothing but give message 9.
 * HOW: No targets and no second part of the effect.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleAttackWhereEscapeBarred(void)
{
    if (!(rd8(battle_marks) & 0x04)) {
        BattleAttackEffectReturnTwo();
        return;
    }
    BattleAttackNoTargets();
    wr8(attack_effect, 0);
    BattleAttackMessage(0x09);
}

/*
 * @routine C2:40D6 BattleAttackMessage
 * WHAT IT DOES: Sets the message to come after the attack.
 * HOW: Its number goes to $3401.
 * WAITS: no.
 * Entry: a the message. Exit: nothing.
 */
void BattleAttackMessage(u8 a)
{
    wr8(act_message, a);
}

/*
 * @routine C2:40DA BattleAttackSwitchOffElement
 * WHAT IT DOES: Switches one element off for the rest of the battle and says which.
 * HOW: One of those not yet off at $3EC8, by chance; the messages are $37 and on. With all of them off the
 * attack has no target.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleAttackSwitchOffElement(void)
{
    u8 left = 0xFF ^ rd8(elements_switched_off);
    u8 element;

    if (left == 0) {
        BattleAttackNoTargets();
        return;
    }
    element = LO(BattlePickOneBit(left));
    set8(elements_switched_off, element);
    BattleAttackMessage((u8)(BattleHighestBit(element) + 0x37));
}

/*
 * @routine C2:40F1 BattleAttackFourBlows
 * WHAT IT DOES: The attacker strikes four times, each time at somebody by chance.
 * HOW: Three further blows at $3A70 and bit 6 of $BA; the effect is over with that.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleAttackFourBlows(void)
{
    wr8(strikes_left, 3);
    set8(act_aim_bits, 0x40);
    wr8(attack_effect, 0);
}

/*
 * @routine C2:40FE BattleAttackThousand
 * WHAT IT DOES: Makes the damage 1000 for every target, whatever its defence.
 * HOW: Sets the two bits of $11A2 and writes the damage.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleAttackThousand(void)
{
    set8(attack_flags_1, IGNORE_DEFENCE | NOT_SHARED);
    wr8(damage_varies, 0);
    wr16(attack_strength, 1000);
}

/*
 * @routine C2:410F BattleAttackLevelOfOne
 * WHAT IT DOES: Makes the damage the level of one of the targets, by chance, times the attack's power,
 * divided by the number of targets.
 * HOW: One bit drawn from $A2, the level at $3B18, the power at $11A6.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleAttackLevelOfOne(void)
{
    u8 chosen, targets, level;
    u16 whole;

    wr8(damage_varies, 0);
    chosen = BattleSlotOfBit(BattlePickOneBit(rd16(act_record_aimed)));
    targets = BattleCountBits_a16(rd16(act_record_aimed));
    level = rd8(fighter_level + chosen);
    whole = BattleMultiplyBytes(W(level, rd8(attack_power)));
    wr16(attack_strength, BattleDivide(whole, targets).a);
}

/*
 * @routine C2:4136 BattleAttackOnHp
 * WHAT IT DOES: The attack works on HP and not on MP.
 * HOW: Clears the top bit of $11A3.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleAttackOnHp(void)
{
    clear8(attack_flags_2, ON_MP);
}

/*
 * @routine C2:413C BattleAttackDrawFour
 * WHAT IT DOES: Draws one of the targets four times; BattleHitStatePerDraw gives a state for each draw.
 * HOW: The draws are kept at $3A5C, and the same one can come up again.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleAttackDrawFour(void)
{
    int draw;

    for (draw = 6; draw >= 0; draw -= 2) {
        u16 one = BattlePickOneBit(rd16(act_record_hit));

        wr16(targets_drawn + (u32)draw, one);
    }
}

/*
 * @routine C2:414D BattleAttackDropTargets
 * WHAT IT DOES: Leaves out each target half the time.
 * HOW: Takes the bits of two random bytes off $A4 and $A5.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleAttackDropTargets(void)
{
    clear8(act_record_hit, BattleRandomByte());
    clear8(act_record_hit + 1, BattleRandomByte());
}

/*
 * @routine C2:4158 BattleAttackDice
 * WHAT IT DOES: Throws two dice, or three, and makes the damage out of the numbers.
 * HOW: The numbers are multiplied, then by twice the attacker's level at $11AF. The first two come from
 * one random byte and are kept in the halves of $B7; the third, for an attack with 3 or
 * more at $11A8, comes from the frame counter of the game's clock and is kept at $B6, which is $0F
 * without it. If all three are the same the damage is added once more for each point below that
 * number, never above 65535. A plain fight is shown as command $26.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleAttackDice(void)
{
    enum { COMMAND_FIGHT = 0x00, COMMAND_DICE = 0x26 };
    struct r_a16_x16 part;
    u8 roll, pair, second, third, times, factor, command;
    u16 damage;

    wr8(damage_varies, 0);
    set8(attack_flags_3, CANNOT_MISS);
    wr8(act_shown_number, 0x0F);
    roll = BattleRandomByte();
    part = BattleDivide(roll & 0x0F, 6);
    wr8(act_shown_detail, LO(part.x));
    wr8(battle_scratch_1, (u8)(part.x + 1));
    part = BattleDivide(W(HI(part.a), roll), 0x60);
    pair = (LO(part.x) & 0xF0) | rd8(act_shown_detail);
    wr8(act_shown_detail, pair);
    second = (u8)((pair >> 4) + 1);
    wr8(battle_scratch_1, LO(BattleMultiplyBytes(W(second, rd8(battle_scratch_1)))));
    if (rd8(attack_hit_rate) >= 3) {
        third = LO(BattleDivide(rd8(play_time_frames), 6).x);
        wr8(act_shown_number, third);
        wr8(battle_scratch_1, LO(BattleMultiplyBytes(W(third + 1, rd8(battle_scratch_1)))));
    }

    times = 0;
    third = rd8(act_shown_number);
    pair = (u8)(third << 4) | rd8(act_shown_number);
    if (pair == rd8(act_shown_detail)) {
        times = rd8(act_shown_number);
    }
    factor = rd8(battle_scratch_1);
    damage = BattleMultiplyBytes(W(factor, rd8(attack_level) << 1));
    wr16(battle_scratch_1, damage);
    do {
        bool over = false;

        wr16(attack_strength, damage);
        damage = rd16(battle_scratch_1);
        damage = add16(damage, rd16(attack_strength), &over);
        if (over) {
            damage = 0xFFFF;
        }
        times--;
    } while (!(times & 0x80));

    command = rd8(act_shown_kind);
    if (command == COMMAND_FIGHT) {
        command = COMMAND_DICE;
    }
    wr8(act_shown_kind, command);
}

/*
 * @routine C2:41E6 BattleAttackLostHp
 * WHAT IT DOES: Makes the damage the HP the attacker has lost.
 * HOW: The most he can have less what he has.
 * WAITS: no.
 * Entry: y the attacker. Exit: nothing.
 */
void BattleAttackLostHp(u8 y)
{
    u16 lost;

    wr8(damage_varies, 0);
    lost = rd16(fighter_hp_most + y);
    wr16(attack_strength, (u16)(lost - rd16(fighter_hp + y)));
}

/*
 * @routine C2:41F6 BattleAttackPassHelpless
 * WHAT IT DOES: Leaves out targets who could not take part: stone, asleep, frozen, stopped or hidden ones.
 * HOW: Bits $8040 of $3EE4 and $2210 of $3EF8. Also sets bit 4 of $3A46.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleAttackPassHelpless(void)
{
    int battler;

    set8(aim_exceptions, 0x10);
    for (battler = LAST_BATTLER; battler >= 0; battler -= 2) {
        u32 at = (u32)battler;

        if ((rd16(fighter_states_1 + at) & 0x8040) || (rd16(fighter_states_2 + at) & 0x2210)) {
            u16 bit = rd16(battler_bit + at);

            clear16(act_record_aimed, bit);
            clear16(act_record_hit, bit);
        }
    }
}

/*
 * @routine C2:421B BattleAttackHpThenMp
 * WHAT IT DOES: An attack in two parts, one on HP and one on MP.
 * HOW: Each time it turns the MP bit of $11A3 over. When that makes it MP, the command becomes $12, which
 * shows nothing; when it makes it HP, another blow is asked for and the power quartered.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleAttackHpThenMp(void)
{
    u8 kind = rd8(attack_flags_2) ^ ON_MP;

    wr8(attack_flags_2, kind);
    if (kind & ON_MP) {
        wr8(act_shown_kind, 0x12);
        return;
    }
    inc8(strikes_left);
    wr8(attack_power, rd8(attack_power) >> 1);
    wr8(attack_power, rd8(attack_power) >> 1);
}

/*
 * @routine C2:4234 BattleAttackGiveSelfForOthers
 * WHAT IT DOES: The attacker gives himself up for the others: he leaves the field without HP and MP and is
 * not among the targets.
 * HOW: Only the low byte of his bit is used, so it is for members. He is marked to be hidden and to die.
 * WAITS: no.
 * Entry: y the attacker, c goes into the note of who killed him. Exit: nothing.
 */
void BattleAttackGiveSelfForOthers(u8 y, bool c)
{
    u8 bit = rd8(battler_bit + y);

    clear8(act_record_aimed, bit);
    clear8(act_record_hit, bit);
    set8(battlers_going, bit);
    BattleTakeOutOfFight(y, y, c);
    wr16(fighter_hp + y, 0);
    wr16(fighter_mp + y, 0);
    BattleAttackEffectReturnThree();
}

/*
 * @routine C2:424A BattleAttackEffectReturnThree
 * WHAT IT DOES: Nothing: the way out for the effects beside it.
 * HOW: Returns.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleAttackEffectReturnThree(void)
{
}

/*
 * @routine C2:424B BattleAttackAimAtSeized
 * WHAT IT DOES: Aims the attack at the member the attacker has seized, and it cannot miss. If he holds nobody
 * it has no target.
 * HOW: $3358 has the seized one, with the top bit set for none.
 * WAITS: no.
 * Entry: y the attacker. Exit: nothing.
 */
void BattleAttackAimAtSeized(u8 y)
{
    u8 seized;

    BattleAttackNoTargets();
    set8(attack_flags_3, CANNOT_MISS);
    seized = rd8(seized_one + y);
    if (seized & 0x80) {
        BattleAttackEffectReturnThree();
        return;
    }
    wr8(act_targets, rd8(battler_bit + seized));
    wr8(act_targets + 1, 0);
    BattleActRecordFill(y);
}

/*
 * @routine C2:4263 BattleAttackShareOwnHp
 * WHAT IT DOES: Gives the others the attacker's HP, shared among them. He is not a target himself.
 * HOW: His HP divided by the number of targets less one. Alone, he divides by zero; as he is
 * no target then, it does no harm.
 * WAITS: no.
 * Entry: y the attacker. Exit: nothing.
 */
void BattleAttackShareOwnHp(u8 y)
{
    u8 others;
    u16 hp;

    set8(attack_flags_1, IGNORE_DEFENCE | NOT_SHARED);
    wr8(damage_varies, 0);
    clear16(act_record_hit, rd16(battler_bit + y));
    others = (u8)(rd8(target_count) - 1);
    hp = rd16(fighter_hp + y);
    wr16(attack_strength, BattleDivide(hp, others).a);
}

/*
 * @routine C2:4280 BattleAttackQuarterDamage
 * WHAT IT DOES: Quarters the damage.
 * HOW: Halves it and falls into BattleAttackHalfDamage.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleAttackQuarterDamage(void)
{
    wr16(attack_strength, rd16(attack_strength) >> 1);
    BattleAttackHalfDamage();
}

/*
 * @routine C2:4285 BattleAttackHalfDamage
 * WHAT IT DOES: Halves the damage.
 * HOW: One shift of $11B0.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleAttackHalfDamage(void)
{
    wr16(attack_strength, rd16(attack_strength) >> 1);
}

/*
 * @routine C2:428B BattleAttackOneNotProtected
 * WHAT IT DOES: Aims the attack at one of its targets by chance, if possible not at an enemy protected
 * from being killed at once.
 * HOW: Enemies with bit 2 of $3C80 are left out of the draw, unless there are no others.
 * WAITS: no.
 * Entry: y the attacker. Exit: nothing.
 */
void BattleAttackOneNotProtected(u8 y)
{
    int enemy;
    u16 open;

    set8(battle_start_marks, 0x10);
    wr16(battle_scratch_1, rd16(act_record_aimed));
    for (enemy = 0x0A; enemy >= 0; enemy -= 2) {
        u32 at = (u32)enemy;

        if (rd16(monster_traits + 8 + at) & 0x0004) {
            clear16(battle_scratch_1, rd16(battler_bit + 8 + at));
        }
    }
    open = rd16(battle_scratch_1);
    if (open == 0) {
        open = rd16(act_record_aimed);
    }
    wr16(act_targets, BattlePickOneBit(open));
    BattleActRecordFill(y);
}

/*
 * @routine C2:42B7 BattleAttackOnlyReflecting
 * WHAT IT DOES: Leaves out every target without the state Reflect.
 * HOW: The top bit of $3EF8, read as the high byte of the word one below it.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleAttackOnlyReflecting(void)
{
    int battler;

    for (battler = LAST_BATTLER; battler >= 0; battler -= 2) {
        u32 at = (u32)battler;

        if (!(rd16(fighter_states_1 + 19 + at) & 0x8000)) {
            clear16(act_record_hit, rd16(battler_bit + at));
        }
    }
}

/*
 * @routine C2:42CA BattleAttackQuick
 * WHAT IT DOES: Gives the attacker two turns of his own while everybody else stands still.
 * HOW: His place goes to $3404 and the turns to $3402. If this is going on already it misses him.
 * WAITS: no.
 * Entry: y the attacker. Exit: nothing.
 */
void BattleAttackQuick(u8 y)
{
    if (rd8(quick_turns) & 0x80) {
        wr8(quick_battler, y);
        wr8(quick_turns, 2);
        return;
    }
    set16(targets_missed, rd16(battler_bit + y));
}
