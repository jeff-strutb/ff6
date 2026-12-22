/* saved_looks.c: copies of the battle's colours and of the enemies' looks, kept while an effect changes them; the
   order in which the battlers are drawn; and the state of this part as a battle begins. */
#include <string.h>
#include "btlgfx/btlgfx_enemies.h"

EnemyFigure enemy_figures[MONSTERS];
u8 enemies_in_battle;
u8 enemies_shown;
u8 enemies_not_hidden;
u8 enemies_not_vanished;
u8 enemies_drawn;
u8 enemies_reflected;
u8 enemies_seen;
u8 enemies_targeted;
bool draw_marked_enemies;
DepthPlace figures_by_depth[BATTLERS];
bool depth_order_ready;
ScreenShake screen_shake;
s16 shake_across, shake_down;
u8 battle_brightness;

static struct {
    u8 palette, priority;
} enemy_looks_kept[MONSTERS];           /* $810B */

/*
 * @routine C1:94E2 BattleGfxKeepColours
 * WHAT IT DOES: Keeps a copy of all 256 colours.
 */
void BattleGfxKeepColours(void)
{
    memcpy(battle_colours_kept, battle_colours, sizeof battle_colours);
}

/*
 * @routine C1:94F1 BattleGfxKeepEnemyLooks
 * WHAT IT DOES: Keeps a copy of the palette and priority of the six enemies.
 */
void BattleGfxKeepEnemyLooks(void)
{
    for (u8 enemy = 0; enemy < MONSTERS; enemy++) {
        enemy_looks_kept[enemy].palette = enemy_figures[enemy].palette;
        enemy_looks_kept[enemy].priority = enemy_figures[enemy].priority;
    }
}

/*
 * @routine C1:9500 BattleGfxRestoreEnemyLooks
 * WHAT IT DOES: Puts the enemies' palettes and priorities back from the copy.
 */
void BattleGfxRestoreEnemyLooks(void)
{
    for (u8 enemy = 0; enemy < MONSTERS; enemy++) {
        enemy_figures[enemy].palette = enemy_looks_kept[enemy].palette;
        enemy_figures[enemy].priority = enemy_looks_kept[enemy].priority;
    }
}

/*
 * @routine C1:9579 BattleGfxOrderByDepth
 * WHAT IT DOES: Puts the ten battlers in the order in which they are drawn, those furthest down the screen first, so
 * that they stand before the others.
 * HOW: Two on the same line stay in the order of their numbers. The drawing clears depth_order_ready when it has
 * taken the list; until then no new one is made.
 */
void BattleGfxOrderByDepth(void)
{
    if (depth_order_ready) {
        return;
    }
    for (u8 figure = 0; figure < BATTLERS; figure++) {
        s16 line = figure_is_enemy(figure) ? enemy_figures[enemy_of(figure)].depth_line : member_figures[figure].feet_y;
        u8 place = figure;

        while (place > 0 && figures_by_depth[place - 1].line < line) {
            figures_by_depth[place] = figures_by_depth[place - 1];
            place--;
        }
        figures_by_depth[place] = (DepthPlace){ .line = line, .figure = figure };
    }
    depth_order_ready = true;
}

/* All of this part's state as at a battle's start. Every enemy may be drawn; none is there yet. */
void BattleGfxEnemiesClear(void)
{
    memset(enemy_figures, 0, sizeof enemy_figures);
    memset(enemy_looks_kept, 0, sizeof enemy_looks_kept);
    memset(enemy_parts, 0, sizeof enemy_parts);
    for (u8 enemy = 0; enemy < MONSTERS; enemy++) {
        enemy_colour_sets[enemy] = NO_COLOURS;
    }
    enemies_in_battle = 0;
    enemies_shown = 0;
    enemies_not_hidden = 0xFF;
    enemies_not_vanished = 0xFF;
    enemies_drawn = 0xFF;
    enemies_reflected = 0;
    enemies_seen = 0;
    enemies_targeted = 0;
    draw_marked_enemies = true;

    for (u8 place = 0; place < BATTLERS; place++) {
        figures_by_depth[place] = (DepthPlace){ .line = 0, .figure = place };
    }
    depth_order_ready = false;
    screen_shake = SHAKE_NOT;
    shake_across = 0;
    shake_down = 0;
    battle_brightness = 0;
    shown_picture_width = 0;

    enemy_work_clear();
    BattleGfxClearLayerMap();
    next_background_above = false;
    memset(background_colours_now, 0, sizeof background_colours_now);
    picture_opening = (PictureOpening){ .on = false };
    enemy_crumble_clear();
    enemy_motion_clear();
}
