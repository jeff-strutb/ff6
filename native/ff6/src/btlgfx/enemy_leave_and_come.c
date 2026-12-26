/* enemy_leave_and_come.c: the ways in which enemies leave the battle and others come into it, and the effects that
   enemies show between attacks. */
#include "battle/kefkas_side.h"
#include "btlgfx/btlgfx_acts.h"
#include "btlgfx/btlgfx_enemies.h"
#include "btlgfx/btlgfx_party.h"
#include "video/view.h"

static u8 enemies_leaving;              /* $E9FB: a set of enemies */
static u8 enemies_coming;               /* $E9FC: a set of enemies: those who come, or on whom an effect is shown */

void enemy_motion_clear(void)
{
    enemies_leaving = 0;
    enemies_coming = 0;
}

/*
 * @routine C2:E6E3 BattleGfxLowestBit
 * WHAT IT DOES: The first of a set of enemies, enemy 0 for an empty set.
 */
static u8 first_of(u8 enemies)
{
    for (u8 enemy = 0; enemy < MONSTERS; enemy++) {
        if ((enemies >> enemy & 1) != 0) {
            return enemy;
        }
    }
    return 0;
}

/*
 * @routine C2:E6F4 BattleGfxScriptAnimateLeaving
 * @routine C2:E733 BattleGfxScriptAnimateComing
 * @routine C2:E772 BattleGfxScriptAnimateParty
 * WHAT IT DOES: Writes down who acts on whom in the animation of enemies who leave or come: the first of them on them
 * all, or the first member on the whole party.
 */
static void name_actors(MotionOn on)
{
    u8 enemies = on == MOTION_ON_LEAVING ? enemies_leaving : enemies_coming;

    if (on == MOTION_ON_PARTY) {
        scene_act_set(0, ALL_MEMBERS);
    } else {
        scene_act_set(figure_of_enemy(first_of(enemies)), battlers_from(0, enemies));
    }
}

/*
 * @routine C2:E6B1 BattleGfxRunEnemyScript
 * @routine C2:E7FC BattleGfxScriptClearThreads
 * @routine C2:E801 BattleGfxScriptPlayThreads
 * WHAT IT DOES: Shows one of the motions, an animation from beginning to end. Then those the battle's rules still
 * have are the ones on the screen, and all may be shown, but for a motion that keeps the hidden ones so.
 */
static Flow run_motion(const EnemyMotion *motion)
{
    enum { START, LOADING, PLAYING, OVER };
    FlowStep *step = FLOW_ENTER_PLAIN();

    if (step->at == START) {
        step->at = OVER;
        if (motion->on != MOTION_NONE) {
            BattleGfxSceneReady();
            name_actors((MotionOn)motion->on);
            step->at = LOADING;
        }
    }
    if (step->at == LOADING) {
        if (BattleGfxStartAttackData(motion->attack) == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        step->at = PLAYING;
    }
    if (step->at == PLAYING && BattleGfxScenePlay() == FLOW_WAITS) {
        return FLOW_WAITS;
    }
    if (!motion->keeps_hidden) {
        enemies_not_hidden = 0xFF;
    }
    enemies_in_battle = monsters_left;
    return flow_done();
}

/*
 * @routine C2:E63D BattleGfxRunEnemyEffect
 * WHAT IT DOES: Runs one of the effects an enemy shows between attacks, or only plays a sound.
 */
Flow BattleGfxRunEnemyEffect(const DisplayOrder *order)
{
    enum { START, RUNNING };
    FlowStep *step = FLOW_ENTER_PLAIN();

    switch (step->at) {
    case START:
        if (order->what == ENEMY_EFFECT_SOUND) {
            BattleGfxAskSound(order->detail, order->number);
            return flow_done();
        }
        enemies_coming = order->number;
        step->at = RUNNING;
        // fall through
    case RUNNING:
        if (run_motion(&enemy_effects[order->what]) == FLOW_WAITS) {
            return FLOW_WAITS;
        }
    }
    return flow_done();
}

/*
 * @routine C2:E806 BattleGfxSortLeavingAndComing
 * WHAT IT DOES: Works out who leaves and who comes.
 * HOW: If nobody leaves, only those who are not there yet count as coming; they join the formation at once, but are
 * held back.
 */
static void sort_leaving_and_coming(u8 leaving, u8 coming)
{
    u8 before = enemies_in_battle;

    enemies_leaving = leaving;
    enemies_coming = coming;
    if (leaving == 0) {
        enemies_coming &= (u8)~before;
        enemies_not_hidden = (u8)~enemies_coming;
        enemies_in_battle = before | coming;
        enemies_shown = before | coming;
    }
}

/*
 * @routine C2:E88E BattleGfxFlickerEnemies
 * WHAT IT DOES: Changes one set of enemies into another by flickering between them.
 * HOW: 32 times the old set is shown, then the new one; the old set's times grow shorter and the new one's longer.
 */
static Flow flicker(u8 before)
{
    enum { START, OLD_ONES, NEW_ONES };
    struct { u8 turn; } *k;
    FlowStep *step = FLOW_ENTER(k);

    while (k->turn < FLICKER_TURNS) {
        switch (step->at) {
        case START:
            enemies_not_hidden = 0xFF;
            enemies_in_battle = before;
            step->at = OLD_ONES;
            // fall through
        case OLD_ONES:
            if (BattleGfxWaitFrames(flicker_waits_old[k->turn]) == FLOW_WAITS) {
                return FLOW_WAITS;
            }
            enemies_in_battle = enemies_coming;
            step->at = NEW_ONES;
            // fall through
        case NEW_ONES:
            if (BattleGfxWaitFrames(flicker_waits_new[k->turn]) == FLOW_WAITS) {
                return FLOW_WAITS;
            }
            k->turn++;
            step->at = START;
        }
    }
    enemies_in_battle = monsters_left;
    return flow_done();
}

/*
 * @routine C1:91CE BattleGfxReloadFormation
 * WHAT IT DOES: Reads the formation again, draws its enemies and lets them crumble.
 */
static Flow reload_and_crumble(void)
{
    enum { START, CRUMBLING };
    FlowStep *step = FLOW_ENTER_PLAIN();

    switch (step->at) {
    case START:
        BattleGfxLoadFormation();
        BattleGfxDrawFormation();
        step->at = CRUMBLING;
        // fall through
    case CRUMBLING:
        if (BattleGfxEnemyCrumbles() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        enemies_not_hidden = 0xFF;
        enemies_in_battle = monsters_left;
    }
    return flow_done();
}

/* An Esper comes in at the left edge of the picture and stops at its place. */
static Flow fly_in(void)
{
    enum { START, FLYING };
    enum { SHARE = 10 };                /* of the way that is left, in each frame */
    struct { s16 to; } *k;
    FlowStep *step = FLOW_ENTER(k);
    EnemyFigure *enemy = &enemy_figures[first_of(enemies_coming)];

    if (step->at == START) {
        k->to = enemy->left_x;
        enemy->left_x = (s16)(-view.margin - enemy->width * 8);
        enemies_not_hidden = 0xFF;
        enemies_in_battle = monsters_left;
        step->at = FLYING;
    }
    while (enemy->left_x < k->to) {
        if (BattleGfxWaitFrames(1) == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        enemy->left_x = (s16)(enemy->left_x + (k->to - enemy->left_x + SHARE - 1) / SHARE);
    }
    return flow_done();
}

/* It draws back a little, and then flies past whoever it was fighting and out of the picture at the right. */
static Flow fly_past(void)
{
    enum { START, FLYING };
    enum { DRAWS_BACK = -12, FASTEST = 48, QUARTERS = 4 };      /* speeds in quarters of a dot */
    struct { s16 speed, quarters; } *k;
    FlowStep *step = FLOW_ENTER(k);
    EnemyFigure *enemy = &enemy_figures[first_of(enemies_leaving)];

    if (step->at == START) {
        k->speed = DRAWS_BACK;
        step->at = FLYING;
    }
    while (enemy->left_x < SCREEN_WIDTH + view.margin) {
        if (BattleGfxWaitFrames(1) == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        k->quarters = (s16)(k->quarters + k->speed);
        enemy->left_x = (s16)(enemy->left_x + k->quarters / QUARTERS);
        k->quarters %= QUARTERS;
        k->speed += k->speed < FASTEST;
    }
    enemies_in_battle = monsters_left;
    return flow_done();
}

/*
 * @routine C2:E668 BattleGfxEnemiesLeaveAndCome
 * WHAT IT DOES: Lets enemies leave the battle and others come, in one of 18 ways: flickering between the two,
 * crumbling, or by the motion that belongs to the way: one for leaving if anybody leaves, else one for coming.
 */
Flow BattleGfxEnemiesLeaveAndCome(u8 way, u8 leaving, u8 coming)
{
    enum { START, MOVING };
    struct { u8 before; } *k;
    FlowStep *step = FLOW_ENTER(k);
    Flow moving;

    if (step->at == START) {
        k->before = enemies_in_battle;
        sort_leaving_and_coming(leaving, coming);
        step->at = MOVING;
    }
    if (way == WAY_FLIES_PAST) {
        moving = fly_past();
    } else if (leaving == 0 && enemies_coming != 0 && BattleWithEspers()) {
        moving = fly_in();
    } else if (way == WAY_FLICKER) {
        moving = flicker(k->before);
    } else if (way == WAY_AT_ONCE) {
        moving = reload_and_crumble();
    } else {
        moving = run_motion(leaving != 0 ? &enemies_leave[way] : &enemies_come[way]);
    }
    return moving == FLOW_WAITS ? FLOW_WAITS : flow_done();
}
