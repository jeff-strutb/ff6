/* attack_animation.c: playing an attack's animation: who is struck, which slots start, and in what order. */
#include "btlgfx/btlgfx_acts.h"
#include "btlgfx/btlgfx_anim_player.h"
#include "btlgfx/btlgfx_effects.h"
#include "btlgfx/btlgfx_enemies.h"

BattlerSet targets_struck, targets_apart, targets_blocked;
bool animation_on_actor;
bool one_striker;
bool blow_list_on;
bool effect_slots_settled;
bool animation_last_slots_only;

/* The blocker that has a picture of its own instead of the attack's. */
enum { BLOCKER_GUARD = 3 };

/* Whether a target is a member who stands behind his guard. */
static bool target_guards(u8 target)
{
    return !animation_on_actor && target < MEMBERS && shown_act->blocks[target] == BLOCKER_GUARD;
}

/*
 * @routine C1:A98C BattleGfxScriptBlowList
 * WHAT IT DOES: The order SHOW_STROKES: one battler strikes up to ten times, each stroke at a target of its own, and
 * all of them are shown in one animation.
 * HOW: Each stroke plays in the slots of the figure that has the number of its place in the list; who aims there is
 * found by blow_targets. A member who guards gets the guard's animation instead.
 */
Flow BattleGfxScriptBlowList(void)
{
    enum { START, OPENING, RUNNING };
    enum { ANIMATION_GUARD = 0x48 };
    FlowStep *step = FLOW_ENTER_PLAIN();

    switch (step->at) {
    case START:
        BattleGfxKeepEnemyLooks();
        one_striker = true;
        blow_list_on = true;
        targets_aimed = 0;
        for (u8 place = 0; place < BATTLERS; place++) {
            u8 target = shown_act->strokes.targets[place];

            if (target < BATTLERS) {
                targets_aimed |= battler_bit(place);
            }
            blow_targets[place] = target;
        }
        (void)BattleGfxPickBlowTarget();
        BattleGfxResetAnimationState();
        step->at = OPENING;
        /* fall through */
    case OPENING: {
        u8 wait = 1;
        u8 actor;

        if (BattleGfxOpenAnimation(shown_order->number) == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        (void)BattleGfxPickBlowTarget();
        targets_loop_rounds = 1;
        for (u8 place = 0; place < BATTLERS; place++) {
            u8 target = shown_act->strokes.targets[place];
            u8 slot = place * SLOTS_EACH;

            if (target_guards(target)) {
                BattleGfxStartAnimation(slot, ANIMATION_GUARD, (FrameSize){ 1, 1 }, target, &wait);
            } else if (target < BATTLERS && animation.sprites_start) {
                BattleGfxStartAnimation(slot, animation.sprites, sprite_frame_size, target, &wait);
            }
        }
        actor = BattleGfxWhoActs();
        if (actor < MEMBERS) {
            member_figures[actor].act_pose = 0;
        }
        step->at = RUNNING;
    }
        /* fall through */
    case RUNNING:
        if (BattleGfxRunAnimation(targets_aimed) == FLOW_WAITS) {
            return FLOW_WAITS;
        }
    }
    return flow_done();
}

/*
 * @routine C1:AAE7 BattleGfxStartLayerAnimations
 * WHAT IT DOES: Starts the animations that an attack plays on layers 1 and 3, at the act's first target.
 */
void BattleGfxStartLayerAnimations(void)
{
    u8 wait;

    if (animation.layer_1_starts) {
        wait = 1;
        BattleGfxStartAnimation(SLOT_LAYER_1, animation.layer_1, layer_1_frame_size, BattleGfxPickTarget(), &wait);
        anim_slots[SLOT_LAYER_1].on_layer_1 = true;
    }
    if (animation.layer_3_starts) {
        wait = 1;
        BattleGfxStartAnimation(SLOT_LAYER_3, animation.layer_3, layer_3_frame_size, BattleGfxPickTarget(), &wait);
        anim_slots[SLOT_LAYER_3].on_layer_3 = true;
    }
}

/*
 * @routine C1:AB40 BattleGfxResetAnimationState
 * WHAT IT DOES: Puts the switches of the animation player back to their resting values.
 */
void BattleGfxResetAnimationState(void)
{
    effect_records_enemy = 1;
    effect_records_member = 1;
    effect_records_in_turns = false;
    layer_1_picture.held = false;
    layer_3_picture.held = false;
    animation_last_slots_only = false;
}

/*
 * @routine C1:AB55 BattleGfxBeginAttack
 * WHAT IT DOES: Makes ready for an attack: remembers how the enemies are shown, reads the targets, lets the acting
 * figure turn, and resets the player.
 */
Flow BattleGfxBeginAttack(void)
{
    enum { START, READYING };
    FlowStep *step = FLOW_ENTER_PLAIN();

    switch (step->at) {
    case START:
        loose_effect_behind = false;
        BattleGfxKeepEnemyLooks();
        BattleGfxReadTargets();
        step->at = READYING;
        /* fall through */
    case READYING:
        if (BattleGfxReadyActor() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        BattleGfxResetAnimationState();
    }
    return flow_done();
}

/* Which glow goes before a spell: one of casting_glows, or none. */
static int glow_of(u16 attack)
{
    enum { FIRST_OF_EFFECT = 0x18, FIRST_ESPER = 0x36, FIRST_WITHOUT = 0x51 };

    if (attack >= FIRST_NEW_ATTACK) {
        return attack == ATTACK_VALOR ? 1 : attack <= ATTACK_GRAVIJA ? 0 : 2;
    }
    if (attack >= FIRST_WITHOUT) {
        return -1;
    }
    return attack < FIRST_OF_EFFECT ? 0 : attack < FIRST_ESPER ? 1 : 2;
}

/*
 * @routine C1:AB9C BattleGfxPlayCasting
 * WHAT IT DOES: Plays the glow round a member who casts a spell, before the spell itself. It is an animation like any
 * other, but on him.
 */
static Flow play_casting(void)
{
    enum { START, OPENING, PLAYING, ENDING };
    FlowStep *step = FLOW_ENTER_PLAIN();
    int glow = glow_of(shown_order->number);

    switch (step->at) {
    case START:
        if (glow < 0) {
            step->at = ENDING;
            break;
        }
        animation_on_actor = true;
        step->at = OPENING;
        /* fall through */
    case OPENING:
        if (BattleGfxOpenAnimation(casting_glows[glow]) == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        step->at = PLAYING;
        /* fall through */
    case PLAYING:
        if (BattleGfxPlayAttack() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        BattleGfxMarkActorDone();
        BattleGfxResetAnimationState();
        step->at = ENDING;
    }
    animation_on_actor = false;
    BattleGfxClearActorPose();
    return flow_done();
}

/* The records begin with the first 256 attacks'; those of the new ones come last. */
static u16 record_of_attack(u16 attack)
{
    return attack < FIRST_NEW_ATTACK ? attack : attack - FIRST_NEW_ATTACK + FIRST_NEW_RECORD;
}

/*
 * @routine C1:ABE8 BattleGfxShowMagic
 * WHAT IT DOES: Shows a spell, for the commands Magic, X-Magic and Summon: a member who casts it gets his glow, unless
 * the record says that he stays, and if anybody is a target the spell's animation is played. One spell is shown as
 * three strikes with a weapon instead.
 */
Flow BattleGfxShowMagic(void)
{
    enum { START, STRIKING, BEGINNING, CASTING, OPENING, PLAYING, CLEARING };
    enum { SPELL_THREE_STRIKES = 0xF9, WEAPON_OF_THREE = 0x4E, STRIKES = 3 };
    struct { u8 strikes; } *k;
    FlowStep *step = FLOW_ENTER(k);

    for (;;) {
        switch (step->at) {
        case START:
            if (shown_order->number != SPELL_THREE_STRIKES) {
                step->at = BEGINNING;
                break;
            }
            shown_order->number = 0;
            shown_order->detail = WEAPON_OF_THREE;
            step->at = STRIKING;
            /* fall through */
        case STRIKING:
            if (BattleGfxStrike() == FLOW_WAITS) {
                return FLOW_WAITS;
            }
            if (++k->strikes == STRIKES) {
                return flow_done();
            }
            break;
        case BEGINNING:
            if (BattleGfxBeginAttack() == FLOW_WAITS) {
                return FLOW_WAITS;
            }
            BattleGfxClearActorPose();
            step->at = CASTING;
            /* fall through */
        case CASTING:
            if (shown_act->at.actor < MEMBERS && !shown_act->at.actor_stays && play_casting() == FLOW_WAITS) {
                return FLOW_WAITS;
            }
            if (!BattleGfxAnyTargets()) {
                step->at = CLEARING;
                break;
            }
            step->at = OPENING;
            /* fall through */
        case OPENING:
            if (BattleGfxOpenAnimation(record_of_attack(shown_order->number)) == FLOW_WAITS) {
                return FLOW_WAITS;
            }
            step->at = PLAYING;
            /* fall through */
        case PLAYING:
            if (BattleGfxPlayAttack() == FLOW_WAITS) {
                return FLOW_WAITS;
            }
            step->at = CLEARING;
            /* fall through */
        case CLEARING:
            if (BattleGfxClearAnimationMaps() == FLOW_WAITS) {
                return FLOW_WAITS;
            }
            return flow_done();
        }
    }
}

/*
 * @routine C1:AC58 BattleGfxPlayAttack
 * WHAT IT DOES: Plays the attack whose animation is loaded, from its start to its end.
 */
Flow BattleGfxPlayAttack(void)
{
    enum { STARTING, PLAYING, ENDING };
    FlowStep *step = FLOW_ENTER_PLAIN();

    switch (step->at) {
    case STARTING:
        if (BattleGfxStartAttack() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        step->at = PLAYING;
        /* fall through */
    case PLAYING:
        if (BattleGfxPlayAnimation() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        BattleGfxRestoreEnemyLooks();
        step->at = ENDING;
        /* fall through */
    case ENDING:
        if (BattleGfxEndAttackScreen() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
    }
    return flow_done();
}

/* A slot on each target: the attack's own animation, or that of what keeps it off. */
static void start_on_targets(void)
{
    enum { ANIMATION_GUARD = 0x63, ANIMATION_APART = 0x42 };
    u8 wait = 1;

    targets_loop_rounds = 1;
    for (u8 target = 0; target < BATTLERS; target++) {
        u8 slot = target * SLOTS_EACH;

        if (target_guards(target)) {
            BattleGfxStartAnimation(slot, ANIMATION_GUARD, (FrameSize){ 1, 1 }, target, &wait);
        } else if (targets_apart & battler_bit(target)) {
            BattleGfxStartAnimation(slot, ANIMATION_APART, (FrameSize){ 2, 2 }, target, &wait);
        } else if ((shown_act->at.aimed & battler_bit(target)) && animation.sprites_start) {
            BattleGfxStartAnimation(slot, animation.sprites, sprite_frame_size, target, &wait);
        }
    }
}

/* The extra animation: one for the whole screen, or up to six copies of it on who acts. */
static void start_extra(void)
{
    enum { EFFECT_SIX_COPIES = 0x11, EFFECT_THREE_COPIES = 0x12 };
    u8 wait = 1;
    u8 slot, copies;

    if (animation.extra == ANIMATION_NONE) {
        return;
    }
    if (animation.extra_on_screen) {
        BattleGfxStartAnimation(SLOT_EXTRA, animation.extra, actor_frame_size, BattleGfxPickTarget(), &wait);
        return;
    }
    copies = animation.screen_effect == EFFECT_THREE_COPIES ? 3 : animation.screen_effect == EFFECT_SIX_COPIES ? 6 : 1;
    slot = BattleGfxWhoActs() * SLOTS_EACH;
    for (; copies != 0; copies--) {
        BattleGfxStartExtraThread(slot, animation.extra, actor_frame_size, BattleGfxWhoActs(), BattleGfxPickTarget(),
                                  &wait);
        slot++;
    }
}

/*
 * @routine C1:AC68 BattleGfxStartAttack
 * WHAT IT DOES: Starts everything an attack's animation is made of: a slot on each target, those of the layers, the
 * extra animation and the screen effect.
 * HOW: A glow on who acts counts everybody as struck, so that nothing of it is held back.
 */
Flow BattleGfxStartAttack(void)
{
    enum { START, EFFECT };
    FlowStep *step = FLOW_ENTER_PLAIN();

    switch (step->at) {
    case START:
        targets_struck = shown_act->at.hit;
        targets_apart = shown_act->at.bounced;
        enemies_targeted = (u8)(shown_act->at.hit >> MEMBERS);
        if (animation_on_actor) {
            targets_struck = ALL_BATTLERS;
            targets_apart = 0;
        }
        animation_actor = BattleGfxWhoActs();
        start_on_targets();
        BattleGfxStartLayerAnimations();
        start_extra();
        effect_slots_settled = false;
        step->at = EFFECT;
        /* fall through */
    case EFFECT:
        if (BattleGfxStartScreenEffect() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        BattleGfxSettleTargetThreads();
        BattleGfxKeepColours();
    }
    return flow_done();
}

/* An ordinary slot ends; an extra one goes on, cut down. */
static void cut_down(AnimSlot *slot)
{
    slot->kind = slot->kind == SLOT_CUT_DOWN || slot->kind == SLOT_EXTRA_ONE ? SLOT_CUT_DOWN : SLOT_FREE;
}

/* The loose slots when nobody is struck in the plain way. */
static void settle_loose_slots(void)
{
    bool anybody = (targets_struck | targets_apart | targets_blocked) != 0;

    for (int slot = LOOSE_SLOTS; slot < ANIM_SLOTS; slot++) {
        if (anybody) {
            anim_slots[slot].kind = SLOT_FREE;
        }
        anim_slots[slot].missed = true;
    }
    if (anybody) {
        animation_last_slots_only = false;
        layer_1_picture.held = false;
        layer_3_picture.held = false;
    }
}

/*
 * @routine C1:AE2C BattleGfxSettleTargetThreads
 * WHAT IT DOES: Once an attack's slots are started, changes those of the targets it does not strike in the plain way.
 * HOW: If nobody is struck without warding it off or throwing it back, the slots of the whole screen are marked as
 * missing, and ended if the attack has anybody at all. Then each figure: who wards it off or throws it back keeps only
 * his first slot, and those of one who is not struck are all marked as missing. Nothing is done when the screen effect
 * has settled the slots itself.
 */
void BattleGfxSettleTargetThreads(void)
{
    BattlerSet not_plain = targets_apart | targets_blocked;

    if (effect_slots_settled) {
        return;
    }
    for (int member = 0; member < MEMBERS; member++) {
        member_figures[member].blocker = shown_act->blocks[member];
    }
    if ((targets_struck & ~not_plain) == 0) {
        settle_loose_slots();
    }
    for (u8 figure = 0; figure < BATTLERS; figure++) {
        AnimSlot *slots = anim_slots_of(figure);

        if (not_plain & battler_bit(figure)) {
            for (int i = 1; i < SLOTS_EACH; i++) {
                cut_down(&slots[i]);
            }
        } else if (!(targets_struck & battler_bit(figure))) {
            for (int i = 0; i < SLOTS_EACH; i++) {
                slots[i].missed = true;
            }
        }
    }
}
