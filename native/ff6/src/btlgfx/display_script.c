/* display_script.c: what the battle's rules want shown, one order after the other. */
#include "btlgfx/btlgfx_acts.h"
#include "btlgfx/btlgfx_anim_player.h"
#include "btlgfx/btlgfx_effects.h"
#include "btlgfx/btlgfx_enemies.h"
#include "btlgfx/btlgfx_windows.h"
#include "system/state.h"

DisplayOrder *shown_order;
ActRecord *shown_act;
STATE_LINK(shown_order);
STATE_LINK(shown_act);
bool action_not_counted;
u8 number_row;

/*
 * @routine C1:9121 BattleGfxSceneAnimationStart
 * WHAT IT DOES: Prepares for an animation inside a scene: keeps the colours and the enemies' looks, to be put back
 * after it.
 */
void BattleGfxSceneAnimationStart(void)
{
    BattleGfxResetAnimationState();
    loose_effect_behind = false;
    BattleGfxKeepColours();
    BattleGfxKeepEnemyLooks();
    one_striker = false;
    blow_list_on = false;
}

/*
 * @routine C1:9134 BattleGfxSceneAnimationEnd
 * WHAT IT DOES: Cleans up after an animation inside a scene: the enemies' looks are put back and the animation's layers
 * cleared. The colours stay as they are now.
 */
Flow BattleGfxSceneAnimationEnd(void)
{
    enum { START, ENDING };
    FlowStep *step = FLOW_ENTER_PLAIN();

    switch (step->at) {
    case START:
        BattleGfxKeepColours();
        BattleGfxRestoreEnemyLooks();
        step->at = ENDING;
        /* fall through */
    case ENDING:
        if (BattleGfxEndAttackScreen() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        one_striker = false;
        blow_list_on = false;
    }
    return flow_done();
}

/*
 * @routine C1:9144 BattleGfxCommandAct
 * WHAT IT DOES: The order SHOW_COMMAND_BEGINS: somebody begins a battle command. Whoever is out steps back, a jump has
 * its animation, one for a member and another for an enemy, and a member takes the pose of the command.
 */
static Flow show_command_begins(void)
{
    enum { START, STEPPING_BACK, OPENING, JUMPING, POSING };
    FlowStep *step = FLOW_ENTER_PLAIN();
    u8 actor = shown_act->at.actor;

    switch (step->at) {
    case START:
        if (BattleGfxBeginAttack() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        step->at = STEPPING_BACK;
        /* fall through */
    case STEPPING_BACK:
        if (BattleGfxStepBack() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        if (shown_order->what != COMMAND_JUMP) {
            step->at = POSING;
            break;
        }
        step->at = OPENING;
        /* fall through */
    case OPENING:
        if (BattleGfxOpenAnimation(figure_is_enemy(actor) ? RECORD_ENEMY_JUMPS : RECORD_MEMBER_JUMPS) == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        step->at = JUMPING;
        /* fall through */
    case JUMPING:
        if (BattleGfxPlayAttack() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        step->at = POSING;
    }
    if (!figure_is_enemy(actor) && shown_order->what < COMMAND_POSES) {
        member_figures[actor].act_pose = command_poses[shown_order->what];
    }
    return flow_done();
}

/* Whether any number is still on the screen. */
static bool numbers_shown(void)
{
    for (int figure = 0; figure < BATTLERS; figure++) {
        if (shown_numbers[figure].shown) {
            return true;
        }
    }
    for (int i = 0; i < SINGLE_NUMBERS; i++) {
        if (single_numbers[i].shown) {
            return true;
        }
    }
    return false;
}

/*
 * @routine C1:9606 BattleGfxCommandNumbers
 * WHAT IT DOES: The order SHOW_ALL_NUMBERS: shows the numbers of damage and healing and stays until they have gone. The
 * points in the windows change as they come up.
 */
static Flow show_all_numbers(void)
{
    enum { START, SHOWN };
    FlowStep *step = FLOW_ENTER_PLAIN();

    switch (step->at) {
    case START:
        if (BattleGfxShowNumbers() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        BattlePanelPoints(&shown_order->points);
        step->at = SHOWN;
        /* fall through */
    case SHOWN:
        do {
            if (BattleGfxFrameStep() == FLOW_WAITS) {
                return FLOW_WAITS;
            }
        } while (numbers_shown());
    }
    return flow_done();
}

/*
 * @routine C1:9566 BattleGfxDoDisplayCommand
 * @routine C1:91C9 BattleGfxCommandEnemyEffect
 * @routine C1:93DF BattleGfxCommandEmpty
 * @routine C1:968D BattleGfxCommandSkipAction
 * @routine C1:9691 BattleGfxCommandNone
 * WHAT IT DOES: Carries out one order.
 */
static Flow show_order(void)
{
    switch (shown_order->kind) {
    case SHOW_NAME: return BattleGfxCommandName();
    case SHOW_MESSAGE: return BattleGfxCommandMessage();
    case SHOW_ALL_NUMBERS: return show_all_numbers();
    case SHOW_ACT: return BattleGfxScriptCommand();
    case SHOW_SKIP_ACT:
        BattleGfxNextAction();
        return FLOW_DONE;
    case SHOW_THROWN_BACK: return BattleGfxPlaySpell();
    case SHOW_DIALOGUE: return BattleGfxCommandDialogue();
    case SHOW_NUMBER: return BattleGfxShowSingleNumber();
    case SHOW_COMMAND_BEGINS: return show_command_begins();
    case SHOW_STEP_BACK: return BattleGfxStepBack();
    case SHOW_POSE_ENDS:
        BattleGfxScriptClearActorPose();
        return FLOW_DONE;
    case SHOW_SCENE: return BattleGfxPlayScene(shown_order->what, shown_order->number);
    case SHOW_TEXT: return BattleGfxCommandEnemyText();
    case SHOW_MONSTERS_ATTACK: return BattleGfxCommandEnemyAttackName();
    case SHOW_NEW_FORMATION: return BattleGfxCommandNewFormation(shown_order);
    case SHOW_COMING_GOING: return BattleGfxCommandEnemiesComeAndGo(shown_order);
    case SHOW_MONSTER_EFFECT: return BattleGfxRunEnemyEffect(shown_order);
    case SHOW_STROKES: return BattleGfxScriptBlowList();
    case SHOW_FALL: return BattleGfxCommandFall(shown_order);
    case SHOW_NOTHING:
    case SHOW_END:
        break;
    }
    return FLOW_DONE;
}

static void start_orders(void)
{
    BattleGfxKeepColours();
    shown_order = display_orders;
    shown_act = act_records;
    animation_tiles_kept = 0;
    action_not_counted = false;
    battle_main_layers = SHOW_1 | SHOW_2 | SHOW_3 | SHOW_SPRITES;
    number_row = 0;
    one_striker = false;
    blow_list_on = false;
}

/*
 * @routine C1:950F BattleGfxRunDisplayScript
 * WHAT IT DOES: Shows everything the orders ask for, from the first to the end. After the last it lets four full frames
 * pass, except while the battle is being set up.
 * HOW: The points in the windows change with the orders, those of who is struck only when his number comes up.
 */
Flow BattleGfxRunDisplayScript(void)
{
    enum { START, NEXT, SHOWING, AFTER };
    enum { FRAMES_AFTER = 4 };
    struct { u8 frames; } *k;
    FlowStep *step = FLOW_ENTER(k);

    for (;;) {
        switch (step->at) {
        case START:
            start_orders();
            step->at = NEXT;
            /* fall through */
        case NEXT:
            for (int member = 0; member < MEMBERS; member++) {
                member_figures[member].blocker = 0;
            }
            if (shown_order->kind != SHOW_NUMBER && shown_order->kind != SHOW_ALL_NUMBERS) {
                BattlePanelPoints(&shown_order->points);
            }
            if (shown_order->kind == SHOW_END) {
                if (battle_opening) {
                    return flow_done();
                }
                step->at = AFTER;
                break;
            }
            step->at = SHOWING;
            /* fall through */
        case SHOWING:
            if (show_order() == FLOW_WAITS) {
                return FLOW_WAITS;
            }
            shown_order = &display_orders[(shown_order - display_orders + 1) % DISPLAY_ORDERS];
            step->at = NEXT;
            break;
        case AFTER:
            if (BattleGfxFrameStepFull() == FLOW_WAITS) {
                return FLOW_WAITS;
            }
            if (++k->frames == FRAMES_AFTER) {
                return flow_done();
            }
        }
    }
}

/*
 * @routine C1:956B BattleGfxNextAction
 * WHAT IT DOES: Goes on to the next act's record.
 */
void BattleGfxNextAction(void)
{
    shown_act = &act_records[(shown_act - act_records + 1) % ACT_RECORDS];
}
