/* figure_layers.c: which figures an animation on a layer passes in front of, and which it passes behind. */
#include "btlgfx/btlgfx_acts.h"
#include "btlgfx/btlgfx_party.h"

static void set_priority(u8 figure, u8 priority)
{
    if (figure_is_enemy(figure)) {
        enemy_figures[enemy_of(figure)].priority = priority;
    } else {
        member_figures[figure].priority = priority;
    }
}

/*
 * @routine C1:C387 BattleGfxFiguresOver
 * @routine C1:C383 BattleGfxFiguresOverFar
 * WHAT IT DOES: Puts every figure over all the layers.
 */
void BattleGfxFiguresOver(void)
{
    for (u8 figure = 0; figure < BATTLERS; figure++) {
        set_priority(figure, PRIORITY_OVER);
    }
}

/*
 * @routine C1:C3A8 BattleGfxFiguresAboveUnder
 * @routine C1:C3A4 BattleGfxFiguresAboveUnderFar
 * WHAT IT DOES: Puts the figures that stand further back than a line of the screen under the animation's layer; the
 * others are left as they are.
 */
void BattleGfxFiguresAboveUnder(s16 line)
{
    for (u8 figure = 0; figure < BATTLERS; figure++) {
        s16 feet = figure_is_enemy(figure) ? enemy_figures[enemy_of(figure)].feet_y : member_figures[figure].feet_y;

        if (feet < line) {
            set_priority(figure, PRIORITY_UNDER);
        }
    }
}

/*
 * @routine C1:C3F7 BattleGfxFiguresFromUnder
 * @routine C1:C3EA BattleGfxFiguresFromUnderFar
 * WHAT IT DOES: Puts a figure, and all that come after it in the order of depth, under the animation's layer.
 */
void BattleGfxFiguresFromUnder(u8 figure)
{
    bool reached = false;

    for (u8 place = 0; place < BATTLERS; place++) {
        reached = reached || figures_by_depth[place].figure == figure;
        if (reached) {
            set_priority(figures_by_depth[place].figure, PRIORITY_UNDER);
        }
    }
}

/*
 * @routine C1:C3F2 BattleGfxTargetUnder
 * @routine C1:C3EE BattleGfxTargetUnderFar
 * WHAT IT DOES: Puts the figure that is struck, and all that come after it, under the animation's layer.
 */
void BattleGfxTargetUnder(void)
{
    BattleGfxFiguresFromUnder(BattleGfxPickTarget());
}
