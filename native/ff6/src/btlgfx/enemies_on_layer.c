/* enemies_on_layer.c: the enemies drawn as part of layer 1, for effects that work on layers. */
#include <string.h>
#include "btlgfx/btlgfx_anim_screen.h"
#include "btlgfx/btlgfx_enemies.h"
#include "btlgfx/btlgfx_party.h"

Cell enemy_layer_cells[ENEMY_LAYER_ROWS][ENEMY_LAYER_COLUMNS];

/*
 * @routine C1:1E3C BattleGfxFlaggedEnemies
 * WHAT IT DOES: The set of the enemies that the formation marks.
 */
static u8 marked_enemies(void)
{
    u8 marked = 0;

    for (u8 enemy = 0; enemy < MONSTERS; enemy++) {
        if (enemy_figures[enemy].marked) {
            marked |= (u8)(1 << enemy);
        }
    }
    return marked;
}

/* Which palette each enemy of the set has on the layer. The first two different ones among theirs are copied into the
   layer's own two, where an effect can change them; whoever has a third shows the sprites' palette itself. */
static void copy_enemy_palettes(u8 enemies, u8 palettes[MONSTERS])
{
    enum { FIRST = COLOURS_LAYER / 16, END = COLOURS_GROUND / 16, PALETTES = 8, NOT_YET = 0 };
    u8 of_layer[PALETTES] = { NOT_YET };
    u8 next = FIRST;

    for (u8 enemy = 0; enemy < MONSTERS; enemy++) {
        u8 own = enemy_figures[enemy].palette % PALETTES;

        if ((enemies >> enemy & 1) == 0) {
            continue;
        }
        if (of_layer[own] == NOT_YET && next < END) {
            memcpy(&battle_colours[next * 16], &battle_colours[COLOURS_SPRITES + own * 16], 16 * sizeof(u16));
            of_layer[own] = next++;
        } else if (of_layer[own] == NOT_YET) {
            of_layer[own] = (u8)(COLOURS_SPRITES / 16 + own);
        }
        palettes[enemy] = of_layer[own];
    }
}

/* The tile of an enemy's picture, by its row and by the column in which it is shown. */
static u16 enemy_tile(u8 enemy, u8 row, u8 column, bool mirrored)
{
    const EnemyRoom *room = &enemy_rooms[formation_layout][enemy];
    u8 from = mirrored ? (u8)(enemy_figures[enemy].width - 1 - column) : column;

    return (u16)(TILES_SPRITES + SPRITE_TILES_ENEMIES + (room->row + row) * ENEMY_WORK_SIDE + room->column + from);
}

static bool is_mirrored(u8 enemy)
{
    return enemy_figures[enemy].faces_left != enemy_figures[enemy].mirror_now;
}

/*
 * @routine C1:1F77 BattleGfxDrawEnemyOnLayer
 * @routine C1:1F2A BattleGfxFitEnemyToLayer
 * WHAT IT DOES: Draws one enemy into the layer's cells; what would stick out on any side is cut off.
 * HOW: One who is turned round is drawn from the right end of each row back, every tile mirrored.
 */
static void draw_enemy(u8 enemy, u8 palette)
{
    const EnemyFigure *figure = &enemy_figures[enemy];
    bool mirrored = is_mirrored(enemy);
    int left = figure->left_x >> 3;
    int top = figure->top_y >> 3;

    for (u8 row = 0; row < figure->height; row++) {
        for (u8 column = 0; column < figure->width; column++) {
            if (top + row < 0 || top + row >= ENEMY_LAYER_ROWS || left + column < 0
                || left + column >= ENEMY_LAYER_COLUMNS) {
                continue;
            }
            enemy_layer_cells[top + row][left + column] = (Cell){
                .tile = enemy_tile(enemy, row, column, mirrored),
                .palette = palette,
                .priority = 1,
                .hflip = mirrored,
            };
        }
    }
}

/* In a row of the wide picture's layer: what was cut off at the screen's right edge of whoever is drawn there. With the
   party between them large enemies stand partly beside the screen. The last column that there is shows who it is. */
void enemies_cut_on_layer(Cell *cells, int row)
{
    const Cell last = cells[ENEMY_LAYER_COLUMNS - 1];

    for (u8 enemy = 0; enemy < MONSTERS; enemy++) {
        const EnemyFigure *figure = &enemy_figures[enemy];
        int left = figure->left_x >> 3, down = row - (figure->top_y >> 3);
        int cut_at = ENEMY_LAYER_COLUMNS - left;
        bool mirrored = is_mirrored(enemy);

        if (cut_at < 1 || cut_at >= figure->width || down < 0 || down >= figure->height
            || last.tile != enemy_tile(enemy, (u8)down, (u8)(cut_at - 1), mirrored)) {
            continue;
        }
        for (int column = cut_at; column < figure->width && left + column < 2 * ENEMY_LAYER_COLUMNS; column++) {
            cells[left + column] = last;
            cells[left + column].tile = enemy_tile(enemy, (u8)down, (u8)column, mirrored);
        }
        return;
    }
}

/*
 * @routine C1:1E89 BattleGfxDrawMaskOnLayer
 * @routine C1:1E7B BattleGfxDrawShownOnLayer
 * WHAT IT DOES: Draws those of a set of enemies into the layer's cells who are there and shown: their colours first,
 * then their tiles.
 */
static void draw_shown(u8 enemies)
{
    u8 palettes[MONSTERS] = { 0 };

    enemies &= enemies_in_battle & enemies_shown & enemies_not_vanished;
    copy_enemy_palettes(enemies, palettes);
    for (u8 enemy = 0; enemy < MONSTERS; enemy++) {
        if ((enemies >> enemy & 1) != 0) {
            draw_enemy(enemy, palettes[enemy]);
        }
    }
}

/*
 * @routine C1:1E63 BattleGfxDrawEnemiesOnLayer
 * @routine C1:1E5F BattleGfxDrawEnemiesOnLayerFar
 * WHAT IT DOES: Draws chosen enemies into the emptied cells of the layer and puts its scroll back. They are not on the
 * screen before the cells are sent.
 */
void BattleGfxDrawEnemiesOnLayer(u8 enemies)
{
    BattleGfxFillScrollDown();
    BattleGfxClearLayerMap();
    draw_shown(enemies);
}

/*
 * @routine C1:1E6D BattleGfxDrawFlaggedOnLayer
 * WHAT IT DOES: The same with the enemies that the formation marks, but for those who are held back while others come.
 */
void BattleGfxDrawFlaggedOnLayer(void)
{
    BattleGfxFillScrollDown();
    BattleGfxClearLayerMap();
    draw_shown(marked_enemies() & enemies_not_hidden);
}

/*
 * @routine C1:1F1A BattleGfxSendEnemyLayer
 * @routine C1:1F16 BattleGfxSendEnemyLayerFar
 * WHAT IT DOES: Sends the layer's cells to the screen.
 */
Flow BattleGfxSendEnemyLayer(void)
{
    return BattleGfxSendCells(&battle_map_1, 0, PICTURE_ROWS, ENEMY_LAYER_COLUMNS, ENEMY_LAYER_ROWS,
                              &enemy_layer_cells[0][0]);
}

/*
 * @routine C1:1E59 BattleGfxClearEnemyLayer
 * @routine C1:1E55 BattleGfxClearEnemyLayerFar
 * WHAT IT DOES: Empties the layer, on the screen too.
 */
Flow BattleGfxClearEnemyLayer(void)
{
    enum { START, SENDING };
    FlowStep *step = FLOW_ENTER_PLAIN();

    switch (step->at) {
    case START:
        BattleGfxClearLayerMap();
        step->at = SENDING;
        // fall through
    case SENDING:
        if (BattleGfxSendEnemyLayer() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
    }
    return flow_done();
}

/*
 * @routine C1:1FEA BattleGfxClearLayerMap
 * @routine C1:1FF1 BattleGfxFillLayerMap
 * WHAT IT DOES: Empties the layer's cells.
 */
void BattleGfxClearLayerMap(void)
{
    for (u8 row = 0; row < ENEMY_LAYER_ROWS; row++) {
        for (u8 column = 0; column < ENEMY_LAYER_COLUMNS; column++) {
            enemy_layer_cells[row][column] = (Cell){ .tile = TILE_EMPTY };
        }
    }
}
