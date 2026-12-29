/* command_scripts.c: what each battle command shows: which glow, which animation, in what order. */
#include "battle/battle_flow.h"
#include "battle/kefka_worldfall.h"
#include "btlgfx/btlgfx_acts.h"
#include "btlgfx/btlgfx_anim_player.h"
#include "btlgfx/btlgfx_anim_slots.h"
#include "btlgfx/btlgfx_enemies.h"
#include "btlgfx/btlgfx_targets.h"

u8 dice_faces[3];

/* Of command_animations: those played here. */
enum {
    MOTION_SWORDTECH = 0x03, MOTION_BLITZ = 0x04,
    MOTION_JUMP_HITS = 0x09, MOTION_JUMP_AT_NOBODY = 0x0A, MOTION_JUMP_MISSES = 0x0B,
    MOTION_THREE_DICE = 0x0C, MOTION_TWO_DICE = 0x0D,
    MOTION_THROWS = 0x14,
    MOTION_SKETCH = 0x25, MOTION_LORE = 0x28, MOTION_RUNNING = 0x29, MOTION_ARMOUR = 0x2A,
    MOTION_JUMPS_WITH_WEAPON = 0x2B
};

/*
 * @routine C1:B7C0 BattleGfxShowArmour
 * WHAT IT DOES: The attacks of a magic armour.
 * HOW: Those from number 0x86 on show the armour's glow, are played like a spell, and then the member counts as out. Of
 * those below, one that strikes nobody shows the glow alone, any other is played like a spell.
 */
static Flow show_armour(void)
{
    enum { START, GLOWING, ATTACKING };
    enum { FIRST_WITH_GLOW = 0x86 };
    struct { bool with_glow; } *k;
    FlowStep *step = FLOW_ENTER(k);

    if (step->at == START) {
        k->with_glow = shown_order->number >= FIRST_WITH_GLOW;
        step->at = k->with_glow || shown_act->at.hit == 0 ? GLOWING : ATTACKING;
    }
    if (step->at == GLOWING) {
        if (BattleGfxPlayCommandOnActor(MOTION_ARMOUR) == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        if (!k->with_glow) {
            return flow_done();
        }
        step->at = ATTACKING;
    }
    if (BattleGfxShowMagic() == FLOW_WAITS) {
        return FLOW_WAITS;
    }
    if (k->with_glow) {
        BattleGfxMarkActorDone();
    }
    return flow_done();
}

/*
 * @routine C1:B7F2 BattleGfxPlayAttackData
 * WHAT IT DOES: Plays one animation of the list, from start to end: the actor gets ready, and the player is reset
 * before and after.
 */
Flow BattleGfxPlayAttackData(u16 record)
{
    enum { READYING, OPENING, PLAYING };
    FlowStep *step = FLOW_ENTER_PLAIN();

    switch (step->at) {
    case READYING:
        if (BattleGfxReadyActor() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        BattleGfxResetAnimationState();
        step->at = OPENING;
        /* fall through */
    case OPENING:
        if (BattleGfxOpenAnimation(record) == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        step->at = PLAYING;
        /* fall through */
    case PLAYING:
        if (BattleGfxPlayAttack() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        BattleGfxResetAnimationState();
    }
    return flow_done();
}

/*
 * @routine C1:B807 BattleGfxShowRow
 * WHAT IT DOES: The command Row: a member changes between the front and the back row. He walks for six frames; which
 * way goes by the row, by him, and by how the two sides stand. For an enemy one frame passes.
 */
static Flow show_row(void)
{
    enum { START, WALKING, SHOWN };
    enum { FRAMES = 6, ROW_WALKING = 4 };
    struct { u8 left; } *k;
    FlowStep *step = FLOW_ENTER(k);
    u8 actor = BattleGfxWhoActs();

    switch (step->at) {
    case START:
        if (figure_is_enemy(actor)) {
            step->at = SHOWN;
            break;
        }
        member_looks[actor].back_row = !member_looks[actor].back_row;
        member_figures[actor].asked_pose_row = ROW_WALKING;
        k->left = FRAMES;
        step->at = WALKING;
        /* fall through */
    case WALKING:
        do {
            if (BattleGfxFrameStep() == FLOW_WAITS) {
                return FLOW_WAITS;
            }
            member_figures[actor].ground_x += member_looks[actor].back_row ? row_steps_back[sides_stand][actor]
                                                                           : row_steps_front[sides_stand][actor];
        } while (--k->left != 0);
        member_figures[actor].asked_pose_row = ROW_NOT_ASKED;
        step->at = SHOWN;
    }
    if (BattleGfxFrameStep() == FLOW_WAITS) {
        return FLOW_WAITS;
    }
    return flow_done();
}

/*
 * @routine C1:B881 BattleGfxStartAttackData
 * @routine C1:B87D BattleGfxStartAttackDataFar
 * WHAT IT DOES: Loads an animation of the list and starts it at the act's own targets, without playing it on.
 */
Flow BattleGfxStartAttackData(u16 record)
{
    enum { START, OPENING, STARTING };
    FlowStep *step = FLOW_ENTER_PLAIN();

    switch (step->at) {
    case START:
        animation_on_actor = false;
        step->at = OPENING;
        /* fall through */
    case OPENING:
        if (BattleGfxOpenAnimation(record) == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        step->at = STARTING;
        /* fall through */
    case STARTING:
        if (BattleGfxStartAttack() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
    }
    return flow_done();
}

/*
 * @routine C1:B8BF BattleGfxPlayCommandData
 * @routine C1:B88D BattleGfxPlayCommandOnTargets
 * @routine C1:B8A1 BattleGfxPlayCommandOnActor
 * WHAT IT DOES: Plays one of the commands' own animations, with the enemies' looks kept: at the act's targets, or on or
 * by the actor before the attack proper. While one of these is played all whom the act is aimed at count as hit.
 */
static Flow play_for_command(u8 number, bool on_actor)
{
    enum { START, PLAYING };
    struct { BattlerSet hit; } *k;
    FlowStep *step = FLOW_ENTER(k);

    switch (step->at) {
    case START:
        k->hit = shown_act->at.hit;
        if (on_actor) {
            animation_on_actor = true;
            shown_act->at.hit = shown_act->at.aimed;
        }
        BattleGfxKeepEnemyLooks();
        BattleGfxReadTargets();
        BattleGfxClearActorPose();
        step->at = PLAYING;
        /* fall through */
    case PLAYING:
        if (BattleGfxPlayAttackData(command_animations[number]) == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        BattleGfxRestoreEnemyLooks();
        BattleGfxClearActorPose();
        shown_act->at.hit = k->hit;
        animation_on_actor = false;
    }
    return flow_done();
}

Flow BattleGfxPlayCommandOnTargets(u8 number)
{
    return play_for_command(number, false);
}

Flow BattleGfxPlayCommandOnActor(u8 number)
{
    return play_for_command(number, true);
}

/*
 * @routine C1:B8E2 BattleGfxShowLore
 * WHAT IT DOES: The command Lore: its glow, unless the actor stays or a monster acts, and the lore like a spell if
 * anybody is a target.
 */
static Flow show_lore(void)
{
    enum { READYING, GLOWING, ATTACKING };
    FlowStep *step = FLOW_ENTER_PLAIN();

    switch (step->at) {
    case READYING:
        if (BattleGfxMakeFiguresReady() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        step->at = GLOWING;
        /* fall through */
    case GLOWING:
        if (!shown_act->at.actor_stays && !shown_act->at.by_monster
                && BattleGfxMotionAndHold(MOTION_LORE) == FLOW_WAITS) {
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
 * @routine C1:B8FD BattleGfxShowSlot
 * WHAT IT DOES: The command Slot, what the machine gave: the glow of who gets ready, and unless a monster acts the
 * attack like a spell.
 */
static Flow show_slot(void)
{
    enum { READYING, GLOWING, ATTACKING, CLEARING };
    FlowStep *step = FLOW_ENTER_PLAIN();

    switch (step->at) {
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
        if (shown_act->at.by_monster) {
            return flow_done();
        }
        step->at = ATTACKING;
        /* fall through */
    case ATTACKING:
        if (BattleGfxShowMagic() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        step->at = CLEARING;
        /* fall through */
    case CLEARING:
        if (BattleGfxClearAnimationMaps() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        BattleGfxMarkActorDone();
        BattleGfxRestoreEnemyLooks();
    }
    return flow_done();
}

/* A skill's own animation, from start to end. */
static Flow play_skill(u16 record)
{
    enum { OPENING, PLAYING };
    FlowStep *step = FLOW_ENTER_PLAIN();

    switch (step->at) {
    case OPENING:
        if (BattleGfxOpenAnimation(record) == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        step->at = PLAYING;
        /* fall through */
    case PLAYING:
        if (BattleGfxPlayAttack() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        BattleGfxRestoreEnemyLooks();
    }
    return flow_done();
}

/*
 * @routine C1:B917 BattleGfxShowBlitz
 * WHAT IT DOES: The command Blitz: its motion, and the blitz itself if anybody is a target.
 */
static Flow show_blitz(void)
{
    enum { READYING, MOVING, ATTACKING };
    FlowStep *step = FLOW_ENTER_PLAIN();

    switch (step->at) {
    case READYING:
        if (BattleGfxMakeFiguresReady() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        step->at = MOVING;
        /* fall through */
    case MOVING:
        if (BattleGfxPlayCommandOnActor(MOTION_BLITZ) == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        step->at = ATTACKING;
        /* fall through */
    case ATTACKING:
        if (BattleGfxAnyTargets() && play_skill(RECORD_BLITZES + shown_order->number) == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        BattleGfxMarkActorDone();
        BattleGfxClearActorPose();
    }
    return flow_done();
}

/*
 * @routine C1:B93E BattleGfxAnyTargets
 * WHAT IT DOES: Whether anybody is aimed at, hit, or throws it back.
 */
bool BattleGfxAnyTargets(void)
{
    return (shown_act->at.aimed | shown_act->at.hit | shown_act->at.bounced) != 0;
}

/*
 * @routine C1:B952 BattleGfxShowCommand38
 * WHAT IT DOES: The throw of two or three dice, at who throws them.
 * HOW: The order has the third die in its number and the other two in the halves of its detail.
 */
static Flow show_dice(void)
{
    enum { READYING, ROLLING };
    FlowStep *step = FLOW_ENTER_PLAIN();

    switch (step->at) {
    case READYING:
        if (BattleGfxMakeFiguresReady() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        dice_faces[0] = shown_order->number & 0x0F;
        dice_faces[1] = (u8)(shown_order->detail >> 4);
        dice_faces[2] = shown_order->detail & 0x0F;
        step->at = ROLLING;
        /* fall through */
    case ROLLING:
        if (BattleGfxPlayCommandOnActor(dice_faces[0] == DIE_NOT_THROWN ? MOTION_TWO_DICE : MOTION_THREE_DICE)
                == FLOW_WAITS) {
            return FLOW_WAITS;
        }
    }
    return flow_done();
}

/*
 * @routine C1:B98A BattleGfxShowSwordSkill
 * WHAT IT DOES: The command SwdTech: its motion, and the skill itself if anybody is a target. When the skill's tiles
 * are still there from the stroke before, the motion is left out.
 */
static Flow show_swordtech(void)
{
    enum { READYING, MOVING, TURNING, ATTACKING };
    enum { NO_SKILL = 0x80 };
    FlowStep *step = FLOW_ENTER_PLAIN();

    if (step->at == READYING) {
        if (BattleGfxMakeFiguresReady() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        if (animation_tiles_kept == 0) {
            BattleGfxClearActorPose();
        }
        step->at = animation_tiles_kept == 0 ? MOVING : TURNING;
    }
    if (step->at == MOVING) {
        if (BattleGfxMotionAndHold(MOTION_SWORDTECH) == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        step->at = TURNING;
    }
    if (step->at == TURNING) {
        if (!BattleGfxAnyTargets()) {
            return flow_done();
        }
        if (BattleGfxReadyActor() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        if (shown_order->number & NO_SKILL) {
            return flow_done();
        }
        step->at = ATTACKING;
    }
    if (play_skill(RECORD_SWORDTECHS + shown_order->number) == FLOW_WAITS) {
        return FLOW_WAITS;
    }
    return flow_done();
}

/*
 * @routine C1:B9C2 BattleGfxShowThrow
 * WHAT IT DOES: The command Throw: some things are shown as a strike with them, the others have an animation of being
 * thrown.
 */
static Flow show_throw(void)
{
    enum { READYING, STRIKING, THROWING };
    struct { u8 motion; } *k;
    FlowStep *step = FLOW_ENTER(k);

    if (step->at == READYING) {
        const ItemLook *look = &item_looks[shown_order->number];

        if (BattleGfxMakeFiguresReady() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        if (look->strikes) {
            /* a strike's detail is the weapon, counted from the empty hand */
            shown_order->detail = shown_order->number + 1;
            shown_order->number = 0;
            step->at = STRIKING;
        } else {
            k->motion = MOTION_THROWS + look->throw_animation;
            step->at = THROWING;
        }
    }
    if ((step->at == STRIKING ? BattleGfxStrike() : BattleGfxMotionAndHold(k->motion)) == FLOW_WAITS) {
        return FLOW_WAITS;
    }
    return flow_done();
}

/*
 * @routine C1:B9E5 BattleGfxShowSketch
 * WHAT IT DOES: The command Sketch: its animation at the enemy that is drawn.
 */
static Flow show_sketch(void)
{
    enum { START, READYING, DRAWING };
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
        step->at = DRAWING;
        /* fall through */
    case DRAWING:
        if (BattleGfxPlayCommandOnTargets(MOTION_SKETCH) == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        BattleGfxMarkActorDone();
    }
    return flow_done();
}

/* How a member comes down: with the weapon in his right hand, or else that in his left, or else with empty hands. */
static u8 jump_animation_of(u8 member)
{
    for (int hand = 0; hand < HANDS; hand++) {
        const BattleItem *held = &hand_items[hand][member];

        if (held->flags & BATTLE_ITEM_WEAPON) {
            return item_looks[held->item].jump_animation;
        }
    }
    return item_looks[NOTHING].jump_animation;
}

/*
 * @routine C1:B9F4 BattleGfxShowJump
 * WHAT IT DOES: The command Jump: a monster's, or a member who comes down with his weapon.
 */
static Flow show_jump(void)
{
    enum { START, READYING, JUMPING };
    struct { u8 motion; } *k;
    FlowStep *step = FLOW_ENTER(k);
    const ActAtTargets *at = &shown_act->at;

    switch (step->at) {
    case START:
        jump_blows_to_come = at->blows_follow;
        step->at = READYING;
        /* fall through */
    case READYING:
        if (BattleGfxReadyActor() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        if (at->by_monster) {
            k->motion = at->hit != 0 ? MOTION_JUMP_HITS : MOTION_JUMP_MISSES;
        } else if (at->aimed == 0) {
            k->motion = MOTION_JUMP_AT_NOBODY;
        } else {
            k->motion = MOTION_JUMPS_WITH_WEAPON + jump_animation_of(at->actor);
        }
        step->at = JUMPING;
        /* fall through */
    case JUMPING:
        if (BattleGfxMotionAndHold(k->motion) == FLOW_WAITS) {
            return FLOW_WAITS;
        }
    }
    return flow_done();
}

/*
 * @routine C1:B7E6 BattleGfxShowCommand34
 * @routine C1:B7EE BattleGfxShowRoulette
 * @routine C1:BC85 BattleGfxCommandUnseen
 * WHAT IT DOES: Shows one act. The commands that are not here have nothing of their own to show: Mimic, Defend and the
 * like. Whoever runs away does not count as out of his place. For the roulette's end its hand is started, and the
 * frames do the rest.
 */
static Flow show_command(void)
{
    enum { SHOWN_ROULETTE_ENDS = 0x21, SHOWN_RUNNING = 0x22, SHOWN_CAUGHT = 0x25, SHOWN_DICE = 0x26 };

    switch (shown_order->what) {
    case COMMAND_FIGHT: return BattleGfxStrike();
    case COMMAND_ITEM: return BattleGfxCommandItem();
    case COMMAND_MAGIC:
    case COMMAND_X_MAGIC:
    case COMMAND_SUMMON: return BattleGfxShowMagic();
    case COMMAND_MORPH: return BattleGfxCommandMorph();
    case COMMAND_REVERT: return BattleGfxCommandRevert();
    case COMMAND_STEAL: return BattleGfxCommandSteal();
    case COMMAND_CAPTURE: return BattleGfxCommandCapture();
    case COMMAND_SWORDTECH: return show_swordtech();
    case COMMAND_THROW: return show_throw();
    case COMMAND_TOOLS: return BattleGfxCommandTools();
    case COMMAND_BLITZ: return show_blitz();
    case COMMAND_RUNIC: return BattleGfxCommandRunic();
    case COMMAND_LORE: return show_lore();
    case COMMAND_SKETCH: return show_sketch();
    case COMMAND_CONTROL: return BattleGfxCommandControl();
    case COMMAND_SLOT: return show_slot();
    case COMMAND_RAGE: return BattleGfxCommandRage();
    case COMMAND_LEAP: return BattleGfxCommandLeap();
    case COMMAND_DANCE: return BattleGfxCommandDance();
    case COMMAND_ROW: return show_row();
    case COMMAND_JUMP: return show_jump();
    case COMMAND_COIN_TOSS: return BattleGfxCommandGpRain();
    case COMMAND_HEALTH: return BattleHisWord() != NOTHING ? BattleGfxShowMagic() : BattleGfxCommandHealth();
    case COMMAND_SHOCK: return BattleWithGoddess() ? BattleGfxShowMagic() : BattleGfxCommandShock();
    case COMMAND_POSSESS: return BattleGfxCommandPossess();
    case COMMAND_MAGITEK: return show_armour();
    case SHOWN_STUMBLE: return BattleGfxCommand20();
    case SHOWN_ROULETTE_ENDS:
        BattleGfxStartRoulette();
        return FLOW_DONE;
    case SHOWN_RUNNING:
        action_not_counted = true;
        return BattleGfxPlayCommandOnActor(MOTION_RUNNING);
    case SHOWN_CHARGE: return BattleGfxCommand23();
    case SHOWN_THROW_FRIEND: return BattleGfxCommand24();
    case SHOWN_CAUGHT: return BattleGfxCommand25();
    case SHOWN_DICE: return show_dice();
    }
    return FLOW_DONE;
}

/*
 * @routine C1:B75D BattleGfxScriptCommand
 * WHAT IT DOES: The order SHOW_ACT: shows a battle command, such as an attack, a spell or an item, and goes on to the
 * next act's record.
 */
Flow BattleGfxScriptCommand(void)
{
    enum { START, SHOWING };
    FlowStep *step = FLOW_ENTER_PLAIN();

    switch (step->at) {
    case START:
        BattleGfxClearAnimationThreads();
        extra_sounds_on = false;
        step->at = SHOWING;
        /* fall through */
    case SHOWING:
        if (show_command() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        BattleGfxNextAction();
    }
    return flow_done();
}
