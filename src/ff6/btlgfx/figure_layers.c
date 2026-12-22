/* Which figures an animation passes in front of and which it passes behind. */
#include "ff6.h"

/*
 * The attribute byte of a figure, $61BD for a member (32 bytes apart) and $80DC for an
 * enemy (2 bytes apart), has its sprite priority in bits 4 and 5: 3 is over all layers, 2
 * is behind the layer an animation is drawn on. An enemy's has bit 0 set too.
 */
enum {
    MEMBER_OVER = 0x30,
    MEMBER_UNDER = 0x20,
    ENEMY_OVER = 0x31,
    ENEMY_UNDER = 0x21,
    MEMBER_RECORD = 0x20,
    LIST_END = 10 * 4         /* ten figures, four bytes each, at $7A1F */
};

/*
 * @routine C1:C383 BattleGfxFiguresOverFar
 * WHAT IT DOES: Door to BattleGfxFiguresOver for callers in other banks.
 * HOW: Calls it.
 * WAITS: no.
 * Entry: nothing. Exit: $31.
 */
u16 BattleGfxFiguresOverFar(void)
{
    return BattleGfxFiguresOver();
}

/*
 * @routine C1:C387 BattleGfxFiguresOver
 * WHAT IT DOES: Puts every figure over all the layers.
 * HOW: Sprite priority 3 for the four members and the six enemies.
 * WAITS: no.
 * Entry: nothing. Exit: $31.
 */
u16 BattleGfxFiguresOver(void)
{
    u16 enemy;

    wr8(member_priority, MEMBER_OVER);
    wr8(member_1_priority, MEMBER_OVER);
    wr8(member_2_priority, MEMBER_OVER);
    wr8(member_3_priority, MEMBER_OVER);
    for (enemy = 0; enemy != 6 * 2; enemy += 2) {
        wr8(enemy_layer + enemy, ENEMY_OVER);
    }
    return ENEMY_OVER;
}

/*
 * @routine C1:C3A4 BattleGfxFiguresAboveUnderFar
 * WHAT IT DOES: Door to BattleGfxFiguresAboveUnder for callers in other banks.
 * HOW: Calls it.
 * WAITS: no.
 * Entry: a line of the screen. Exit: nothing.
 */
void BattleGfxFiguresAboveUnderFar(u16 line)
{
    BattleGfxFiguresAboveUnder(line);
}

/*
 * @routine C1:C3A8 BattleGfxFiguresAboveUnder
 * WHAT IT DOES: Puts the figures that stand farther back than a line of the screen under
 * the animation's layer.
 * HOW: Those whose feet are above the line get sprite priority 2; the others are left as
 * they are.
 * WAITS: no.
 * Entry: the line. Exit: nothing.
 */
void BattleGfxFiguresAboveUnder(u16 line)
{
    u16 record = 0;
    u16 i;
    u16 feet;

    wr16(display_scratch_1, line);
    for (i = 0; i != 4 * 2; i += 2) {
        feet = rd16(member_feet_y + i);
        if (feet < rd16(display_scratch_1)) {
            wr8(member_priority + record, MEMBER_UNDER);
        }
        record += MEMBER_RECORD;
    }
    for (i = 0; i != 6 * 2; i += 2) {
        feet = rd16(enemy_feet_y + i);
        if (feet < rd16(display_scratch_1)) {
            wr8(enemy_layer + i, ENEMY_UNDER);
        }
    }
}

/*
 * @routine C1:C3EA BattleGfxFiguresFromUnderFar
 * WHAT IT DOES: Door to BattleGfxFiguresFromUnder for callers in other banks.
 * HOW: Calls it.
 * WAITS: no.
 * Entry: the figure. Exit: nothing.
 */
void BattleGfxFiguresFromUnderFar(u16 figure)
{
    BattleGfxFiguresFromUnder(figure);
}

/*
 * @routine C1:C3EE BattleGfxTargetUnderFar
 * WHAT IT DOES: Door to BattleGfxTargetUnder for callers in other banks.
 * HOW: Calls it.
 * WAITS: no.
 * Entry: the high byte of A, always 0. Exit: as BattleGfxTargetUnder.
 */
u16 BattleGfxTargetUnderFar(u16 a)
{
    return BattleGfxTargetUnder(a);
}

/* What the last pass over the list wrote, or the figure itself if it is not in the list. */
static u8 last_attribute(u8 figure)
{
    u16 i;

    for (i = 0; i != LIST_END; i += 4) {
        if (rd8(figures_by_depth + 2 + i) == figure) {
            return rd8(figures_by_depth + 2 + LIST_END - 4) < 4 ? MEMBER_UNDER : ENEMY_UNDER;
        }
    }
    return figure;
}

/*
 * @routine C1:C3F2 BattleGfxTargetUnder
 * WHAT IT DOES: Puts the figure that is struck, and all that stand nearer than it, under
 * the animation's layer.
 * HOW: Finds the figure, which goes to $12, and hands it to BattleGfxFiguresFromUnder.
 * WAITS: no.
 * Entry: the high byte of A, always 0. Exit: the high byte of A 0, the low one the last
 * attribute written; no caller uses the low one.
 */
u16 BattleGfxTargetUnder(u16 a)
{
    u8 figure;

    a = BattleGfxPickTarget(a);
    figure = rd8(display_scratch_2);
    BattleGfxFiguresFromUnder(W(HI(a), figure));
    return W(HI(a), last_attribute(figure & 0x7F));
}

/*
 * @routine C1:C3F7 BattleGfxFiguresFromUnder
 * WHAT IT DOES: Puts a figure, and all that stand nearer than it, under the animation's
 * layer.
 * HOW: The list at $7A1F has the ten figures by the line their feet are on, farthest
 * first: the line, then the figure, members 0 to 3 and enemies 4 to 9. From the wanted
 * figure to the list's end each gets sprite priority 2.
 * WAITS: no.
 * Entry: the figure, bit 7 not looked at. Exit: nothing.
 */
void BattleGfxFiguresFromUnder(u16 a)
{
    u8 wanted = LO(a) & 0x7F;
    u16 i = 0;
    u8 figure;

    while (wanted != rd8(figures_by_depth + 2 + i)) {
        i += 4;
        if (i == LIST_END) {
            return;
        }
    }
    for (; i != LIST_END; i += 4) {
        figure = rd8(figures_by_depth + 2 + i);
        if (figure < 4) {
            wr8(member_priority + W(HI(a), figure * MEMBER_RECORD), MEMBER_UNDER);
        } else {
            wr8(enemy_layer + W(HI(a), ((figure - 4) & 7) * 2), ENEMY_UNDER);
        }
    }
}
