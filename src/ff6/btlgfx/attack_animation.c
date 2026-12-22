/* Playing an attack's animation: who is struck, which threads start, and their order. */
#include "ff6.h"

/* An action has a command of a few bytes at the pointer $76 and a result entry of 16
   bytes at the pointer $78, both in bank $7E. Bits for targets are kept in pairs of
   bytes, ten bits in all: four members, then six enemies. */
enum {
    TARGETS = 10,
    FIRST_ENEMY = 4,
    IS_ENEMY = 0x80,
    THREAD = 0x10,          /* one animation thread */
    TARGET_THREADS = 0x80,  /* the eight threads of one target */
    LAYER_A_THREAD = 0x500,
    LAYER_B_THREAD = 0x510,
    EXTRA_THREAD = 0x520,
    GUARDS = 3,             /* the value at byte 10 on that brings the guard's own picture */
    NONE = 0xFFFF
};

static u8 command_byte(u16 at)
{
    return rd8(AT(0x7E, rd16(display_command_pointer)) + at);
}

static void set_command_byte(u16 at, u8 v)
{
    wr8(AT(0x7E, rd16(display_command_pointer)) + at, v);
}

static u8 result_byte(u16 at)
{
    return rd8(AT(0x7E, rd16(display_action_pointer)) + at);
}

/* Copies two bytes of target bits from the entry to `set`: the members' four bits come to
   the upper half of the low byte, right under the enemies' in the high byte. Gives back the
   enemies' byte. */
static u8 copy_targets(u32 set, u16 at)
{
    u8 enemies;

    wr8(set, (u8)(result_byte(at) << 4));
    enemies = result_byte(at + 1);
    wr8(set + 1, enemies);
    return enemies;
}

/* Closes the gap under the members' bits, so that there is a bit for each target. */
static void close_up(u32 set)
{
    wr16(set, rd16(set) >> 4);
}

/* Moves a byte of bits one down, the carry in at the top; gives back the bit that left. */
static bool bits_down(u32 place, bool carry)
{
    u8 bits = rd8(place);

    wr8(place, (u8)(carry << 7 | bits >> 1));
    return bits & 1;
}

/* Whether any target is in one of the two sets kept apart. */
static bool any_set_apart(void)
{
    u8 bits = rd8(targets_blocked);

    bits |= rd8(targets_blocked + 1);
    bits |= rd8(targets_apart);
    bits |= rd8(targets_apart + 1);
    return bits != 0;
}

static void choose_animation(u16 pictures, u16 number)
{
    wr16(display_scratch_10, pictures);
    wr16(display_scratch_11, number);
}

/* Starts the chosen animation; the bits at $12, which the start uses for the target, are
   put back. Gives back the carry it leaves. */
static bool start_on_target(u16 thread)
{
    u16 targets = rd16(display_scratch_2);
    bool carry = BattleGfxStartAnimation(thread).c;

    wr16(display_scratch_2, targets);
    return carry;
}

static u16 threads_of(u8 target)
{
    return rd16(battler_slots + (u16)((target & 0x0F) << 1));
}

/* The same question for both kinds of action: does the target, if it is a member, have
   the guard value at byte 10 on? Leaves the compare's carry. */
static bool target_guards(u8 target, bool *carry)
{
    u8 guard;

    *carry = target >= FIRST_ENEMY;
    if (*carry) {
        return false;
    }
    guard = result_byte(0x0A + target);
    *carry = guard >= GUARDS;
    return guard == GUARDS;
}

/*
 * @routine C1:A98C BattleGfxScriptBlowList
 * WHAT IT DOES: Display command 21: one battler strikes up to ten blows, each at a target
 * of its own, and all of them are shown in one animation.
 * HOW: The result entry's first ten bytes are the blows' targets, one with bit 7 set for a
 * blow not used. Each blow used sets its bit in $613D and $613E, and the list is copied to
 * $6142 with enemies counted from 0 and members marked by bit 7. The attack's data is
 * loaded, then every blow with its bit set starts the animation on its own eight threads.
 * A member who guards gets animation $48 instead. At the end the actor's $61BB is cleared
 * and the rest is as for the other kind of blow list.
 * WAITS: for the frames that loading and the animation take.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxScriptBlowList(void)
{
    u16 at, blows;
    u8 blow, target, actor;

    (void)BattleGfxKeepEnemyLooks();
    inc8(one_striker);
    inc8(blow_list_on);
    wr16(aimed_members, 0);
    for (at = 0; at < TARGETS; at++) {
        target = result_byte(at);
        if (!(target & 0x80)) {
            set8(aimed_members, rd8(target_bits + at * 2));
            set8(aimed_enemies, rd8(target_bits + 1 + at * 2));
            target = result_byte(at);
            if (target >= FIRST_ENEMY) {
                target -= FIRST_ENEMY;
            } else {
                target |= 0x80;
            }
        }
        wr8(blow_targets + at, target);
    }
    (void)BattleGfxPickBlowTarget(0);
    BattleGfxResetAnimationState();
    wr16(display_scratch_8, 0);
    BattleGfxOpenAnimation(command_byte(2));

    wr8(display_scratch_2, rd8(aimed_members) << 4);
    wr8(display_scratch_2 + 1, rd8(aimed_enemies));
    blows = rd16(display_scratch_2) >> 4;
    wr16(display_scratch_2, blows);
    (void)BattleGfxPickBlowTarget(0);

    wr8(animation_target_count, 0);
    wr8(display_scratch_7, 1);
    wr8(targets_loop_rounds, 1);
    if (any_set_apart() || !(rd16(animation_sprites) & 0x8000)) {
        do {
            u16 thread;
            bool guards = false, carry = false;

            blow = rd8(animation_target_count);
            target = result_byte(blow);
            if (target >= FIRST_ENEMY) {
                target |= IS_ENEMY;
            }
            wr8(animation_target, target);
            thread = threads_of(rd8(animation_target_count));
            blow = rd8(animation_target_count);
            if (rd8(animation_on_actor) == 0) {
                guards = target_guards(result_byte(blow), &carry);
            }
            if (guards || (rd8(display_scratch_2) & 1)) {
                if (guards) {
                    choose_animation(0x0101, 0x0048);
                } else {
                    wr16(display_scratch_10, rd16(sprite_frame_size));
                    wr16(display_scratch_11, rd16(animation_sprites));
                }
                wr8(targets_struck, 1);
                carry = start_on_target(thread);
            }
            carry = bits_down(display_scratch_2 + 1, carry);
            (void)bits_down(display_scratch_2, carry);
            inc8(animation_target_count);
        } while (rd8(animation_target_count) != TARGETS);
    }

    (void)BattleGfxWhoActs(0);
    actor = rd8(display_scratch_1);
    if (!(actor & IS_ENEMY)) {
        wr8(member_act_pose + (u8)(actor << 5), 0);
    }
    BattleGfxRunAnimation(blows);
}

/* Starts the animation that a whole background layer plays, if the attack has one, and
   notes the layer in the thread. */
static u16 start_layer(u32 number_at, u32 pictures_at, u16 thread, u8 layer, u16 a)
{
    u8 flags;

    if (rd16(number_at) & 0x8000) {
        return a;
    }
    (void)BattleGfxPickTarget(a);
    wr8(animation_target, rd8(display_scratch_2));
    wr8(display_scratch_7, 1);
    wr16(display_scratch_10, rd16(pictures_at));
    wr16(display_scratch_11, rd16(number_at));
    a = BattleGfxStartAnimation(thread).a;
    flags = rd8(slot_layers + thread) | layer;
    wr8(slot_layers + thread, flags);
    return W(HI(a), flags);
}

/*
 * @routine C1:AAE7 BattleGfxStartLayerAnimations
 * WHAT IT DOES: Starts the animations that an attack plays on the two background layers.
 * HOW: Their numbers come from the attack's data at $6275 and $6277, negative for none.
 * They run on the threads $500 and $510, marked 1 and 2, at the action's first target.
 * WAITS: no.
 * Entry: A's high byte is handed on. Exit: A's low byte is the last thread's flags.
 */
u16 BattleGfxStartLayerAnimations(u16 a)
{
    a = start_layer(animation_layer1, layer1_frame_size, LAYER_A_THREAD, 1, a);
    return start_layer(animation_layer3, layer3_frame_size, LAYER_B_THREAD, 2, a);
}

/*
 * @routine C1:AB40 BattleGfxResetAnimationState
 * WHAT IT DOES: Puts the switches of the animation player back to their resting values.
 * HOW: $7B0E and $7B0F become 1, five others 0.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxResetAnimationState(void)
{
    wr8(effect_records_enemy, 1);
    wr8(effect_records_member, 1);
    wr8(effect_records_in_turns, 0);
    wr8(layer1_animation_held, 0);
    wr8(layer3_animation_held, 0);
    wr8(animation_last_slots_only, 0);
}

/*
 * @routine C1:AB55 BattleGfxBeginAttack
 * WHAT IT DOES: Makes ready for an attack: remembers how the enemies are shown, reads the
 * targets, lets the actor's figure turn and step out, and resets the player.
 * HOW: Four routines one after the other.
 * WAITS: no.
 * Entry: nothing. Exit: A's low byte is 1.
 */
u16 BattleGfxBeginAttack(void)
{
    u16 a;

    wr8(loose_effect_behind, 0);
    (void)BattleGfxKeepEnemyLooks();
    BattleGfxReadTargets();
    a = BattleGfxReadyActor(0);
    BattleGfxResetAnimationState();
    return W(HI(a), 1);
}

/*
 * @routine C1:AB9C BattleGfxPlayCasting
 * WHAT IT DOES: Plays the glow round a member who casts a spell, before the spell itself.
 * HOW: The spell's number picks the glow: one kind below $18, a second to $35, a third to
 * $50, none from $51 on. The glow is attack data like any other; $62C0 says meanwhile that
 * it is played on the actor and no target counts as struck.
 * WAITS: for the frames the glow takes.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxPlayCasting(void)
{
    u16 a;
    u8 spell = command_byte(2);

    if (spell >= 0x51) {
        wr8(animation_on_actor, 0);
        a = spell;
    } else {
        u16 kind = spell < 0x18 ? 0 : spell < 0x36 ? 1 : 2;
        u8 actor;

        inc8(animation_on_actor);
        wr16(display_scratch_8, rd16(casting_glows + kind * 2));
        BattleGfxOpenAnimation(0);
        a = BattleGfxPlayAttack();
        a = BattleGfxWhoActs(a);
        actor = rd8(display_scratch_1);
        if (!(actor & IS_ENEMY)) {
            u16 member = W(HI(a), actor & 3);

            if (rd8(action_not_counted) == 0) {
                inc8(member_stepped_out + member);
            }
        }
        wr8(animation_on_actor, 0);
        BattleGfxResetAnimationState();
        a = W(HI(a), 1);
    }
    (void)BattleGfxClearActorPose(a);
}

/*
 * @routine C1:ABE8 BattleGfxShowMagic
 * WHAT IT DOES: Shows a spell: command 2, and also commands 23 and 25.
 * HOW: Spell $F9 is changed into a plain attack with weapon $4E, struck three times.
 * Otherwise the actor makes ready, a member who casts gets his glow unless the entry's
 * flag $10 says no, and if anybody is a target the spell's animation is played. The maps
 * of both animation layers are cleared at the end.
 * WAITS: for the frames all this takes.
 * Entry: nothing. Exit: A as the last transfer or the last attack leaves it.
 */
u16 BattleGfxShowMagic(void)
{
    enum { THREE_BLOWS = 0xF9, BLOW_WEAPON = 0x4E };
    u16 a;

    if (command_byte(2) == THREE_BLOWS) {
        set_command_byte(2, 0);
        set_command_byte(3, BLOW_WEAPON);
        (void)BattleGfxStrike();
        (void)BattleGfxStrike();
        return BattleGfxStrike();
    }
    a = BattleGfxBeginAttack();
    (void)BattleGfxClearActorPose(a);
    if (result_byte(1) < FIRST_ENEMY && !(result_byte(0) & 0x10)) {
        BattleGfxPlayCasting();
    }
    if (BattleGfxAnyTargets().c) {
        wr16(display_scratch_8, 0);
        BattleGfxOpenAnimation(command_byte(2));
        (void)BattleGfxPlayAttack();
    }
    return BattleGfxClearAnimationMaps();
}

/*
 * @routine C1:AC58 BattleGfxPlayAttack
 * WHAT IT DOES: Plays the attack whose data is loaded, from its start to its end.
 * HOW: Starts the threads, runs them until none is left, takes the enemies' state back
 * from its copy and puts the screen in order.
 * WAITS: for the frames the animation takes.
 * Entry: nothing. Exit: A as the last routine leaves it.
 */
u16 BattleGfxPlayAttack(void)
{
    (void)BattleGfxStartAttack();
    (void)BattleGfxPlayAnimation();
    (void)BattleGfxRestoreEnemyLooks();
    return BattleGfxEndAttackScreen();
}

/* The extra animation, one, three or six copies of it. */
static void start_extra_copies(u16 a)
{
    u16 thread;
    u8 effect, copies;

    wr8(display_scratch_7, 1);
    wr16(display_scratch_10, rd16(actor_frame_size));
    wr16(display_scratch_11, rd16(animation_extra));
    (void)BattleGfxWhoActs(W(HI(a), 1));
    thread = threads_of(rd8(display_scratch_1));
    effect = rd8(animation_screen_effect) & 0x7F;
    if (effect == 0x12) {
        copies = 3;
    } else if (effect == 0x11) {
        copies = 6;
    } else {
        copies = 1;
    }
    do {
        (void)BattleGfxPickTarget(copies);
        wr8(animation_target, rd8(display_scratch_2));
        BattleGfxStartExtraThread(thread);
        thread += THREAD;
    } while (--copies != 0);
}

/* The extra animation when bit 15 of its number says it belongs to the whole screen. */
static void start_extra_on_screen(u16 a)
{
    a = BattleGfxWhoActs(a);
    (void)BattleGfxPickTarget(a);
    wr8(animation_target, rd8(display_scratch_2));
    wr8(display_scratch_7, 1);
    wr16(display_scratch_10, rd16(actor_frame_size));
    wr16(display_scratch_11, rd16(animation_extra) & 0x7FFF);
    (void)BattleGfxStartAnimation(EXTRA_THREAD);
}

/*
 * @routine C1:AC68 BattleGfxStartAttack
 * WHAT IT DOES: Starts everything an attack's animation is made of: a thread on each
 * target, the layers' threads, the extra animation and the screen effect.
 * HOW: Three sets of target bits come from the result entry: all targets to $12, those
 * at byte 4 to $607E, those at byte 6 to $6080. While $62C0 is set, for a glow on the
 * actor, every target counts in the second set and none in the third. A target that
 * guards gets animation $63, one of the third set animation $42, any other the attack's
 * own. The sets move down a bit with each target; $607E and $6080 are put back at the
 * end. The screen effect finds in $6080 the third set as the entry has it, the members'
 * bits in the upper half of the low byte.
 * WAITS: for the frames the screen effect takes to start.
 * Entry: nothing. Exit: A as the copying of the colours at the end leaves it.
 */
u16 BattleGfxStartAttack(void)
{
    u16 struck, apart, extra, a;

    (void)copy_targets(display_scratch_2, 2);
    wr8(enemies_targeted, copy_targets(targets_struck, 4));
    (void)copy_targets(targets_apart, 6);
    close_up(display_scratch_2);
    close_up(targets_struck);
    close_up(targets_apart);
    if ((rd16(animation_on_actor) & 0x00FF) != 0) {
        wr16(targets_apart, 0);
        wr16(targets_struck, 0xFFFF);
    }
    apart = rd16(targets_apart);
    struck = rd16(targets_struck);
    a = BattleGfxWhoActs(0);
    wr8(animation_actor, LO(a));

    wr8(animation_target_count, 0);
    wr8(display_scratch_7, 1);
    wr8(targets_loop_rounds, 1);
    if (any_set_apart() || !(rd16(animation_sprites) & 0x8000)) {
        do {
            u8 target = rd8(animation_target_count);
            u16 thread = threads_of(target);
            bool guards = false, starts = true, carry = false;

            wr8(animation_target, target);
            if (rd8(animation_on_actor) == 0) {
                guards = target_guards(rd8(animation_target_count), &carry);
            }
            if (guards) {
                choose_animation(0x0101, 0x0063);
            } else if (rd8(targets_apart) & 1) {
                choose_animation(0x0202, 0x0042);
            } else if (rd8(display_scratch_2) & 1) {
                wr16(display_scratch_10, rd16(sprite_frame_size));
                wr16(display_scratch_11, rd16(animation_sprites));
            } else {
                starts = false;
            }
            if (starts) {
                carry = start_on_target(thread);
            }
            carry = bits_down(display_scratch_2 + 1, carry);
            carry = bits_down(display_scratch_2, carry);
            carry = bits_down(targets_struck + 1, carry);
            carry = bits_down(targets_struck, carry);
            carry = bits_down(targets_apart + 1, carry);
            (void)bits_down(targets_apart, carry);
            inc8(animation_target_count);
        } while (rd8(animation_target_count) != TARGETS);
    }

    a = BattleGfxStartLayerAnimations(0);
    extra = rd16(animation_extra);
    if (extra != NONE) {
        /* The sign of a compare with $FFFF: $7FFF counts as negative too. */
        if ((extra - NONE) & 0x8000) {
            start_extra_on_screen(a);
        } else {
            start_extra_copies(a);
        }
    }

    (void)copy_targets(targets_apart, 6);
    wr16(targets_struck, struck);
    wr8(effect_slots_settled, 0);
    BattleGfxStartScreenEffect(rd8(targets_apart + 1));
    wr16(targets_struck, struck);
    wr16(targets_apart, apart);
    BattleGfxSettleTargetThreads();
    return BattleGfxKeepColours();
}

/* A thread's kind loses its lowest bit: an ordinary one ends, an extra one becomes 2. */
static void drop_thread(u32 kind_at)
{
    wr8(kind_at, rd8(kind_at) & 2);
}

static void hide_thread(u32 flags_at)
{
    wr8(flags_at, rd8(flags_at) | 0x80);
}

/*
 * @routine C1:AE2C BattleGfxSettleTargetThreads
 * WHAT IT DOES: Once an attack's threads are started, changes those of the targets it does
 * not strike in the plain way.
 * HOW: Keeps the entry's four bytes from 10 on at $62A5. If no target is struck without
 * being in one of the two sets apart ($6080 and $6082), the five threads of the whole
 * screen are marked by $80, and ended if any of the three sets has a target in it. Then,
 * target by target: one of the sets apart loses the seven threads after its first; one
 * not struck has all eight marked by $80. The sets $607E and $6080 are used up, $6082 is
 * put back. Nothing at all is done while $E9EE is set.
 * WAITS: no.
 * Entry: the three sets. Exit: nothing.
 */
void BattleGfxSettleTargetThreads(void)
{
    u16 apart, not_apart_a, not_apart_b, plain, at;
    u8 any, any_plain;

    (void)BattleGfxWhoActs(0);
    if (rd8(effect_slots_settled) != 0) {
        return;
    }
    apart = rd16(targets_blocked);
    wr16(member_blockers, rd16(AT(0x7E, rd16(display_action_pointer)) + 0x0A));
    wr16(member_blockers + 2, rd16(AT(0x7E, rd16(display_action_pointer)) + 0x0C));
    not_apart_b = rd16(targets_blocked) ^ 0xFFFF;
    wr16(display_scratch_4, not_apart_b);
    not_apart_a = rd16(targets_apart) ^ 0xFFFF;
    wr16(display_scratch_3, not_apart_a);
    plain = rd16(targets_struck) & not_apart_a & not_apart_b;
    wr16(display_scratch_14, plain);

    any_plain = rd8(display_scratch_14);
    any_plain |= rd8(display_scratch_14 + 1);
    if (any_plain == 0) {
        any = rd8(targets_apart);
        any |= rd8(targets_apart + 1);
        any |= rd8(targets_blocked);
        any |= rd8(targets_blocked + 1);
        any |= rd8(targets_struck);
        any |= rd8(targets_struck + 1);
        if (any != 0) {
            wr8(slot_80_kind, 0);
            wr8(slot_81_kind, 0);
            wr8(slot_82_kind, 0);
            wr8(slot_83_kind, 0);
            wr8(slot_84_kind, 0);
            wr8(animation_last_slots_only, 0);
            wr8(layer3_animation_held, 0);
            wr8(layer1_animation_held, 0);
        }
        hide_thread(slot_80_hand);
        hide_thread(slot_81_hand);
        hide_thread(slot_82_hand);
        hide_thread(slot_83_hand);
        hide_thread(slot_84_hand);
    }

    for (at = 0; at != TARGETS * TARGET_THREADS; at += TARGET_THREADS) {
        bool carry = false;

        if ((rd8(targets_blocked) & 1) || (rd8(targets_apart) & 1)) {
            drop_thread(slot_1_kind + at);
            drop_thread(slot_2_kind + at);
            drop_thread(slot_3_kind + at);
            drop_thread(slot_4_kind + at);
            drop_thread(slot_5_kind + at);
            drop_thread(slot_6_kind + at);
            drop_thread(slot_7_kind + at);
        } else if (!(rd8(targets_struck) & 1)) {
            u16 thread = at;

            wr8(display_scratch_5, TARGET_THREADS / THREAD);
            do {
                hide_thread(slot_hand + thread);
                thread += THREAD;
            } while (dec8(display_scratch_5) != 0);
        }
        carry = bits_down(targets_blocked + 1, carry);
        carry = bits_down(targets_blocked, carry);
        carry = bits_down(targets_struck + 1, carry);
        carry = bits_down(targets_struck, carry);
        carry = bits_down(targets_apart + 1, carry);
        (void)bits_down(targets_apart, carry);
    }
    wr16(targets_blocked, apart);
}
