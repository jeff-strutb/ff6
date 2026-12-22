/* An attack from its aim to its last strike: who is hit, what it costs, what it does. */
#include "ff6.h"

/* Fighters two bytes apart: 0 to 6 the party, from 8 the monsters. $B5 = $12 shows nothing happening. */
enum { FIRST_MONSTER = 8, LAST_FIGHTER = 0x12, SHOW_NOTHING = 0x12 };

/* Loads a blow with the weapon when no other attack is waiting. False when that hand holds nothing. */
static bool load_blow(u8 attacker, u16 *left)
{
    enum { JUMP = 6, JUMP_EFFECT = 0xA4 };
    u8 command;

    if (rd8(attack_waiting) != 0xFF) {
        return true;
    }
    command = rd8(blow_command);
    if (command & 0x80) {
        return true;
    }
    wr8(act_shown_kind, command);
    *left = BattleLoadCommand(W(HI(*left), command)).a;
    /* Each strike that is left takes the other hand. */
    BattleLoadWeapon(attacker, (rd8(strikes_left) + 1) & 1);
    if (rd8(attack_power) == 0) {
        return false;
    }
    if (rd8(act_shown_kind) == JUMP) {
        wr8(attack_effect, JUMP_EFFECT);
    }
    return true;
}

/* Settles how the strike picks its targets, before the attack is announced. */
static void settle_aim(void)
{
    u8 marks = rd8(act_switches);

    wr8(act_switches, marks & 0xDF);
    if (!(marks & 0x20) || !(rd8(attack_flags_2) & 0x20)) {
        set8(act_aim_bits, 0x04);
    }
    if (rd16(act_targets) == 0 && (rd8(act_switches_2) & 0x04)) {
        clear8(act_aim_bits, 0x04);
    }
    if (!(rd8(targets_as_aimed) & 0x80)) {
        set8(act_aim_bits, 0x40);
    }
    if (!(rd8(act_switches_2) & 0x01)) {
        set8(act_aim_bits, 0x04);
        wr8(act_targets, 0);
        wr8(act_targets + 1, 0);
    }
}

/* Magic that costs points does not come from the mute, nor from an imp, but for the imp spell itself. */
static bool cannot_cast(u8 caster)
{
    enum { MUTE = 0x08, IMP = 0x20, IMP_SPELL = 0x23 };

    if (rd8(attack_mp_cost) == 0) {
        return false;
    }
    if (rd8(fighter_states_1 + 1 + caster) & MUTE) {
        return true;
    }
    return (rd8(fighter_states_1 + caster) & IMP) && rd8(attack_used) != IMP_SPELL;
}

/* One strike, all but its loading and its tidying up. */
static void strike(u8 attacker, u16 *left, u8 *y)
{
    struct r_a16_y8 kept;
    u16 thrown_back;
    u8 lender, message;

    BattleTakeFollowingSpell(attacker);
    settle_aim();
    *y = BattleShowAttackName(attacker, *y);
    lender = rd8(attack_lender);
    if (!(lender & 0x80)) {
        attacker = lender;
    }
    if (rd8(command_given) == 0x1E) {
        wr8(act_targets, 0);
        wr8(act_targets + 1, 0);
        wr8(act_aim_bits, 0x04);
    }
    if (cannot_cast(attacker)) {
        *left = BattleOrderAddWord(W(attacker >> 1, 0x0E));
        return;
    }
    BattleRunicCatchesSpell();
    BattleDoomedAttackerDies(attacker);
    BattlePowerOfAttack(attacker);
    BattleDamageRelics(attacker);
    BattleStrikeTargets(attacker);
    if (!(rd16(attack_flags_1) & 1)) {
        thrown_back = rd16(act_record_bounced);
        if (thrown_back != 0) {
            BattleBounceAttack(thrown_back, attacker);
        }
    }
    wr16(act_targets, rd16(targets_kept));
    kept = BattleSettleStates();
    *y = kept.y;
    *left = BattleWeaponSpellMayFollow(kept.a);
    message = rd8(act_message);
    if (message != 0xFF) {
        *left = BattleOrderAddWord(W(message, 0x02));
        wr8(act_message, 0xFF);
    }
    if ((rd8(attack_flags_4) & 0x02) && attacker >= FIRST_MONSTER) {
        *left = BattleOrderAddWord(W(rd8(act_shown_number), 0x02));
    }
}

/*
 * @routine C2:3167 BattleStrikeSelf
 * WHAT IT DOES: Has a fighter carry out the loaded attack on himself.
 * HOW: The target word $B8 becomes his own bit and the aiming bits in $BA keep it so; then as any attack.
 * WAITS: no.
 * Entry: the fighter, and Y, which goes through. Exit: Y as the last strike left it.
 */
u8 BattleStrikeSelf(u8 fighter, u8 y)
{
    u16 self;

    clear8(act_switches_2, 0x80);
    set8(act_aim_bits, 0x0C);
    wr8(leave_out_off_ground, 0);
    self = rd16(battler_bit + fighter);
    wr16(act_targets, self);
    return BattleCarryOutAttack(self, fighter, y).y;
}

/*
 * @routine C2:317B BattleCarryOutAttack
 * WHAT IT DOES: Carries out the loaded attack, and again for every strike that is still to come.
 * HOW: Each round loads what is struck with: an attack waiting in $3400, or, for a command with weapon in
 * $3413, a blow with the hand whose turn it is, which is skipped when that hand holds nothing. Then
 * the aim, the announcement, the strength, and the strike itself; if a spell was thrown back at some, it is
 * played a second time against its casters. $3A70 counts the strikes left; while there are any, the original
 * puts its own address on the stack and returns into itself. Attacks that cost magic points fail for the
 * mute and for imps. An attack can come from another fighter, in $3417.
 * WAITS: no.
 * Entry: A, of which the high half goes on, the attacker, Y. Exit: $3A83 in the low half of A, what was
 * left in the high; Y as the last strike left it.
 */
struct r_a16_y8 BattleCarryOutAttack(u16 a, u8 attacker, u8 y)
{
    u16 left = a;

    do {
        u8 guard;

        wr8(strength_steps, rd8(strength_steps + 1));
        wr8(golem_shields, 0xFF);
        wr8(dog_shields, 0xFF);
        if (load_blow(attacker, &left)) {
            strike(attacker, &left, &y);
        }
        wr8(damage_varies, 0xFF);
        wr8(targets_as_aimed, 0xFF);
        wr8(misses_shown, 0xFF);
        guard = rd8(dog_shields);
        if (!(guard & 0x80)) {
            wr8(dog_answers_for, guard);
        }
        left = W(HI(left), guard);
    } while (!(dec8(strikes_left) & 0x80));
    return (struct r_a16_y8){ left, y };
}

/* A monster's special attack: a state, more strength, a drain, or taking a state off. */
static void add_special_attack(u8 monster)
{
    enum { DRAIN_HP = 0x30, DRAIN_MP = 0x31, STRONGER = 0x20, CLEAR_STATE = 0x17 };
    struct r_a8_x8 state;
    u8 special, kind;

    set8(act_switches, 0x02);
    set8(act_record_flags, 0x01);
    wr8(act_shown_detail, rd8(special_attack_picture + monster));
    special = rd8(special_attack + monster);
    if (special & 0x40) {
        wr8(attack_power, 0);
        set8(attack_flags_4, 0x01);
    }
    if (special & 0x80) {
        set8(attack_flags_3, 0x20);
    }
    kind = special & 0x3F;
    if (kind == DRAIN_HP || kind == DRAIN_MP) {
        set8(attack_flags_3, 0x02);
        if (kind == DRAIN_MP) {
            set8(attack_flags_2, 0x80);
        }
        return;
    }
    if (kind > DRAIN_MP) {
        set8(attack_flags_3, 0x04);
        kind = CLEAR_STATE;
    }
    if (kind >= STRONGER) {
        /* The carry of the comparison goes into the sum: one step more than the kind says. */
        wr8(strength_steps, (u8)(kind - STRONGER + rd8(strength_steps) + 1));
        return;
    }
    state = BattleBitInTable(kind, false);
    set8(attack_states + state.x, state.a);
}

/* Whether a set of fighters, party and monsters, has nobody in it. */
static bool is_empty(u32 party, u32 monsters)
{
    u8 members = rd8(party);
    u8 others = rd8(monsters);

    return (members | others) == 0;
}

/* Whether the strike is one of the hard ones, worth two steps more. */
static bool hits_hard(u8 attacker)
{
    if ((rd8(battler_nature + attacker) & 0x40) && (rd8(fighter_states_1 + attacker) & 0x20)) {
        return true;
    }
    if (!(rd8(act_switches_2) & 0x02)) {
        return true;
    }
    if (rd8(act_switches) & 0x02) {
        return false;
    }
    if (!(rd8(act_aim_bits) & 0x02)) {
        return false;
    }
    return BattleRandomByte() < 8 && rd8(target_count) != 0;
}

/* The low half's top bit comes from the high one, which is written first. */
static void halve_strength(void)
{
    u8 high = rd8(attack_strength + 1);

    wr8(attack_strength + 1, high >> 1);
    wr8(attack_strength, (u8)((high & 1) << 7) | rd8(attack_strength) >> 1);
}

/* The steps of half the strength that are counted up in $BC, and what halves it. */
static void weigh_strength(u8 attacker)
{
    if (rd8(fighter_states_2 + 1 + attacker) & 0x08) {
        inc8(strength_steps);
        inc8(strength_steps);
    }
    if ((rd8(attack_flags_1) & 0x01) && (rd8(fighter_states_1 + 1 + attacker) & 0x10)) {
        inc8(strength_steps);
    }
    if (!(rd8(attack_flags_1) & 0x40) && rd8(target_count) >= 2) {
        halve_strength();
    }
    if (!(rd8(act_switches_2) & 0x20) && (rd8(fighter_marks_2 + attacker) & 0x20)) {
        halve_strength();
    }
}

/*
 * @routine C2:3292 BattleStrikeTargets
 * WHAT IT DOES: One strike at all its targets: the cost, who is missed, how hard it is, and its effect on
 * each.
 * HOW: Targets are settled first, then the cost in $3A4C is paid from the attacker's magic points; if they
 * do not reach, nothing happens but the failure being shown. Strength starts from $11B0: halved for more
 * than one target and from the back row unless the attack takes no notice of it, then half of it on top for
 * each step in $BC. Steps come from morphing (2), being berserk with a physical blow (1), a monster's
 * special attack, and a hard strike (2): one in 32 for blows that can have it, always when $B3 says so
 * or for a certain monster as an imp. Targets that are missed leave $A4; the rest are worked through
 * one by one, and those on whom nothing took hold come back into it as if missed at the end.
 * WAITS: no.
 * Entry: the attacker. Exit: nothing.
 */
void BattleStrikeTargets(u8 attacker)
{
    u16 cost;
    u8 marks, partner;

    wr16(targets_missed, 0);
    wr16(struck_in_back, 0);
    BattleActRecordClear();
    BattleTargetsSettle(attacker);
    wr8(target_count, BattleCountBits_a16(rd16(act_targets)));
    BattleCoverPickGuard(attacker, 0);
    BattleActRecordFill(attacker);
    BattleKeepOrTakeTargets();
    cost = rd16(act_mp_cost);
    if (cost != 0) {
        u16 points = rd16(fighter_mp + attacker);

        wr16(act_mp_cost, 0);
        if (points < cost) {
            if (attacker >= FIRST_MONSTER) {
                wr8(act_shown_kind, SHOW_NOTHING);
            }
            BattleShowAttack_a16();
            wr16(act_record_aimed, 0);
            wr16(act_record_hit, 0);
            clear16(attack_flags_4, 0x0002);
            BattleOrderAddKind_a16(0x2802);
            BattleActRecordAdd();
            return;
        }
        wr16(fighter_mp + attacker, (u16)(points - cost));
        set16(battler_requests + attacker, 0x0080);
    }

    if (rd8(announce_kind) == 6) {
        add_special_attack(attacker);
    }
    marks = rd8(act_switches);
    wr8(act_switches, marks | 0x40);
    if (!(marks & 0x40)) {
        BattleOrderAddWord(0x2506);
        BattleActRecordAdd();
        clear8(act_record_flags, 0x10);
    }
    weigh_strength(attacker);
    BattleAttackEffect(attacker, BattleMarkBacks(attacker));
    if (!(rd8(strokes_left) & 0x80)) {
        return;
    }

    for (int target = LAST_FIGHTER; target >= 0; target -= 2) {
        u16 bit = rd16(battler_bit + target);

        if ((bit & rd16(act_record_hit)) && BattleAttackAvoided(attacker, (u8)target)) {
            clear16(act_record_hit, bit);
        }
    }
    if (!(rd8(misses_shown) & 0x80) && is_empty(act_record_hit, act_record_hit + 1)) {
        wr8(act_shown_kind, SHOW_NOTHING);
    }
    if (!(rd8(empty_act_shown) & 0x80) && is_empty(act_record_aimed, act_record_aimed + 1)) {
        wr8(act_shown_kind, SHOW_NOTHING);
    }
    if (hits_hard(attacker)) {
        inc8(strength_steps);
        inc8(strength_steps);
        set8(act_record_flags, 0x20);
    }
    BattleShowAttack();
    wr16(attack_strength, BattleRaiseDamage(rd16(attack_strength)));
    marks = rd8(attack_flags_2);
    if (marks & 0x40) {
        BattleMarkDead(attacker, attacker, (marks & 0x80) != 0);
    }
    partner = rd8(controlled_by + attacker);
    if (!(partner & 0x80)) {
        BattleMenuForControlled(partner, rd8(control_whom + partner));
    }

    for (int target = LAST_FIGHTER; target >= 0; target -= 2) {
        u16 bit = rd16(battler_bit + target);
        u16 aimed = rd16(act_record_hit);
        u8 passed_over;

        wr16(act_record_hit, aimed & (u16)~bit);
        if (!(aimed & bit)) {
            continue;
        }
        if (bit & rd16(struck_in_back)) {
            inc16(strength_steps);
        }
        BattleRememberAttack(attacker, (u8)target);
        passed_over = rd8(monster_gone_inside);
        if (target == passed_over) {
            continue;
        }
        wr16(target_missed, 0);
        BattleMarkStatesOfAttack((u8)target);
        /* The carry is still that of the comparison just made. */
        BattleHitEffect(attacker, (u8)target, target > passed_over);
        if (rd16(target_missed) == 0) {
            set16(act_record_hit, rd16(battler_bit + target));
            BattleDamageToTarget(attacker, (u8)target);
        }
    }
    BattleDamageTakeAndShow(attacker);
    BattleStragoSeesLore(0xFE);
    if (rd16(act_record_hit) == 0) {
        clear16(attack_flags_4, 0x0002);
    }
    BattleActRecordAdd();
}
