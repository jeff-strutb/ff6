/* The start of the commands that strike: Fight, Capture, Steal, SwdTech, Blitz, Jump, and Umaro's ways. */
#include "ff6.h"

/*
 * A start routine sets out the attack at 11A0 to 11AF and the special cases at 3400 to
 * 341F, then hands over to C2:317B, which carries the attack out. Its message number at
 * 3412 names the kind of caption shown.
 */
enum {
    FIRST_MONSTER = 8,
    LAST_CHARACTER = 6,
    /* attack_flags_1 and attack_flags_3, what kind of attack it is */
    PHYSICAL = 0x01, IGNORES_DEFENSE = 0x20, CANNOT_MISS = 0x20,
    /* characters, as battler_character numbers them */
    WHO_MOG = 0x0A, WHO_GOGO = 0x0C, WHO_UMARO = 0x0D
};

/* Hand the attack over; x stays the attacker. */
static struct r_x8_y8 strike(u16 a, u8 attacker, u8 y)
{
    return (struct r_x8_y8){ attacker, BattleCarryOutAttack(a, attacker, y).y };
}

/*
 * @routine C2:1512 BattleJumpSpearCheck
 * WHAT IT DOES: Doubles a jump's damage for a spear in the hand.
 * HOW: Items $1D to $24 set the damage step BD to 2.
 * WAITS: no.
 * Entry: item, what the hand holds. Exit: nothing.
 */
void BattleJumpSpearCheck(u8 item)
{
    enum { FIRST_SPEAR = 0x1D, AFTER_SPEARS = 0x25 };

    if (item >= FIRST_SPEAR && item < AFTER_SPEARS) {
        wr8(strength_steps + 1, 2);
    }
    BattleCommandIdle();
}

/*
 * @routine C2:151E BattleCommandIdle
 * WHAT IT DOES: Nothing: the start of the commands that do nothing, and a shared return.
 * HOW: Returns.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleCommandIdle(void)
{
}

/*
 * @routine C2:1591 BattleCommandSteal
 * WHAT IT DOES: Starts Steal.
 * HOW: The plain settings of a command, with special effect $A4.
 * WAITS: no.
 * Entry: a, its high byte goes on to the attack; actor. Exit: x the actor, y as the attack leaves
 * it.
 */
struct r_x8_y8 BattleCommandSteal(u16 a, u8 actor)
{
    enum { EFFECT_STEAL = 0xA4 };

    a = BattleLoadBareCommand(a);
    wr8(attack_effect, EFFECT_STEAL);
    return strike(W(HI(a), EFFECT_STEAL), actor, actor);
}

/*
 * @routine C2:159D BattleCommandBlitz
 * WHAT IT DOES: Starts Blitz.
 * HOW: B6 holds the Blitz's spell number, or has its top bit set when the buttons were
 * wrong: then the message $43 is shown and the first Blitz, $5D, stands in with bit 0 of B3
 * cleared. The attack is loaded under the full number, while B6 keeps it counted from $5D.
 * WAITS: no.
 * Entry: actor. Exit: x the actor, y as the attack leaves it.
 */
struct r_x8_y8 BattleCommandBlitz(u8 actor)
{
    enum { FIRST_BLITZ = 0x5D, MESSAGE_WRONG_BUTTONS = 0x43 };
    struct r_a16_c r;
    u8 spell;

    if (rd8(act_shown_number) & 0x80) {
        clear8(act_switches_2, 0x01);
        wr8(act_message, MESSAGE_WRONG_BUTTONS);
        wr8(act_shown_number, FIRST_BLITZ);
    } else {
        wr8(announce_kind, 8);
    }
    spell = rd8(act_shown_number);
    wr8(act_shown_number, (u8)(spell - FIRST_BLITZ));
    r = BattleLoadWithCommand(spell);
    BattleTakeAttackerStrength(actor);
    return strike(r.a, actor, actor);
}

/*
 * @routine C2:15C8 BattleCommandFight
 * WHAT IT DOES: Starts Fight, and once in a while turns it into a desperate last attack.
 * HOW: That takes a character near death who is not muddled, does not show his image, is no
 * zombie and has not vanished, a battle at least 768 steps old, a monster aimed at, a
 * chance of one in sixteen, and that he has not done it in this battle (3F2F). The attack is spell
 * $F0 plus the character's number; Gogo (12) has number 11, and Mog (10) is the last who
 * has his own: from 11 on it stays a plain Fight.
 * WAITS: no.
 * Entry: actor. Exit: x and y as the attack leaves them.
 */
struct r_x8_y8 BattleCommandFight(u8 actor)
{
    enum { NEAR_DEATH = 0x02, IMAGE_OR_MUDDLED = 0x24, ZOMBIE_OR_VANISHED = 0x12, FIRST_SPELL = 0xF0 };
    u8 state;
    u8 mark;
    u8 done;
    u8 who;

    if (actor >= FIRST_MONSTER || rd8(clock_steps + 1) < 3) {
        return BattleCommandCapture(actor);
    }
    state = rd8(fighter_states_1 + 1 + actor);
    if (!(state & NEAR_DEATH) || (state & IMAGE_OR_MUDDLED)) {
        return BattleCommandCapture(actor);
    }
    if (rd8(fighter_states_1 + actor) & ZOMBIE_OR_VANISHED) {
        return BattleCommandCapture(actor);
    }
    if (rd8(act_targets + 1) == 0) {
        return BattleCommandCapture(actor);
    }
    if (BattleRandomByte() & 0x0F) {
        return BattleCommandCapture(actor);
    }
    mark = rd8(battler_bit + actor);
    done = rd8(last_stand_used);
    wr8(last_stand_used, done | mark);
    if (done & mark) {
        return BattleCommandCapture(actor);
    }
    who = rd8(battler_character + actor);
    if (who == WHO_GOGO) {
        who = WHO_GOGO - 1;
    } else if (who > WHO_MOG) {
        return BattleCommandCapture(actor);
    }
    wr8(act_shown_number, who | FIRST_SPELL);
    clear8(battle_start_marks, 0x10);
    return BattleFightAsMagic(actor);
}

/*
 * @routine C2:1610 BattleCommandCapture
 * WHAT IT DOES: Starts Capture, and any Fight that stays a plain one.
 * HOW: Umaro has his own ways; everyone else strikes with his weapons.
 * WAITS: no.
 * Entry: actor. Exit: x and y as the attack leaves them.
 */
struct r_x8_y8 BattleCommandCapture(u8 actor)
{
    if (actor < FIRST_MONSTER) {
        u8 who = rd8(battler_character + actor);

        if (who == WHO_UMARO) {
            return BattleUmaroChoose(actor);
        }
    }
    return BattleStrikeWithWeapons(actor);
}

/*
 * @routine C2:161B BattleStrikeWithWeapons
 * WHAT IT DOES: Starts an attack with the weapons in the hands.
 * HOW: 3A70 gets how many more blows follow, 1 for both hands, or 7 for one who strikes
 * four times (bit 0 of 3C58). The targets are gone over again, and 3413 keeps the command
 * for each blow.
 * WAITS: no.
 * Entry: actor. Exit: x the actor, y as the attack leaves it.
 */
struct r_x8_y8 BattleStrikeWithWeapons(u8 actor)
{
    u16 a;
    u8 command;

    wr8(strikes_left, (rd8(fight_relics + actor) & 0x01) ? 7 : 1);
    BattleTargetsStanding();
    a = BattleKeepOrTakeTargets();
    clear8(act_switches, 0x02);
    command = rd8(act_shown_kind);
    wr8(blow_command, command);
    return strike(W(HI(a), command), actor, actor);
}

/*
 * @routine C2:163B BattleUmaroChoose
 * WHAT IT DOES: Chooses how Umaro attacks this time.
 * HOW: Relic $C6 lets him throw a companion, if another character stands; relic $C5 lets
 * him raise a storm. The two bits make one of four rows of chances (from row $C0 of the
 * table that C2:5247 reads), and what comes up picks the way: throw, storm, charge or fight.
 * WAITS: no.
 * Entry: actor. Exit: x and y as the attack leaves them.
 */
struct r_x8_y8 BattleUmaroChoose(u8 actor)
{
    enum { RELIC_THROW = 0xC6, RELIC_STORM = 0xC5 };
    struct r_a16_x8 way;
    u8 can;
    u8 index;

    wr8(states_to_set_2, 0);
    if (rd8(relics_worn + actor) == RELIC_THROW || rd8(relics_worn + 1 + actor) == RELIC_THROW) {
        u8 others = rd8(battler_bit + actor);

        if (others != rd8(members_able)) {
            set8(states_to_set_2, 0x04);
        }
    }
    if (rd8(relics_worn + actor) == RELIC_STORM || rd8(relics_worn + 1 + actor) == RELIC_STORM) {
        set8(states_to_set_2, 0x08);
    }
    can = rd8(states_to_set_2);
    way = BattlePickByWeights((u8)((can | 0x30) << 2), can);
    index = (u8)(way.x << 1);
    return BattleUmaroAttackTable(index, W(HI(way.a), index), actor);
}

/*
 * @routine C2:167E BattleUmaroCharge
 * WHAT IT DOES: Umaro charges with his whole body.
 * HOW: Both hands' power in one blow that ignores defense, shown as command $23.
 * WAITS: no.
 * Entry: a, its high byte goes on to the attack; actor. Exit: x the actor, y as the attack leaves
 * it.
 */
struct r_x8_y8 BattleUmaroCharge(u16 a, u8 actor)
{
    enum { SHOWN_AS_CHARGE = 0x23 };

    a = BattleBothHandsPower(a, actor);
    set8(attack_flags_1, IGNORES_DEFENSE);
    clear8(act_switches, 0x02);
    wr8(act_shown_kind, SHOWN_AS_CHARGE);
    return strike(W(HI(a), SHOWN_AS_CHARGE), actor, actor);
}

/*
 * @routine C2:1692 BattleUmaroThrow
 * WHAT IT DOES: Umaro throws a companion at the monsters.
 * HOW: Among the other characters standing, hidden ones are left out, and one who sleeps
 * or is muddled ($A0 of 3EE5) becomes the only choice. With nobody left he charges
 * instead. One is picked by chance and becomes the attacker: his two hands' power is added
 * to Umaro's. Each sum stops at its limit, the first at $FE with the carry that the next
 * one takes in. For Mog, number 10, the compare leaves a carry too, so he counts one more;
 * for any number above 10 as well. The throw wakes the one thrown and clears his head.
 * WAITS: no.
 * Entry: a, its high byte goes on to the attack; actor. Exit: x the one thrown, y as the attack
 * leaves it.
 */
struct r_x8_y8 BattleUmaroThrow(u16 a, u8 actor)
{
    enum { SHOWN_AS_THROW = 0x24, ASLEEP_OR_MUDDLED = 0xA0, HIDDEN = 0x20 };
    u16 pick;
    u8 choice;
    u8 thrown;
    u8 who;
    u8 power;
    u8 state;
    bool carry;
    int slot;

    (void)BattleBothHandsPower(a, actor);
    choice = rd8(battler_bit + actor);
    choice ^= rd8(members_able);
    for (slot = LAST_CHARACTER; slot >= 0; slot -= 2) {
        if (!(choice & rd8(battler_bit + slot))) {
            continue;
        }
        if (rd8(fighter_states_2 + 1 + slot) & HIDDEN) {
            choice ^= rd8(battler_bit + slot);
        } else if (rd8(fighter_states_1 + 1 + slot) & ASLEEP_OR_MUDDLED) {
            choice = rd8(battler_bit + slot);
        }
    }
    if (choice == 0) {
        return BattleUmaroCharge(0, actor);
    }
    pick = BattlePickOneBit(choice);
    thrown = BattleSlotOfBit(pick);

    who = rd8(battler_character + thrown);
    if (who == WHO_MOG) {
        clear8(act_switches_2, 0x02);
    }
    carry = who >= WHO_MOG;
    power = rd8(weapon_power + thrown);
    power = add8(power, rd8(weapon_power + 1 + thrown), &carry);
    if (carry) {
        power = 0xFE;
    }
    power = add8(power, rd8(attack_power), &carry);
    if (carry) {
        power = 0xFF;
    }
    wr8(attack_power, power);
    wr8(act_shown_kind, SHOWN_AS_THROW);
    set8(attack_flags_1, IGNORES_DEFENSE);
    clear8(act_switches, 0x02);
    set8(act_aim_bits, 0x01);
    state = rd8(fighter_states_1 + 1 + thrown) & ASLEEP_OR_MUDDLED;
    state |= rd8(states_clear_marked_1 + 1 + thrown);
    wr8(states_clear_marked_1 + 1 + thrown, state);
    return strike(W(HI(pick), state), thrown, thrown);
}

/*
 * @routine C2:170D BattleUmaroStorm
 * WHAT IT DOES: Umaro raises a storm.
 * HOW: Spell $54, with the mark at 3415 cleared.
 * WAITS: no.
 * Entry: actor. Exit: x and y as the attack leaves them.
 */
struct r_x8_y8 BattleUmaroStorm(u8 actor)
{
    enum { SPELL_STORM = 0x54 };

    wr8(targets_as_aimed, 0);
    wr8(act_shown_number, SPELL_STORM);
    return BattleFightAsMagic(actor);
}

/*
 * @routine C2:1714 BattleFightAsMagic
 * WHAT IT DOES: Carries the spell in B6 out in place of a Fight.
 * HOW: The command becomes 2, Magic.
 * WAITS: no.
 * Entry: actor. Exit: x and y as the attack leaves them.
 */
struct r_x8_y8 BattleFightAsMagic(u8 actor)
{
    enum { COMMAND_MAGIC = 2 };

    wr8(act_shown_kind, COMMAND_MAGIC);
    return BattleCommandSpell(actor);
}

/*
 * @routine C2:17C7 BattleBothHandsPower
 * WHAT IT DOES: Sets out an attack with the power of both hands together.
 * HOW: The plain settings of a command, then the two powers' sum, 255 at most, the
 * attacker's level and his strength.
 * WAITS: no.
 * Entry: a; attacker. Exit: a, its high byte as the settings left it.
 */
u16 BattleBothHandsPower(u16 a, u8 attacker)
{
    bool over = false;
    u8 power;
    u8 strength;

    a = BattleLoadBareCommand(a);
    power = rd8(weapon_power + attacker);
    power = add8(power, rd8(weapon_power + 1 + attacker), &over);
    if (over) {
        power = 0xFF;
    }
    wr8(attack_power, power);
    wr8(attack_level, rd8(fighter_level + attacker));
    strength = rd8(fighter_strength + attacker);
    wr8(attack_stat, strength);
    return W(HI(a), strength);
}

/*
 * @routine C2:17E5 BattleCommandPossess
 * WHAT IT DOES: Starts Possess.
 * HOW: The attack goes with the command; it cannot miss by itself and has special effect $A0.
 * WAITS: no.
 * Entry: a, the number handed on to the loader; actor. Exit: x the actor, y as the attack leaves
 * it.
 */
struct r_x8_y8 BattleCommandPossess(u8 a, u8 actor)
{
    enum { EFFECT_POSSESS = 0xA0 };
    struct r_a16_c r = BattleLoadWithCommand(a);

    set8(attack_flags_3, CANNOT_MISS);
    wr8(attack_effect, EFFECT_POSSESS);
    return strike(W(HI(r.a), EFFECT_POSSESS), actor, actor);
}

/*
 * @routine C2:17F6 BattleCommandJump
 * WHAT IT DOES: Starts the landing of a Jump.
 * HOW: One hand's weapon is chosen: the only one that has power, or either by chance. The
 * choice goes in the carry to C2:299F, which sets the blow out. The blow
 * cannot miss and is half as strong again, twice with a spear in either hand. With the
 * relic in bit 7 of 3C44 there may be more jumps: one more always, two in one case of four,
 * three in one of sixteen. The jumper is on the field again.
 * WAITS: no.
 * Entry: a, the number handed on to the loader; actor. Exit: x the actor, y as the attack leaves
 * it.
 */
struct r_x8_y8 BattleCommandJump(u8 a, u8 actor)
{
    enum { JUMPS_AGAIN = 0x80, HIDDEN = 0x20 };
    struct r_a16_c r = BattleLoadWithCommand(a);
    bool left_hand = r.c;
    u8 state;

    if (rd8(weapon_power + 1 + actor) != 0) {
        left_hand = true;
        if (rd8(weapon_power + actor) != 0) {
            left_hand = BattleTossCoin();
        }
    }
    BattleLoadWeapon(actor, left_hand);
    wr8(attack_flags_3, CANNOT_MISS);
    set8(act_switches_2, 0x20);
    inc8(strength_steps + 1);
    BattleJumpSpearCheck(rd8(weapon_held + actor));
    BattleJumpSpearCheck(rd8(weapon_held + 1 + actor));
    if (rd8(damage_relics + actor) & JUMPS_AGAIN) {
        u8 chance;

        dec8(jump_goes_on);
        chance = BattleRandomByte();
        inc8(strikes_left);
        if (chance < 0x40) {
            inc8(strikes_left);
            if (chance < 0x10) {
                inc8(strikes_left);
            }
        }
    }
    state = rd8(fighter_states_2 + 1 + actor) & (u8)~HIDDEN;
    wr8(fighter_states_2 + 1 + actor, state);
    return strike(W(HI(r.a), state), actor, actor);
}

/*
 * @routine C2:1847 BattleCommandSwordTech
 * WHAT IT DOES: Starts SwdTech.
 * HOW: The techniques are spells from $55 on; B6 keeps the number counted from there. The
 * second one, a counter, works in two steps, told apart by bit 0 of 3E4C: the first time
 * the attack is only a stance (no power, not physical, cannot miss, top bit of B6 set),
 * the second time the blow itself, without the usual step forward (bit 4 of B0).
 * WAITS: no.
 * Entry: actor. Exit: x the actor, y as the attack leaves it.
 */
struct r_x8_y8 BattleCommandSwordTech(u8 actor)
{
    enum { FIRST_TECHNIQUE = 0x55, COUNTER = 1, STANDS_READY = 0x01, CAPTION = 4 };
    struct r_a16_c r;
    u8 spell = rd8(act_shown_number);

    wr8(act_shown_number, (u8)(spell - FIRST_TECHNIQUE));
    r = BattleLoadWithCommand(spell);
    BattleTakeAttackerStrength(actor);
    if (rd8(act_shown_number) == COUNTER) {
        u8 stance = rd8(battler_act_marks + actor) ^ STANDS_READY;

        wr8(battler_act_marks + actor, stance);
        if (stance & STANDS_READY) {
            wr8(act_shown_number, (u8)(rd8(act_shown_number) >> 1 | 0x80));
            wr8(attack_power, 0);
            set8(attack_flags_3, CANNOT_MISS);
            clear8(attack_flags_1, PHYSICAL);
            return strike(W(HI(r.a), PHYSICAL), actor, actor);
        }
        clear8(battle_start_marks, 0x10);
    }
    wr8(announce_kind, CAPTION);
    return strike(W(HI(r.a), CAPTION), actor, actor);
}
