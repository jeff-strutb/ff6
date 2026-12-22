/* Starting the threads an attack's animation is played by. */
#include "ff6.h"

/* A thread has 16 bytes in each of four tables, at $6A2E, $6F7E, $74CE and $64DE. Every
   target has eight threads, $80 bytes; from $500 on stand those of the whole screen. */
enum { THREAD = 0x10, IS_ENEMY = 0x80, FIRST_ENEMY = 4 };

/*
 * @routine C1:B1BD BattleGfxStartScriptThreadFar
 * WHAT IT DOES: Starts an animation thread on a script given by its address, for bank C2.
 * HOW: Calls the routine that does it.
 * WAITS: no.
 * Entry: X the thread, $22 its picture table, $24 the script. Exit: as C1:B1C1.
 */
u16 BattleGfxStartScriptThreadFar(u16 thread)
{
    return BattleGfxStartScriptThread(thread);
}

/*
 * @routine C1:B1C1 BattleGfxStartScriptThread
 * WHAT IT DOES: Starts an animation thread on a script given by its address.
 * HOW: Every target counts as struck and none as set apart; the target is $613F as it
 * stands. The thread is wiped, gets its picture table and its place in the script after
 * the two bytes of its head, and the common part fills in the rest.
 * WAITS: no.
 * Entry: X the thread, $22 its picture table, $24 the script, $26 its bank, $10 who acts.
 * Exit: A's low byte is 1. $22 and $24 are as before.
 */
u16 BattleGfxStartScriptThread(u16 thread)
{
    u16 pictures, script, at;

    wr16(animation_slot, thread);
    wr8(targets_struck, 0xFF);
    wr8(targets_struck + 1, 0xFF);
    wr8(targets_blocked, 0);
    wr8(targets_blocked + 1, 0);
    wr8(display_scratch_2, rd8(animation_target));
    wr8(thread_pause_step, 0);
    wr8(display_scratch_6, 1);
    wr8(display_scratch_7, 1);
    pictures = rd16(display_scratch_10);
    script = rd16(display_scratch_11);
    BattleGfxWipeThread();
    at = rd16(animation_slot);
    wr16(slot_width + at, rd16(display_scratch_10));
    wr16(display_scratch_10, rd16(display_scratch_11));
    at = rd16(animation_slot);
    wr16(slot_script_place + at, script + 2);
    return BattleGfxFillThread(0, at, script, pictures).a;
}

/*
 * @routine C1:B205 BattleGfxStartExtraThread
 * WHAT IT DOES: Starts one of the threads of an attack's extra animation.
 * HOW: The thread stands one after the one given, six after it for screen effect $18.
 * Each start waits eight steps longer than the one before, and the thread is of kind 3.
 * WAITS: no.
 * Entry: X the thread before it, $22 the picture table, $24 the animation's number, $613F
 * the target, $10 who acts. Exit: nothing.
 */
void BattleGfxStartExtraThread(u16 thread)
{
    enum { EFFECT_WIDE = 0x18 };

    if (rd8(animation_screen_effect) == EFFECT_WIDE) {
        thread += 6 * THREAD;
    } else {
        thread += THREAD;
    }
    wr16(animation_slot, thread);
    wr8(targets_struck, 0xFF);
    wr8(targets_struck + 1, 0xFF);
    wr8(display_scratch_2, rd8(animation_target));
    wr8(thread_pause_step, 8);
    wr8(display_scratch_6, 3);
    (void)BattleGfxLookUpAnimation();
}

/*
 * @routine C1:B23B BattleGfxStartAnimation
 * WHAT IT DOES: Starts an attack's animation on one target.
 * HOW: Attacks with screen effect 2 or 5 play it three times over: on the thread given,
 * on the fourth and on the fifth after it. The pause between two starts comes from the
 * attack's data.
 * WAITS: no.
 * Entry: X the thread, $22 the picture table, $24 the animation's number, $613F the
 * target, $6140 who acts. Exit: A's low byte is the thread's kind, 1; the carry as the
 * common part leaves it.
 */
struct r_a16_c BattleGfxStartAnimation(u16 thread)
{
    struct r_a16_c r;
    u8 effect;

    wr8(thread_pause_step, rd8(animation_target_pause));
    effect = rd8(animation_screen_effect) & 0x7F;
    if (effect != 5 && effect != 2) {
        return BattleGfxStartAnimationThread(thread);
    }
    (void)BattleGfxStartAnimationThread(thread);
    (void)BattleGfxStartAnimationThread(thread + 4 * THREAD);
    r = BattleGfxStartAnimationThread(thread + 5 * THREAD);
    wr16(animation_slot, thread);
    return r;
}

/*
 * @routine C1:B277 BattleGfxStartAnimationThread
 * WHAT IT DOES: Starts one thread of an attack's animation.
 * HOW: Notes who acts in $10 and the target in $12. In a list of blows the target already
 * says by bit 7 that it is an enemy; otherwise the bit is set here for numbers from 4 on.
 * WAITS: no.
 * Entry: X the thread, the rest as for C1:B23B. Exit: as C1:B2CD.
 */
struct r_a16_c BattleGfxStartAnimationThread(u16 thread)
{
    u8 target, blow_list;

    wr16(animation_slot, thread);
    wr8(targets_loop_rounds, rd8(targets_loop_rounds) + 8);
    wr8(display_scratch_1, rd8(animation_actor));
    blow_list = rd8(blow_list_on);
    target = rd8(animation_target);
    if (blow_list == 0 && target >= FIRST_ENEMY) {
        target |= IS_ENEMY;
    }
    wr8(display_scratch_2, target);
    wr8(display_scratch_6, 1);
    return BattleGfxLookUpAnimation();
}

/*
 * @routine C1:B2A1 BattleGfxLookUpAnimation
 * WHAT IT DOES: Wipes the thread at $7AF6 and points it at an animation by its number.
 * HOW: The scripts stand in bank $D0, their addresses in the table at $D1:EAD8. The
 * thread gets its picture table and its place in the script after the two bytes of its
 * head; the common part fills in the rest.
 * WAITS: no.
 * Entry: $22 the picture table, $24 the animation's number, $10 who acts, $12 the target,
 * $1A the thread's kind, $1C its pause, $60A9 what the next one waits longer. Exit: as
 * C1:B2CD; $22 and $24 are as before.
 */
struct r_a16_c BattleGfxLookUpAnimation(void)
{
    enum { SCRIPT_BANK = 0xD0 };
    u16 pictures, number, at, script;

    wr8(display_scratch_12, SCRIPT_BANK);
    pictures = rd16(display_scratch_10);
    number = rd16(display_scratch_11);
    BattleGfxWipeThread();
    at = rd16(animation_slot);
    wr16(slot_width + at, rd16(display_scratch_10));
    script = rd16(animation_scripts + (u16)(rd16(display_scratch_11) << 1));
    wr16(display_scratch_10, script);
    at = rd16(animation_slot);
    wr16(slot_script_place + at, script + 2);
    return BattleGfxFillThread(0, at, number, pictures);
}

/*
 * @routine C1:B2CD BattleGfxFillThread
 * WHAT IT DOES: Fills in a new animation thread: its speed, its pause, who acts and at
 * whom, where it plays, which way it faces, and how large the target is.
 * HOW: The upper half of the script's first byte is the speed. The place on the target
 * and the place at the actor are worked out by two routines that answer in $14 and $16.
 * The picture is turned round when the actor faces the other way: a member's facing is at
 * $7B10, an enemy's comes from $80F3 and $617E. A member counts as two tiles wide and
 * three high, an enemy's size is in $812F. The kind is written last and starts the thread.
 * WAITS: no.
 * Entry: X the thread, A's high byte is handed on, $22 the script, $26 its bank. The last
 * two parameters are what $24 and $22 are to be set back to. Exit: A's low byte is the
 * thread's kind. The carry: for a member bit 2 of the facing, for an enemy set only when
 * its number is below 4.
 */
struct r_a16_c BattleGfxFillThread(u16 a, u16 thread, u16 number, u16 pictures)
{
    struct r_a16_c r;
    u8 bank, head, pause, actor, facing, target, kind;
    u16 word;

    wr8(slot_target_struck + thread, rd8(targets_struck) & 1);
    wr8(slot_picture_attributes + thread, 6);
    bank = rd8(display_scratch_12);
    wr8(display_scratch_11, bank);
    wr8(slot_script_place + 2 + thread, bank);
    head = rd8(rd24(display_scratch_10));
    wr8(slot_speed + thread, (head >> 4) + 1);
    wr8(slot_countdown + thread, rd8(display_scratch_7));
    pause = rd8(display_scratch_7);
    pause += rd8(thread_pause_step);
    wr8(display_scratch_7, pause);
    wr8(slot_copy_number + thread, 0);
    wr8(slot_first_tile + thread, 0x40);
    wr8(slot_owner + thread, rd8(display_scratch_1));
    target = rd8(display_scratch_2);
    wr8(slot_target + thread, target);

    BattleGfxPlaceAtStruck(W(HI(a), target), thread);
    word = rd16(display_scratch_3);
    wr16(slot_end_x + thread, word);
    wr16(slot_x + thread, word);
    word = rd16(display_scratch_4);
    wr16(slot_end_y + thread, word);
    wr16(slot_y + thread, word);
    BattleGfxPlaceAtStriker(0, thread);
    wr16(slot_start_x + thread, rd16(display_scratch_3));
    wr16(slot_start_y + thread, rd16(display_scratch_4));

    wr8(slot_layers + thread, 0x30);
    a = BattleGfxWhoActs(0x30);
    actor = rd8(display_scratch_1);
    if (actor & IS_ENEMY) {
        u16 enemy = W(HI(a), ((actor & 0x0F) - FIRST_ENEMY) << 1);

        facing = rd8(enemy_facing + enemy);
        facing ^= rd8(enemy_mirror_now + enemy);
        facing ^= 1;
    } else {
        facing = rd8(member_facing_right + W(HI(a), actor));
    }
    wr8(slot_facing + thread, (facing & 1) << 6);

    target = rd8(display_scratch_2);
    if (target & IS_ENEMY) {
        u8 number_from_4 = (target & 0x7F) - FIRST_ENEMY;
        u16 enemy = W(HI(a), number_from_4 << 1);

        r.c = number_from_4 >> 7;
        wr8(slot_target_size + thread, rd8(enemy_size_tiles + enemy));
        wr8(slot_target_size + 1 + thread, rd8(enemy_size_tiles + 1 + enemy));
    } else {
        r.c = (facing >> 2) & 1;
        wr8(slot_target_size + thread, 2);
        wr8(slot_target_size + 1 + thread, 3);
    }
    wr8(slot_picture_frames + thread, 1);
    kind = rd8(display_scratch_6);
    wr8(slot_kind + thread, kind);
    wr16(display_scratch_11, number);
    wr16(display_scratch_10, pictures);
    r.a = W(HI(a), kind);
    return r;
}

/*
 * @routine C1:B396 BattleGfxWipeThread
 * WHAT IT DOES: Clears everything a thread has.
 * HOW: Its 16 bytes in each of the four tables.
 * WAITS: no.
 * Entry: $7AF6 the thread. Exit: nothing.
 */
void BattleGfxWipeThread(void)
{
    u16 at = rd16(animation_slot);
    u8 i;

    for (i = 0; i < THREAD; i++, at++) {
        wr8(slot_kind + at, 0);
        wr8(slot_start_x + at, 0);
        wr8(slot_offset_x + at, 0);
        wr8(slot_picture_shown + at, 0);
    }
}
