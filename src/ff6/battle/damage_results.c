/* What a blow does to hit points and magic points, and who steps in front of whom. */
#include "ff6.h"

enum {
    LAST_SLOT = 0x12,           /* ten battlers, two bytes apart: characters 0 to 6, monsters 8 to 18 */
    LAST_CHARACTER = 6,
    LAST_MONSTER = 0x0A,
    FIRST_MONSTER = 8,
    NOBODY = 0xFF
};

/*
 * @routine C2:123B BattleCoverPickGuard
 * WHAT IT DOES: Lets another battler take a blow in place of the one aimed at.
 * HOW: Not when B2 has bit $0002 or nobody is aimed at. First the one that 336C names as
 * the target's own guard is tried. Then, if the target is near death, not vanished and
 * not held by anyone, all of its side (without itself and the attacker) who carry the
 * covering relic (bit 6 of 3C58) are tried. F2 and F4 keep the best guard so far, the one
 * with the most hit points; the best one becomes the target in B8. Once one has
 * stepped in no other does.
 * WAITS: no.
 * Entry: attacker; target as the caller has it. Exit: the slot of the one first aimed at.
 */
u8 BattleCoverPickGuard(u8 attacker, u8 target)
{
    enum { NEAR_DEATH = 0x0200, VANISHED = 0x0010, COVERS = 0x0040 };
    u16 aimed;
    u16 status;
    u16 self;
    u8 guard;
    int slot;

    if (rd16(act_switches) & 0x0002) {
        return target;
    }
    aimed = rd16(act_targets);
    if (aimed == 0) {
        return target;
    }
    wr8(states_to_clear_1, NOBODY);
    target = BattleSlotOfBit(aimed);
    wr8(states_held_1, target);
    wr16(battle_scratch_3, 0);
    guard = rd8(protected_by + target);
    if (!(guard & 0x80)) {
        BattleCoverTryGuard(guard);
        BattleCoverStepIn(target);
    }

    status = rd16(fighter_states_1 + target);
    if (!(status & NEAR_DEATH) || (status & VANISHED)) {
        return target;
    }
    if (!(rd16(seized_one + target) & 0x8000)) {
        return target;
    }
    wr16(battle_scratch_2, target < FIRST_MONSTER ? 0x000F : 0x3F00);
    self = rd16(battler_bit + target);
    self |= rd16(battler_bit + attacker);
    clear16(battle_scratch_2, self);
    for (slot = LAST_SLOT; slot >= 0; slot -= 2) {
        if (rd16(fight_relics + slot) & COVERS) {
            u16 mark = rd16(battler_bit + slot);

            if (mark & rd16(battle_scratch_2)) {
                BattleCoverTryGuard((u8)slot);
            }
        }
    }
    if (rd16(battle_scratch_3) != 0) {
        BattleCoverStepIn(target);
    }
    return target;
}

/*
 * @routine C2:12A8 BattleCoverStepIn
 * WHAT IT DOES: Puts the guard found in the target's place.
 * HOW: Only if there is one and the target still stands there itself. F8 becomes the
 * guard, A8 the number of the one saved, and B8 the guard's bit.
 * WAITS: no.
 * Entry: target, the slot of the one aimed at. Exit: nothing.
 */
void BattleCoverStepIn(u8 target)
{
    u8 guard = rd8(states_to_clear_1);

    if ((guard & 0x80) || target != rd8(states_held_1)) {
        return;
    }
    wr8(states_held_1, guard);
    wr8(act_record_covered, target);
    wr16(act_record_covered, (u16)(rd16(act_record_covered) >> 1));
    wr16(act_targets, rd16(battler_bit + guard));
}

/*
 * @routine C2:12C0 BattleCoverTryGuard
 * WHAT IT DOES: Sees whether a battler can stand in for another, and keeps it if it is the best yet.
 * HOW: It must be in play, neither hold nor be held by anybody (32B8 and 3358), and be free
 * of the states that stop it (wound, stone, vanish, zombie, sleep, muddle, stop, freeze,
 * control, hidden). It is then marked in A6, and kept in F2 and F4 if its hit points are at
 * least those of the best so far.
 * WAITS: no.
 * Entry: guard, its slot. Exit: nothing.
 */
void BattleCoverTryGuard(u8 guard)
{
    u16 hit_points;

    if (!(rd16(fighter_marks + guard) & 0x0001)) {
        return;
    }
    if (!(rd16(control_whom + guard) & 0x8000)) {
        return;
    }
    if (!(rd16(seized_one + guard) & 0x8000)) {
        return;
    }
    if (rd16(fighter_states_1 + guard) & 0xA0D2) {
        return;
    }
    if (rd16(fighter_states_2 + guard) & 0x3210) {
        return;
    }
    set16(act_record_bounced, rd16(battler_bit + guard));
    hit_points = rd16(fighter_hp + guard);
    if (hit_points >= rd16(battle_scratch_3)) {
        wr16(battle_scratch_3, hit_points);
        wr8(states_to_clear_1, guard);
    }
}

/*
 * @routine C2:12F5 BattleApplyDamage
 * WHAT IT DOES: Takes the damage a battler was dealt off its hit points or magic points, or adds the cure.
 * HOW: Bit 15 of 11A2 chooses magic points. If something was lost, the attacker is noted
 * as the last to hurt this one (32E0 and 327C) unless it was itself, and the target's bit
 * leaves 3419.
 * WAITS: no.
 * Entry: attacker and target, their slots. Exit: nothing.
 */
void BattleApplyDamage(u8 attacker, u8 target)
{
    bool magic_points = (rd16(attack_flags_1) & 0x8000) != 0;

    if (!BattleApplyDamageTable(magic_points ? 2 : 0, target)) {
        return;
    }
    wr8(battle_scratch_1, attacker);
    BattleRememberAttackerIfNone(attacker, target, true);
    if (target != rd8(battle_scratch_1)) {
        wr8(hurt_by + target, attacker);
        clear8(members_unhurt, rd8(battler_bit + target));
    }
}

/*
 * @routine C2:1323 BattleChangeHitPoints
 * WHAT IT DOES: Changes a battler's hit points by the damage and cure of this act.
 * HOW: A gain is added and held to the most it can have; a loss goes on to the next routine.
 * WAITS: no.
 * Entry: target, its slot. Exit: true if hit points were lost.
 */
bool BattleChangeHitPoints(u8 target)
{
    struct r_a16_c_z change = BattleNetChange(target);
    bool over = false;
    u16 hit_points;

    if (change.z) {
        return BattleNothingLost();
    }
    if (!change.c) {
        return BattleLoseHitPoints(change.a, target, false);
    }
    hit_points = add16(change.a, rd16(fighter_hp + target), &over);
    if (over || hit_points >= rd16(fighter_hp_most + target)) {
        hit_points = rd16(fighter_hp_most + target);
    }
    wr16(fighter_hp + target, hit_points);
    return BattleNothingLost();
}

/*
 * @routine C2:133B BattleNothingLost
 * WHAT IT DOES: Tells that nothing was lost.
 * HOW: Clears the carry and returns.
 * WAITS: no.
 * Entry: nothing. Exit: false.
 */
bool BattleNothingLost(void)
{
    BattleDamageReturn();
    return false;
}

/*
 * @routine C2:133C BattleDamageReturn
 * WHAT IT DOES: Nothing: the return that the damage routines share.
 * HOW: Returns.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleDamageReturn(void)
{
}

/*
 * @routine C2:133D BattleLoseHitPoints
 * WHAT IT DOES: Takes a loss off a battler's hit points, and lets it fall at nothing.
 * HOW: The loss comes as a negative number; its complement, one less than the loss, and
 * the borrow that comes in make up the whole loss again.
 * WAITS: no.
 * Entry: change, the negative change; target, its slot; no_borrow, false from the one
 * place that comes here. Exit: true.
 */
bool BattleLoseHitPoints(u16 change, u8 target, bool no_borrow)
{
    u16 loss = (u16)~change;
    u16 left;

    wr16(battle_scratch_1, loss);
    left = rd16(fighter_hp + target);
    left = sub16(left, rd16(battle_scratch_1), &no_borrow);
    wr16(fighter_hp + target, left);
    if (left == 0 || !no_borrow) {
        return BattleFall(target);
    }
    BattleDamageReturn();
    return true;
}

/*
 * @routine C2:1350 BattleChangeMagicPoints
 * WHAT IT DOES: Changes a battler's magic points by the damage and cure of this act.
 * HOW: A gain is held to the most it can have, a loss to nothing. One that dies without
 * magic points (bit 0 of 3C95) falls when they are gone. Bit 7 of 3204 is set for the
 * target when there was any change.
 * WAITS: no.
 * Entry: target, its slot. Exit: true if magic points were lost.
 */
bool BattleChangeMagicPoints(u8 target)
{
    enum { DIES_WITHOUT_MAGIC = 0x0001 };
    struct r_a16_c_z change = BattleNetChange(target);
    u16 magic_points;
    bool lost;

    if (change.z) {
        return BattleNothingLost();
    }
    if (change.c) {
        bool over = false;

        magic_points = add16(change.a, rd16(fighter_mp + target), &over);
        if (over || magic_points >= rd16(fighter_mp_most + target)) {
            magic_points = rd16(fighter_mp_most + target);
        }
        wr16(fighter_mp + target, magic_points);
        lost = false;
    } else {
        bool enough = false;

        wr16(battle_scratch_1, (u16)~change.a);
        magic_points = rd16(fighter_mp + target);
        magic_points = sub16(magic_points, rd16(battle_scratch_1), &enough);
        wr16(fighter_mp + target, magic_points);
        if (magic_points == 0 || !enough) {
            wr16(fighter_mp + target, 0);
            if (rd16(battler_nature + target) & DIES_WITHOUT_MAGIC) {
                (void)BattleFall(target);
            }
        }
        lost = true;
    }
    BattlePutRightLater_a16(0x0080, target);
    return lost;
}

/*
 * @routine C2:1390 BattleFall
 * WHAT IT DOES: Makes a battler fall: no hit points, and the wound state to be set.
 * HOW: 3A89 (the weapon's own spell) is emptied too. A zombie is only left without hit points.
 * WAITS: no.
 * Entry: target, its slot. Exit: true.
 */
bool BattleFall(u8 target)
{
    enum { ZOMBIE = 0x0002, WOUND = 0x0080 };

    wr8(blow_spell, 0);
    wr16(fighter_hp + target, 0);
    if (rd16(fighter_states_1 + target) & ZOMBIE) {
        BattleDamageReturn();
    } else {
        BattleStatusGive_a16(WOUND, target);
    }
    return true;
}

/*
 * @routine C2:13A7 BattleNetChange
 * WHAT IT DOES: Works out a battler's cure less its damage.
 * HOW: 33D0 holds the damage and 33E4 the cure, $FFFF meaning none. Damage to one that
 * 3A3C protects is made nothing, in the table too. Unless bit 7 of both 3A82 and 3A83 is
 * set, the blow landed on something else and no damage counts.
 * WAITS: no.
 * Entry: target, its slot. Exit: a the change; c true if it is not a loss; z true if it is none.
 */
struct r_a16_c_z BattleNetChange(u8 target)
{
    enum { NONE = 0xFFFF };
    u16 damage = 0;
    u16 cure;
    u16 shield;
    u16 change;
    bool gain = true;

    if (rd16(damage_waiting + target) != NONE) {
        u16 mark = rd16(battler_bit + target);

        if (mark & rd16(safe_from_damage)) {
            wr16(damage_waiting + target, 0);
        }
        damage = rd16(damage_waiting + target);
    }
    wr16(battle_scratch_1, damage);
    shield = rd16(unused_before_golem_shields);
    shield &= rd16(golem_shields);
    if (!(shield & 0x8000)) {
        wr16(battle_scratch_1, 0);
    }
    cure = rd16(healing_waiting + target);
    if (cure == NONE) {
        cure = 0;
    }
    change = sub16(cure, rd16(battle_scratch_1), &gain);
    return (struct r_a16_c_z){ change, gain, change == 0 };
}

/*
 * The attacker of one side strikes: who on the other side has his back to it?
 * `facing` holds which way the attacker's side looks, `other_facing` the other side's.
 */
static bool mark_backs(u32 own_mark, u32 facing, u32 other_marks, u32 other_facing,
                       u8 formation, u32 backs, int last)
{
    u8 now = rd8(sides_stand);
    u8 looks;
    int slot;

    if (now != formation) {
        return now >= formation;
    }
    looks = rd8(own_mark);
    looks &= rd8(facing);
    wr8(battle_scratch_1, looks);
    for (slot = last; slot >= 0; slot -= 2) {
        u8 mark;

        looks = rd8(battle_scratch_1);
        mark = rd8(other_marks + slot);
        if (mark & rd8(other_facing)) {
            looks ^= rd8(own_mark);
        }
        if (looks == 0) {
            set8(backs, mark);
        }
    }
    return true;
}

/*
 * @routine C2:14AD BattleMarkBacks
 * WHAT IT DOES: Marks whom a physical blow would strike in the back.
 * HOW: Only for physical attacks, and only in the two formations where one side stands on
 * both sides of the other: 3 for an attacking character, 2 for an attacking monster. 2F50
 * and 2F51 say which way each character and monster looks. A target is marked in 3A55
 * (monsters) or 3A54 (characters) when the attacker's bit and its own make nothing left.
 * WAITS: no.
 * Entry: attacker, its slot. Exit: the carry as the last compare left it.
 */
bool BattleMarkBacks(u8 attacker)
{
    if (!(rd8(attack_flags_1) & 0x01)) {
        return false;
    }
    if (attacker < FIRST_MONSTER) {
        return mark_backs(battler_bit + attacker, members_facing_bits, battler_bit + 9, enemies_facing_bits, 3, struck_in_back + 1, LAST_MONSTER);
    }
    return mark_backs(battler_bit + 1 + attacker, enemies_facing_bits, battler_bit, members_facing_bits, 2, struck_in_back, LAST_CHARACTER);
}
