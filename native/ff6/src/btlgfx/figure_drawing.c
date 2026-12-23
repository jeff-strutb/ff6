/* figure_drawing.c: everybody in the battle for one frame, from the front to the back. */
#include "btlgfx/btlgfx_acts.h"
#include "btlgfx/btlgfx_effects.h"
#include "btlgfx/btlgfx_enemies.h"
#include "btlgfx/btlgfx_party.h"

/* Three effect slots that belong to nobody. */
enum { LOOSE_SLOT_1 = 82, LOOSE_SLOT_2 = 83, LOOSE_SLOT_3 = 84 };

static u8 draw_order[BATTLERS];         /* $7A47: figures, the first in front */
static u8 image_turn;                   /* $7B68: the member whose second picture may be drawn in this frame */

/* The enemies the formation marks as part of a layer. */
static u8 marked_enemies(void)
{
    u8 marked = 0;

    for (u8 enemy = 0; enemy < MONSTERS; enemy++) {
        marked |= (u8)(enemy_figures[enemy].marked << enemy);
    }
    return marked;
}

/*
 * @routine C1:27BF BattleGfxDrawEnemy
 * WHAT IT DOES: Draws one enemy with what belongs to him: effects before him, his damage number, his picture and its
 * reflection, effects behind him.
 */
static void BattleGfxDrawEnemy(u8 enemy, u8 to_draw)
{
    u8 figure = figure_of_enemy(enemy);
    u8 bit = (u8)(1u << enemy);

    BattleGfxDrawPiecesBefore(figure, effect_records_enemy);
    BattleGfxDrawNumber(figure);
    if ((to_draw & enemies_not_vanished & enemies_not_hidden & bit) != 0) {
        BattleGfxPutEnemySprites(enemy, false);
        if ((enemies_reflected & bit) != 0) {
            BattleGfxPutEnemySprites(enemy, true);
        }
    }
    BattleGfxDrawPiecesBehind(figure, effect_records_enemy);
}

/* A member between his effects. */
static void draw_member_in_turn(u8 member)
{
    BattleGfxDrawPiecesBefore(member, effect_records_member);
    BattleGfxDrawMember(member);
    if (member == image_turn) {
        BattleGfxDrawImage(member);
    }
    BattleGfxDrawPiecesBehind(member, effect_records_member);
}

/*
 * @routine C1:2894 BattleGfxDrawInOrder
 * WHAT IT DOES: Puts everybody among the frame's sprites from the front to the back, with the loose effects before
 * them all.
 * HOW: The first of the loose ones can be asked to lie behind them all. An enemy is looked at if he is there or an
 * attack is aimed at him. The members take turns with the second picture of the Image status, one in each frame.
 */
static void BattleGfxDrawInOrder(u8 to_draw)
{
    if (depth_order_ready) {
        depth_order_ready = false;
        for (u8 place = 0; place < BATTLERS; place++) {
            draw_order[place] = figures_by_depth[place].figure;
        }
    }
    summon_draw_ball();
    BattleGfxPlaceParty();
    if (!loose_effect_behind) {
        BattleGfxDrawGroupBefore(LOOSE_SLOT_1, 1);
    }
    BattleGfxDrawGroupBefore(LOOSE_SLOT_2, 1);
    BattleGfxDrawGroupBefore(LOOSE_SLOT_3, 1);
    for (u8 place = 0; place < BATTLERS; place++) {
        u8 figure = draw_order[place];

        if (!figure_is_enemy(figure)) {
            if (figure < MEMBERS) {
                draw_member_in_turn(figure);
            }
        } else if (((enemies_targeted | (enemies_in_battle & enemies_shown)) & 1u << enemy_of(figure)) != 0) {
            BattleGfxDrawEnemy(enemy_of(figure), to_draw);
        }
    }
    if (loose_effect_behind) {
        BattleGfxDrawGroupBefore(LOOSE_SLOT_1, 1);
    }
    image_turn = (image_turn + 1) % MEMBERS;
}

/*
 * @routine C1:2769 BattleGfxDrawFigures
 * @routine C1:27B9 BattleGfxDrawFiguresAll
 * @routine C1:27BC BattleGfxDrawFiguresUnmarked
 * @routine C1:2866 BattleGfxDrawFiguresButMarked
 * @routine C1:2877 BattleGfxCollectMarkedEnemies
 * WHAT IT DOES: Draws everybody in the battle for this frame, without the marked enemies while a layer shows them.
 * Damage numbers over figures that are gone are taken away first.
 */
void BattleGfxDrawFigures(void)
{
    u8 to_draw = enemies_in_battle & enemies_shown & enemies_drawn;
    BattlerSet there = battlers_from(members_in_battle & members_shown, to_draw);

    for (u8 i = 0; i < SINGLE_NUMBERS; i++) {
        if (single_numbers[i].shown && (there & battler_bit(single_numbers[i].over)) == 0) {
            single_numbers[i].shown = false;
        }
    }
    if (!draw_marked_enemies) {
        to_draw &= (u8)~marked_enemies();
    }
    BattleGfxDrawInOrder(to_draw);
}

void figure_drawing_start(void)
{
    for (u8 place = 0; place < BATTLERS; place++) {
        draw_order[place] = place;
    }
    image_turn = 0;
}
