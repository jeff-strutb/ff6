/* command_acts.c: how the battle commands look: the motion of who acts and the animation that goes with it. */
#include "btlgfx/btlgfx_acts.h"
#include "btlgfx/btlgfx_anim_player.h"
#include "btlgfx/btlgfx_enemies.h"

/* Of command_animations: those played here. */
enum {
    MOTION_MORPH = 0x00, MOTION_REVERT = 0x01, MOTION_STEAL = 0x02,
    MOTION_RUNIC = 0x05, MOTION_RAGE = 0x06, MOTION_SHOCK = 0x07,
    MOTION_CAPTURE = 0x0E, MOTION_CAPTURE_BACK = 0x0F,
    MOTION_GP_RAIN = 0x24, MOTION_LEAP = 0x26, MOTION_HEALTH = 0x27,
    MOTION_POSSESS = 0x34, MOTION_CHARGE = 0x35, MOTION_THROW_FRIEND = 0x36, MOTION_CAUGHT = 0x37,
    MOTION_STUMBLE = 0x38, MOTION_CONTROL = 0x39
};

/*
 * @routine C1:BC32 BattleGfxMakeFiguresReady
 * WHAT IT DOES: Gets the figures ready for an act: the enemies' looks put aside, who is aimed at noted, and who acts
 * turned towards them.
 */
Flow BattleGfxMakeFiguresReady(void)
{
    enum { START, READYING };
    FlowStep *step = FLOW_ENTER_PLAIN();

    switch (step->at) {
    case START:
        BattleGfxKeepEnemyLooks();
        BattleGfxReadTargets();
        BattleGfxClearActorPose();
        step->at = READYING;
        /* fall through */
    case READYING:
        if (BattleGfxReadyActor() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
    }
    return flow_done();
}

/*
 * @routine C1:BBDE BattleGfxMotionAndHold
 * WHAT IT DOES: Plays a motion and marks the member who acts as out of his place, so that he is brought back later.
 */
Flow BattleGfxMotionAndHold(u8 motion)
{
    (void)FLOW_ENTER_PLAIN();
    if (BattleGfxPlayCommandOnActor(motion) == FLOW_WAITS) {
        return FLOW_WAITS;
    }
    BattleGfxMarkActorDone();
    return flow_done();
}

/* The same for a motion that is played at the targets. */
static Flow motion_at_targets(u8 motion)
{
    (void)FLOW_ENTER_PLAIN();
    if (BattleGfxPlayCommandOnTargets(motion) == FLOW_WAITS) {
        return FLOW_WAITS;
    }
    BattleGfxMarkActorDone();
    return flow_done();
}

/* The figures are made ready, then the motion is played. */
static Flow ready_and_motion(u8 motion)
{
    enum { READYING, MOVING };
    FlowStep *step = FLOW_ENTER_PLAIN();

    switch (step->at) {
    case READYING:
        if (BattleGfxMakeFiguresReady() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        step->at = MOVING;
        /* fall through */
    case MOVING:
        if (BattleGfxMotionAndHold(motion) == FLOW_WAITS) {
            return FLOW_WAITS;
        }
    }
    return flow_done();
}

/*
 * @routine C1:BBF4 BattleGfxHasTarget
 * WHAT IT DOES: Whether the command has anything to show at a target. If there is none, who acts still gets ready, and
 * the glow of that is all that is seen; but for a monster the answer is yes all the same.
 */
Flow BattleGfxHasTarget(bool *has)
{
    enum { START, READYING, GLOWING };
    FlowStep *step = FLOW_ENTER_PLAIN();

    switch (step->at) {
    case START:
        *has = BattleGfxAnyTargets();
        if (*has) {
            return flow_done();
        }
        step->at = READYING;
        /* fall through */
    case READYING:
        if (BattleGfxMakeFiguresReady() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        if (shown_act->at.by_monster) {
            *has = true;
            return flow_done();
        }
        step->at = GLOWING;
        /* fall through */
    case GLOWING:
        if (BattleGfxPlayAttackData(RECORD_READY) == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        BattleGfxMarkActorDone();
        BattleGfxRestoreEnemyLooks();
    }
    return flow_done();
}

/* The motion is played if there is a target: on who acts, or at the targets. */
static Flow motion_if_target(u8 motion, bool at_targets)
{
    enum { ASKING, MOVING };
    struct { bool has; } *k;
    FlowStep *step = FLOW_ENTER(k);

    switch (step->at) {
    case ASKING:
        if (BattleGfxHasTarget(&k->has) == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        if (!k->has) {
            return flow_done();
        }
        step->at = MOVING;
        /* fall through */
    case MOVING:
        if ((at_targets ? motion_at_targets(motion) : BattleGfxMotionAndHold(motion)) == FLOW_WAITS) {
            return FLOW_WAITS;
        }
    }
    return flow_done();
}

/* The same, but the figures are made ready first. */
static Flow ready_and_motion_if_target(u8 motion, bool at_targets)
{
    enum { READYING, MOVING };
    FlowStep *step = FLOW_ENTER_PLAIN();

    switch (step->at) {
    case READYING:
        if (BattleGfxMakeFiguresReady() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        step->at = MOVING;
        /* fall through */
    case MOVING:
        if (motion_if_target(motion, at_targets) == FLOW_WAITS) {
            return FLOW_WAITS;
        }
    }
    return flow_done();
}

/*
 * @routine C1:BA5C BattleGfxCommand24
 * WHAT IT DOES: A member is thrown by his friend. An act without a target is given to the party's character 13; without
 * him nothing is shown.
 */
Flow BattleGfxCommand24(void)
{
    enum { READYING, ASKING, MOVING };
    enum { CHARACTER_THROWER = 13 };
    struct { bool has; } *k;
    FlowStep *step = FLOW_ENTER(k);

    switch (step->at) {
    case READYING:
        if (BattleGfxMakeFiguresReady() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        if (!BattleGfxAnyTargets()) {
            u8 member = 0;

            while (member < MEMBERS && member_looks[member].character != CHARACTER_THROWER) {
                member++;
            }
            if (member == MEMBERS) {
                return flow_done();
            }
            shown_act->at.actor = member;
        }
        step->at = ASKING;
        /* fall through */
    case ASKING:
        if (BattleGfxHasTarget(&k->has) == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        if (!k->has) {
            return flow_done();
        }
        step->at = MOVING;
        /* fall through */
    case MOVING:
        if (BattleGfxPlayCommandOnActor(MOTION_THROW_FRIEND) == FLOW_WAITS) {
            return FLOW_WAITS;
        }
    }
    return flow_done();
}

/*
 * @routine C1:BA8B BattleGfxCommand23
 * WHAT IT DOES: A charge at the target.
 */
Flow BattleGfxCommand23(void)
{
    return ready_and_motion_if_target(MOTION_CHARGE, false);
}

/*
 * @routine C1:BA99 BattleGfxCommandPossess
 * WHAT IT DOES: The command Possess, at its target.
 */
Flow BattleGfxCommandPossess(void)
{
    return motion_if_target(MOTION_POSSESS, true);
}

/*
 * @routine C1:BAA7 BattleGfxCommandRunic
 * WHAT IT DOES: The command Runic; a monster shows nothing of it.
 */
Flow BattleGfxCommandRunic(void)
{
    enum { READYING, MOVING };
    FlowStep *step = FLOW_ENTER_PLAIN();

    switch (step->at) {
    case READYING:
        if (BattleGfxMakeFiguresReady() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        if (shown_act->at.by_monster) {
            return flow_done();
        }
        step->at = MOVING;
        /* fall through */
    case MOVING:
        if (BattleGfxMotionAndHold(MOTION_RUNIC) == FLOW_WAITS) {
            return FLOW_WAITS;
        }
    }
    return flow_done();
}

/*
 * @routine C1:BAB4 BattleGfxCommand25
 * WHAT IT DOES: A spell is caught with the raised sword, unless no member is aimed at.
 */
Flow BattleGfxCommand25(void)
{
    enum { READYING, MOVING };
    FlowStep *step = FLOW_ENTER_PLAIN();

    switch (step->at) {
    case READYING:
        if (BattleGfxMakeFiguresReady() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        if (shown_act->at.not_at_party) {
            return flow_done();
        }
        step->at = MOVING;
        /* fall through */
    case MOVING:
        if (BattleGfxMotionAndHold(MOTION_CAUGHT) == FLOW_WAITS) {
            return FLOW_WAITS;
        }
    }
    return flow_done();
}

/*
 * @routine C1:BB07 BattleGfxCommand20
 * WHAT IT DOES: A dancer stumbles.
 */
Flow BattleGfxCommand20(void)
{
    return ready_and_motion(MOTION_STUMBLE);
}

/*
 * @routine C1:BB0F BattleGfxCommandDance
 * WHAT IT DOES: The command Dance: the battle's background turns into the dance's own, if the order names one and the
 * present one may change; then the dance goes on like Rage.
 */
Flow BattleGfxCommandDance(void)
{
    enum { READYING, CHANGING, DANCING };
    enum { NO_NEW_BACKGROUND = 0xFF };
    FlowStep *step = FLOW_ENTER_PLAIN();

    switch (step->at) {
    case READYING:
        if (BattleGfxMakeFiguresReady() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        if (background_kept_by_dance[battle_background_shown] || shown_order->detail == NO_NEW_BACKGROUND) {
            step->at = DANCING;
            break;
        }
        step->at = CHANGING;
        /* fall through */
    case CHANGING:
        if (BattleGfxChangeBackground((u8)shown_order->detail) == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        step->at = DANCING;
    }
    if (BattleGfxCommandRage() == FLOW_WAITS) {
        return FLOW_WAITS;
    }
    return flow_done();
}

/*
 * @routine C1:BB28 BattleGfxCommandRage
 * WHAT IT DOES: The command Rage, and the second half of Dance: its motion, unless the actor stays or is a monster,
 * then the attack that came of it, shown as magic if there is a target.
 */
Flow BattleGfxCommandRage(void)
{
    enum { START, READYING, MOVING, ATTACKING };
    FlowStep *step = FLOW_ENTER_PLAIN();

    switch (step->at) {
    case START:
        extra_sounds_on = true;
        step->at = READYING;
        /* fall through */
    case READYING:
        if (BattleGfxMakeFiguresReady() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        step->at = MOVING;
        /* fall through */
    case MOVING:
        if (!shown_act->at.actor_stays && !shown_act->at.by_monster
                && BattleGfxMotionAndHold(MOTION_RAGE) == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        if (!BattleGfxAnyTargets()) {
            return flow_done();
        }
        step->at = ATTACKING;
        /* fall through */
    case ATTACKING:
        if (BattleGfxShowMagic() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
    }
    return flow_done();
}

/*
 * @routine C1:BB46 BattleGfxCommandShock
 * WHAT IT DOES: The command Shock, if there is a target.
 */
Flow BattleGfxCommandShock(void)
{
    return motion_if_target(MOTION_SHOCK, false);
}

/*
 * @routine C1:BB51 BattleGfxCommandControl
 * WHAT IT DOES: The command Control, at its target.
 */
Flow BattleGfxCommandControl(void)
{
    return motion_if_target(MOTION_CONTROL, true);
}

/*
 * @routine C1:BB5F BattleGfxCommandHealth
 * WHAT IT DOES: The command Health: the glow of who gets ready, then its motion. Without a target only the glow.
 */
Flow BattleGfxCommandHealth(void)
{
    enum { ASKING, READYING, GLOWING, MOVING };
    struct { bool has; } *k;
    FlowStep *step = FLOW_ENTER(k);

    switch (step->at) {
    case ASKING:
        if (BattleGfxHasTarget(&k->has) == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        if (!k->has) {
            return flow_done();
        }
        step->at = READYING;
        /* fall through */
    case READYING:
        if (BattleGfxMakeFiguresReady() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        step->at = GLOWING;
        /* fall through */
    case GLOWING:
        if (BattleGfxPlayAttackData(RECORD_READY) == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        step->at = MOVING;
        /* fall through */
    case MOVING:
        if (BattleGfxMotionAndHold(MOTION_HEALTH) == FLOW_WAITS) {
            return FLOW_WAITS;
        }
    }
    return flow_done();
}

/*
 * @routine C1:BB73 BattleGfxCommandLeap
 * WHAT IT DOES: The command Leap, at its target.
 */
Flow BattleGfxCommandLeap(void)
{
    return ready_and_motion_if_target(MOTION_LEAP, true);
}

/*
 * @routine C1:BB84 BattleGfxCommandSteal
 * WHAT IT DOES: The command Steal: its motion at the target. A monster's, or one without a target, has an animation of
 * its own.
 */
Flow BattleGfxCommandSteal(void)
{
    enum { READYING, ASKING, STEALING, READY_AGAIN, READYING_FOR_NOTHING, STEALING_NOTHING };
    struct { bool has; } *k;
    FlowStep *step = FLOW_ENTER(k);

    if (step->at == READYING) {
        if (BattleGfxMakeFiguresReady() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        step->at = shown_act->at.by_monster ? READYING_FOR_NOTHING : ASKING;
    }
    if (step->at == ASKING) {
        if (BattleGfxHasTarget(&k->has) == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        step->at = k->has ? STEALING : READYING_FOR_NOTHING;
    }
    if (step->at == STEALING) {
        if (BattleGfxPlayCommandOnActor(MOTION_STEAL) == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        step->at = READY_AGAIN;
    }
    if (step->at == READY_AGAIN || step->at == READYING_FOR_NOTHING) {
        if (BattleGfxMakeFiguresReady() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        if (step->at == READY_AGAIN) {
            return flow_done();
        }
        step->at = STEALING_NOTHING;
    }
    if (BattleGfxPlayAttackData(RECORD_STEAL_NOTHING) == FLOW_WAITS) {
        return FLOW_WAITS;
    }
    return flow_done();
}

/*
 * @routine C1:BBA2 BattleGfxCommandCapture
 * WHAT IT DOES: The command Capture: the way to the target, the strike with the weapon, and the way back. The member
 * counts as out of his place between them, and no longer afterwards. A monster shows nothing of it.
 */
Flow BattleGfxCommandCapture(void)
{
    enum { READYING, ASKING, GOING, STRIKING, RETURNING, READY_AGAIN };
    struct { bool has; } *k;
    FlowStep *step = FLOW_ENTER(k);

    switch (step->at) {
    case READYING:
        if (BattleGfxMakeFiguresReady() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        if (shown_act->at.by_monster) {
            return flow_done();
        }
        step->at = ASKING;
        /* fall through */
    case ASKING:
        if (BattleGfxHasTarget(&k->has) == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        if (!k->has) {
            return flow_done();
        }
        BattleGfxMarkActorDone();
        step->at = GOING;
        /* fall through */
    case GOING:
        if (BattleGfxPlayCommandOnActor(MOTION_CAPTURE) == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        step->at = STRIKING;
        /* fall through */
    case STRIKING:
        if (BattleGfxStrike() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        step->at = RETURNING;
        /* fall through */
    case RETURNING:
        if (BattleGfxPlayCommandOnActor(MOTION_CAPTURE_BACK) == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        if (!action_not_counted && BattleGfxWhoActs() < MEMBERS) {
            member_figures[BattleGfxWhoActs()].stepped_out = false;
        }
        step->at = READY_AGAIN;
        /* fall through */
    case READY_AGAIN:
        if (BattleGfxMakeFiguresReady() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
    }
    return flow_done();
}

/*
 * @routine C1:BBD9 BattleGfxCommandRevert
 * WHAT IT DOES: The command Revert.
 */
Flow BattleGfxCommandRevert(void)
{
    return ready_and_motion(MOTION_REVERT);
}

/*
 * @routine C1:BBE4 BattleGfxCommandMorph
 * WHAT IT DOES: The command Morph.
 */
Flow BattleGfxCommandMorph(void)
{
    return ready_and_motion(MOTION_MORPH);
}

/*
 * @routine C1:BBEA BattleGfxCommandGpRain
 * WHAT IT DOES: The command GP Rain, if there is a target.
 */
Flow BattleGfxCommandGpRain(void)
{
    return motion_if_target(MOTION_GP_RAIN, false);
}

/*
 * @routine C1:BC10 BattleGfxCommandTools
 * WHAT IT DOES: The command Tools: the animation of the tool that is used, if there is a target.
 */
Flow BattleGfxCommandTools(void)
{
    enum { READYING, ASKING, READY_AGAIN, OPENING, PLAYING };
    struct { bool has; } *k;
    FlowStep *step = FLOW_ENTER(k);

    switch (step->at) {
    case READYING:
        if (BattleGfxMakeFiguresReady() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        step->at = ASKING;
        /* fall through */
    case ASKING:
        if (BattleGfxHasTarget(&k->has) == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        if (!k->has) {
            return flow_done();
        }
        step->at = READY_AGAIN;
        /* fall through */
    case READY_AGAIN:
        if (BattleGfxMakeFiguresReady() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        step->at = OPENING;
        /* fall through */
    case OPENING:
        if (BattleGfxOpenAnimation(RECORD_TOOLS + shown_order->number) == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        step->at = PLAYING;
        /* fall through */
    case PLAYING:
        if (BattleGfxPlayAttack() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        BattleGfxRestoreEnemyLooks();
        BattleGfxMarkActorDone();
    }
    return flow_done();
}

/*
 * @routine C1:BC3E BattleGfxCommandItem
 * WHAT IT DOES: The command Item: the glow of who gets ready, but not for a monster, then the item's own animation if
 * it has one and there is a target.
 */
Flow BattleGfxCommandItem(void)
{
    enum { READYING, GLOWING, OPENING, PLAYING };
    struct { u16 record; } *k;
    FlowStep *step = FLOW_ENTER(k);
    u16 item = shown_order->number;

    switch (step->at) {
    case READYING:
        if (BattleGfxMakeFiguresReady() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        step->at = GLOWING;
        /* fall through */
    case GLOWING:
        if (!shown_act->at.by_monster) {
            if (BattleGfxPlayAttackData(RECORD_READY) == FLOW_WAITS) {
                return FLOW_WAITS;
            }
            BattleGfxMarkActorDone();
        }
        k->record = item >= FIRST_USED_ITEM && item < FIRST_NEW_ITEM ? item_animations[item - FIRST_USED_ITEM]
                                                                     : NO_ANIMATION_RECORD;
        if (k->record == NO_ANIMATION_RECORD || !BattleGfxAnyTargets()) {
            break;
        }
        BattleGfxResetAnimationState();
        step->at = OPENING;
        /* fall through */
    case OPENING:
        if (BattleGfxOpenAnimation(k->record) == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        step->at = PLAYING;
        /* fall through */
    case PLAYING:
        if (BattleGfxPlayAttack() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
    }
    BattleGfxRestoreEnemyLooks();
    return flow_done();
}
