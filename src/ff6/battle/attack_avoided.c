/* Whether an attack misses the battler it is aimed at. */
#include "ff6.h"

enum {
    FIRST_MONSTER = 8,
    /* fighter_states_1 */
    VANISHED = 0x10, SPOILS_GUARD = 0x1A,
    /* attack_flags_1: kinds of attack */
    PHYSICAL = 0x01, INSTANT_DEATH = 0x02, SPARES_UNDEAD = 0x04,
    /* attack_flags_3: how the hit is decided */
    NEVER_MISSES = 0x20, BY_LEVEL = 0x40, BY_STAMINA = 0x10
};

/* Is a battler free of two sets of states, those in the word at 3EE4 and those in the word at 3EF8? */
static bool free_of(u8 slot, u16 first_states, u16 later_states)
{
    return BattleStatusNoneOf(slot, later_states, first_states);
}

/* The miss itself, with nothing told about it. */
static bool miss(void)
{
    return true;
}

/* A miss that is shown and noted. */
static bool plain_miss(u8 target)
{
    set8(act_switches, 0x02);
    wr8(blow_spell, 0);
    if (rd8(misses_shown) != 0) {
        set16(targets_missed, rd16(battler_bit + target));
    }
    return miss();
}

/*
 * The target gets out of the way. A character who can still move may have a guard of his
 * own shown instead of a miss: from number 6 on the attack counts as a hit but brings none
 * of its states.
 */
static bool avoid(u8 target)
{
    if (!(rd8(fighter_states_1 + target) & SPOILS_GUARD) && target < FIRST_MONSTER) {
        if (BattlePickGuard(target) >= 6) {
            int i;

            for (i = 3; i >= 0; i--) {
                wr8(attack_states + i, 0);
            }
            return false;
        }
    }
    return plain_miss(target);
}

/* The roll of hit rate against the target's block. True when the attack misses. */
static bool roll_misses(u8 attacker, u8 target)
{
    u16 mark;
    u16 product;
    u8 hit_rate;
    u8 block;
    u8 chance;
    bool weapon;

    if (!free_of(target, 0x8040, 0x0210)) {
        return false;
    }
    mark = rd16(battler_bit + target);
    if (mark & rd16(struck_in_back)) {
        return false;
    }
    hit_rate = rd8(attack_hit_rate);
    if (hit_rate == 0xFF) {
        return false;
    }
    wr8(battle_scratch_1, hit_rate);

    weapon = (rd8(attack_flags_1) & PHYSICAL) != 0;
    if (weapon) {
        /* This look overwrites the answer of the one before: from here on `weapon` is false. */
        weapon = (rd8(battler_act_marks + target) & 0x01) != 0;
        if (weapon) {
            return false;
        }
        if (rd8(fighter_states_1 + 1 + target) & 0x04) {
            if (BattleRandomByte() < 0x40) {
                wr8(states_clear_marked_1 + 1 + target, rd8(states_clear_marked_1 + 1 + target) | 0x04);
            }
            return plain_miss(target);
        }
    }

    block = rd8(evasion_let_through + target);
    if (!weapon) {
        block = rd8(magic_let_through + target);
    }
    if (weapon) {
        if (rd8(fighter_states_1 + attacker) & 0x01) {
            wr8(battle_scratch_1, rd8(battle_scratch_1) >> 1);
        }
        if (rd8(fight_relics + target) & 0x04) {
            wr8(battle_scratch_1, rd8(battle_scratch_1) >> 1);
        }
        if (!free_of(target, 0x2003, 0x0404)) {
            u8 rate = rd8(battle_scratch_1);
            bool carry = (rate & 0x02) != 0;

            rate = add8(rate >> 2, rd8(battle_scratch_1), &carry);
            wr8(battle_scratch_1, carry ? 0xFF : rate);
        }
        if (!free_of(target, 0x4204, 0x0008)) {
            u8 rate = rd8(battle_scratch_1);

            wr8(battle_scratch_1, rd8(battle_scratch_1) >> 1);
            wr8(battle_scratch_1, rd8(battle_scratch_1) >> 1);
            wr8(battle_scratch_1, (u8)(rate - rd8(battle_scratch_1)));
        }
    }

    product = BattleMultiplyBytes(W(block, rd8(battle_scratch_1)));
    wr8(battle_scratch_1, HI(product));
    chance = LO(BattleRandomBelow(100));
    if (chance < rd8(battle_scratch_1)) {
        return false;
    }
    return avoid(target);
}

/* Goes through everything that decides, in the original's order. True when the attack misses. */
static bool attack_misses(u8 attacker, u8 target)
{
    u8 command;
    u8 how;

    if ((rd8(act_switches_2) & 0x80) && (rd8(fighter_states_1 + target) & VANISHED)) {
        if (!(rd8(attack_flags_3) & BY_LEVEL)) {
            if (rd8(attack_flags_1) & PHYSICAL) {
                return avoid(target);
            }
            return false;
        }
        wr8(states_clear_marked_1 + target, rd8(states_clear_marked_1 + target) | VANISHED);
    }
    if (!(rd8(attack_flags_2) & 0x02) && (rd8(fighter_states_2 + target) & 0x80)) {
        set16(act_record_bounced, rd16(battler_bit + target));
        return miss();
    }
    if ((rd8(attack_flags_1) & INSTANT_DEATH) && (rd8(fighter_marks_2 + target) & 0x04)) {
        return avoid(target);
    }
    if (rd8(attack_flags_1) & SPARES_UNDEAD) {
        u8 states = rd8(fighter_states_1 + target);

        if (!((states ^ rd8(battler_nature + target)) & 0x80)) {
            return avoid(target);
        }
    }

    command = rd8(act_shown_kind);
    if ((command == 0 || command == 6) && rd8(attack_effect) == 0 && rd8(target_count) == 1 && target < FIRST_MONSTER) {
        u8 golem;

        if ((rd8(fighter_states_2 + 1 + target) & 0x40) && BattleTossCoin()) {
            wr8(states_to_set_2, 0x40);
            return avoid(target);
        }
        golem = rd8(golem_hit_points);
        golem |= rd8(golem_hit_points + 1);
        if (golem != 0) {
            wr8(states_to_set_2, 0x20);
            return avoid(target);
        }
    }

    how = rd8(attack_flags_3);
    if (how & NEVER_MISSES) {
        return false;
    }
    if (how & BY_LEVEL) {
        u8 divisor = rd8(attack_hit_rate);

        if (LO(BattleDivide(rd8(fighter_level + target), divisor).x) != 0) {
            return plain_miss(target);
        }
        return false;
    }
    if (how & BY_STAMINA) {
        if (BattleRollStaminaGuard(target)) {
            return avoid(target);
        }
        return false;
    }
    return roll_misses(attacker, target);
}

/*
 * @routine C2:220D BattleAttackAvoided
 * WHAT IT DOES: Decides whether an attack misses one battler.
 * HOW: In turn: one who has vanished is missed by blows and never by magic, unless the
 * attack goes by level, which ends the state; Reflect throws back what can be thrown back;
 * instant death fails against the protected, and some attacks against the undead; a plain
 * Fight or Capture at one single character may be taken by his dog (even chance) or by
 * the golem; attacks that never miss hit; those by level hit when the level divides evenly
 * by the hit rate; those by stamina have their own roll; the rest set hit rate times block
 * against a number up to 99, with a rate of $FF, a blow in the back, and a target asleep,
 * stopped, stone or frozen always hit. Images take a blow and go in one case of four.
 * An original bug: the carry that should tell a blow from magic is lost on the way, so
 * the block against magic is always the one used, and blindness and the like never count.
 * WAITS: no.
 * Entry: attacker, its slot; target. Exit: true if it misses.
 */
bool BattleAttackAvoided(u8 attacker, u8 target)
{
    wr8(states_to_set_2, 0);
    return attack_misses(attacker, target);
}
