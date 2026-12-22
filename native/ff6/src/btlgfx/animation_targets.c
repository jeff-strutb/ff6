/* animation_targets.c: starting an animation's scripts on everybody it is meant for, and playing it. */
#include "btlgfx/btlgfx_acts.h"
#include "btlgfx/btlgfx_anim_player.h"
#include "btlgfx/btlgfx_effects.h"
#include "btlgfx/btlgfx_enemies.h"

/* Whom the act has shown: a set of those who aim at somebody, and whom each of them aims at. */
static void note_targets(void)
{
    targets_aimed = 0;
    for (u8 figure = 0; figure < BATTLERS; figure++) {
        blow_targets[figure] = shown_act->strokes.targets[figure];
        if (blow_targets[figure] != NOBODY) {
            targets_aimed |= (BattlerSet)(1 << figure);
        }
    }
}

/* The animation, or a member's guard in its place, for everybody who aims at somebody. */
static void start_on_targets(void)
{
    enum { GUARD_SHOWN = 3, GUARD_ANIMATION = 0x48 };
    u8 wait = 1;

    for (u8 figure = 0; figure < BATTLERS; figure++) {
        u8 slot = (u8)(figure * SLOTS_EACH);
        u8 target = shown_act->strokes.targets[figure];

        animation_actor = figure;
        animation_target = target;
        if (figure < MEMBERS && shown_act->blocks[figure] == GUARD_SHOWN) {
            BattleGfxStartAnimation(slot, GUARD_ANIMATION, (FrameSize){ 1, 1 }, target, &wait);
        } else if (targets_aimed & (1 << figure)) {
            BattleGfxStartAnimation(slot, animation.sprites, sprite_frame_size, target, &wait);
        }
    }
}

/*
 * @routine C1:A798 BattleGfxPlaySpell
 * WHAT IT DOES: Plays the animation of a spell or skill where each figure has a target of his own.
 * HOW: The sprites are left out when the animation has none to start and nobody wards it off or throws it back.
 */
Flow BattleGfxPlaySpell(void)
{
    enum { START, OPEN, TARGETS, RUN };
    struct { BattlerSet struck; } *k;
    FlowStep *step = FLOW_ENTER(k);

    switch (step->at) {
    case START:
        BattleGfxKeepEnemyLooks();
        blow_list_on = true;
        note_targets();
        BattleGfxResetAnimationState();
        step->at = OPEN;
        // fall through
    case OPEN:
        if (BattleGfxOpenAnimation(shown_order->number) == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        step->at = TARGETS;
        // fall through
    case TARGETS:
        k->struck = shown_act->throwers;
        targets_struck = k->struck;
        enemies_targeted = (u8)(k->struck >> MEMBERS);
        targets_loop_rounds = 1;
        if (animation.sprites_start || targets_blocked != 0 || targets_apart != 0) {
            start_on_targets();
        }
        step->at = RUN;
        // fall through
    case RUN:
        if (BattleGfxRunAnimation(k->struck) == FLOW_WAITS) {
            return FLOW_WAITS;
        }
    }
    return flow_done();
}

/* Starts the script of one layer, seen from the first who acts. */
static AnimSlot *start_layer_script(u8 slot, u16 number, FrameSize size)
{
    u8 target = BattleGfxPickBlowTarget();
    u8 wait = 1;

    BattleGfxStartAnimation(slot, number, size, target, &wait);
    return &anim_slots[slot];
}

/* The extra animation, on the first who aims at somebody, or on the one who strikes when there is just one. */
static void start_extra(void)
{
    for (u8 figure = 0; figure < BATTLERS; figure++) {
        u8 target = shown_act->strokes.targets[figure];

        if (target != NOBODY) {
            u8 owner = one_striker ? BattleGfxWhoActs() : figure;
            u8 wait = 1;

            if (owner < BATTLERS) {
                BattleGfxStartExtraThread((u8)(owner * SLOTS_EACH), animation.extra, actor_frame_size, owner, target,
                                          &wait);
            }
            return;
        }
    }
}

/*
 * @routine C1:A8B0 BattleGfxRunAnimation
 * WHAT IT DOES: Starts what else an animation has, plays it to its end and puts the display back.
 */
Flow BattleGfxRunAnimation(BattlerSet struck)
{
    enum { START, EFFECT, PLAY, END };
    FlowStep *step = FLOW_ENTER_PLAIN();

    switch (step->at) {
    case START:
        if (animation.layer_1_starts) {
            start_layer_script(SLOT_LAYER_1, animation.layer_1, layer_1_frame_size)->on_layer_1 = true;
        }
        if (animation.layer_3_starts) {
            start_layer_script(SLOT_LAYER_3, animation.layer_3, layer_3_frame_size)->on_layer_3 = true;
        }
        if (animation.extra != ANIMATION_NONE) {
            start_extra();
        }
        targets_apart = 0;
        targets_struck = struck;
        effect_slots_settled = false;
        step->at = EFFECT;
        // fall through
    case EFFECT:
        if (BattleGfxStartScreenEffect() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        targets_struck = struck;
        targets_apart = 0;
        BattleGfxSettleTargetThreads();
        BattleGfxKeepColours();
        step->at = PLAY;
        // fall through
    case PLAY:
        if (BattleGfxPlayAnimation() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        BattleGfxRestoreEnemyLooks();
        step->at = END;
        // fall through
    case END:
        if (BattleGfxEndAttackScreen() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
    }
    blow_list_on = false;
    one_striker = false;
    BattleGfxNextAction();
    return flow_done();
}
