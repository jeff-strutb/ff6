/* Starting an animation's scripts on everybody it is meant for, and running it. */
#include "ff6.h"

enum {
    BATTLERS = 10,          /* four party members, then six enemies */
    PARTY = 4,
    ENEMY = 0x80,           /* bit of a battler's number: an enemy */
    NONE = 0xFFFF,
    LAYER1_THREAD = 0x0500, /* records of the scripts that draw on the layers */
    LAYER3_THREAD = 0x0510
};

static u8 scene_byte(u8 i)
{
    return rd8(AT(0x7E, rd16(display_action_pointer)) + i);
}

/* The battler's number as the scripts take it. */
static u8 battler_name(u8 battler)
{
    return battler >= PARTY ? battler | ENEMY : battler;
}

/* The records of the scripts that belong to one battler. */
static u16 thread_of(u8 battler)
{
    return rd16(battler_slots + (battler & 0x0F) * 2);
}

/* Shifts the word at $0012 down one bit with `carry` coming in at the top. */
static void next_target_bit(bool carry)
{
    u8 high = rd8(display_scratch_2 + 1);

    wr8(display_scratch_2 + 1, high >> 1 | carry << 7);
    wr8(display_scratch_2, rd8(display_scratch_2) >> 1 | (high & 1) << 7);
}

/*
 * @routine C1:A798 BattleGfxPlaySpell
 * WHAT IT DOES: Plays the animation of a spell or skill from its actors to its targets.
 * HOW: The first ten bytes of the scene's data name for each battler the one he aims at.
 * Those who aim make the target mask at $613D (bits from C1:A75A) and the list at $6142.
 * After the animation is ready, a sprite script starts for every battler in the mask,
 * with the size and number of the animation's own frames; for a member whose blocking
 * byte (from $0A of the scene's data on) is 3, animation $48 at one by one tile starts
 * instead. Without sprites and blockers this is left out. The mask of those who are hit
 * (from $0E of the data, party in the low four bits) goes on to the part that finishes.
 * WAITS: yes, until the animation is over.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxPlaySpell(void)
{
    enum { BLOCKED_BY = 0x0A, HIT_PARTY = 0x0E, HIT_ENEMIES = 0x0F, SPECIAL_BLOCK = 3 };
    u8 seen;
    u16 hit;

    (void)BattleGfxKeepEnemyLooks();
    inc8(blow_list_on);
    wr16(aimed_members, 0);
    for (u8 i = 0; i != BATTLERS; i++) {
        u8 aim = scene_byte(i);
        if (!(aim & 0x80)) {
            set8(aimed_members, rd8(target_bits + i * 2));
            set8(aimed_enemies, rd8(target_bits + 1 + i * 2));
            aim = scene_byte(i);
            aim = aim >= PARTY ? aim - PARTY : aim | 0x80;
        }
        wr8(blow_targets + i, aim);
    }
    BattleGfxResetAnimationState();
    wr16(display_scratch_8, 0);
    BattleGfxOpenAnimation(rd8(AT(0x7E, rd16(display_command_pointer)) + 2));

    wr8(display_scratch_2, rd8(aimed_members) << 4);
    wr8(display_scratch_2 + 1, rd8(aimed_enemies));
    wr8(targets_struck, scene_byte(HIT_PARTY) << 4);
    seen = scene_byte(HIT_ENEMIES);
    wr8(targets_struck + 1, seen);
    wr8(enemies_targeted, seen);
    wr16(display_scratch_2, rd16(display_scratch_2) >> 4);
    hit = rd16(targets_struck) >> 4;
    wr16(targets_struck, hit);
    wr8(animation_target_count, 0);
    wr8(display_scratch_7, 1);
    wr8(targets_loop_rounds, 1);

    seen = rd8(targets_blocked);
    seen |= rd8(targets_blocked + 1);
    seen |= rd8(targets_apart);
    seen |= rd8(targets_apart + 1);
    if (seen == 0 && (rd16(animation_sprites) & 0x8000)) {
        BattleGfxRunAnimation(hit);
        return;
    }

    do {
        bool blocked = false, carry;
        u16 thread;
        u8 battler;

        wr8(animation_actor, battler_name(rd8(animation_target_count)));
        wr8(animation_target, battler_name(scene_byte(rd8(animation_target_count))));
        thread = thread_of(rd8(animation_target_count));

        battler = rd8(animation_target_count);
        carry = battler >= PARTY;
        if (battler < PARTY) {
            u8 blocker = scene_byte(battler + BLOCKED_BY);
            carry = blocker >= SPECIAL_BLOCK;
            blocked = blocker == SPECIAL_BLOCK;
        }
        if (blocked || (rd8(display_scratch_2) & 1)) {
            u16 kept;

            if (blocked) {
                wr16(display_scratch_10, 0x0101);
                wr16(display_scratch_11, 0x0048);
            } else {
                wr16(display_scratch_10, rd16(sprite_frame_size));
                wr16(display_scratch_11, rd16(animation_sprites));
            }
            kept = rd16(display_scratch_2);
            wr8(targets_struck, 1);
            carry = BattleGfxStartAnimation(thread).c;
            wr16(display_scratch_2, kept);
        }
        /* What comes in at the top is only what the last compare or the start of the
           script left in the carry; ten steps do not bring it down to where it is read. */
        next_target_bit(carry);
        inc8(animation_target_count);
    } while (rd8(animation_target_count) != BATTLERS);
    BattleGfxRunAnimation(hit);
}

/* Starts the script of one layer, seen from the first actor. */
static void start_layer_script(u16 thread, u32 size, u32 animation, u8 layer)
{
    (void)BattleGfxPickBlowTarget(0);     /* takes nothing from its caller but a high byte of 0 */
    wr8(animation_target, rd8(display_scratch_2));
    wr8(display_scratch_7, 1);
    wr16(display_scratch_10, rd16(size));
    wr16(display_scratch_11, rd16(animation));
    (void)BattleGfxStartAnimation(thread);
    set8(slot_layers + thread, layer);
}

/*
 * @routine C1:A8B0 BattleGfxRunAnimation
 * WHAT IT DOES: Starts what else an animation has, runs it to its end and puts the
 * display back.
 * HOW: A script each for layer 1 and layer 3 if the animation draws there, their record
 * marked with the layer; one for the extra sprite animation, on the battler $0010 names
 * when $62D0 is on, else on the first who acts. Then the animation runs, the effects of
 * the hits follow, and the colours, layers and enemy palettes are set back. The scene's
 * data pointer is moved on past the 16 bytes that were used.
 * WAITS: yes, until the animation is over.
 * Entry: mask of the battlers who are hit, party in the low four bits. Exit: nothing.
 */
void BattleGfxRunAnimation(u16 hit)
{
    if (!(rd16(animation_layer1) & 0x8000)) {
        start_layer_script(LAYER1_THREAD, layer1_frame_size, animation_layer1, 1);
    }
    if (!(rd16(animation_layer3) & 0x8000)) {
        start_layer_script(LAYER3_THREAD, layer3_frame_size, animation_layer3, 2);
    }

    if (rd16(animation_extra) != NONE) {
        u16 high = 0;       /* the upper half of the battler's number, never cleared */
        u8 actor = 0;

        wr8(display_scratch_7, 1);
        wr16(display_scratch_10, rd16(actor_frame_size));
        wr16(display_scratch_11, rd16(animation_extra));
        for (u8 i = 0;;) {
            u8 aim = scene_byte(i);
            if (!(aim & 0x80)) {
                u8 chosen;

                wr8(animation_target, battler_name(aim));
                chosen = rd8(one_striker);
                if (chosen != 0) {
                    high = BattleGfxWhoActs(chosen) & 0xFF00;
                    actor = rd8(display_scratch_1);
                } else {
                    actor = battler_name(i);
                    wr8(display_scratch_1, actor);
                }
                break;
            }
            i++;
            if (i == BATTLERS) {
                actor = aim;    /* nobody acts: the last byte looked at is taken */
                wr8(display_scratch_1, actor);
                break;
            }
        }
        BattleGfxStartExtraThread(rd16(battler_slots + (u16)((high | (actor & 0x0F)) << 1)));
    }

    wr16(targets_apart, 0);
    wr16(targets_struck, hit);
    wr8(effect_slots_settled, 0);
    BattleGfxStartScreenEffect(0);
    wr16(targets_struck, hit);
    wr16(targets_apart, 0);
    BattleGfxSettleTargetThreads();
    (void)BattleGfxKeepColours();
    (void)BattleGfxPlayAnimation();
    (void)BattleGfxRestoreEnemyLooks();
    (void)BattleGfxEndAttackScreen();
    wr8(blow_list_on, 0);
    wr8(one_striker, 0);
    BattleGfxNextAction();
}
