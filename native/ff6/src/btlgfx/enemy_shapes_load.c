/* enemy_shapes_load.c: putting the enemies' pictures and colours together when a battle opens or its enemies change. */
#include <string.h>
#include "btlgfx/btlgfx_anim_screen.h"
#include "btlgfx/btlgfx_enemies.h"
#include "btlgfx/btlgfx_party.h"

enum { ENEMY_PALETTES = 3 };            /* so many different ones are loaded */

Tile enemy_work[ENEMY_WORK_TILES];
u16 enemy_colour_sets[MONSTERS];

/*
 * @routine C1:2014 BattleGfxClearPictureBuffer
 * WHAT IT DOES: Empties the room where enemies' pictures are put together.
 */
void enemy_work_clear(void)
{
    memset(enemy_work, 0, sizeof enemy_work);
}

/*
 * @routine C1:2299 BattleGfxBuildPicture
 * @routine C1:21FD BattleGfxNextShapeBit
 * @routine C1:2227 BattleGfxCopyTile
 * WHAT IT DOES: Puts a picture together tile by tile.
 * HOW: Where the shape has a bit the next tile of the picture is copied, elsewhere the room stays as it is. What lies
 * beyond the width is cut off.
 */
void enemy_picture_build(const EnemyPicture *picture, u16 first, u8 width, u8 height)
{
    const Tile *tile = &enemy_picture_tiles[picture->first_tile];

    for (u8 row = 0; row < height; row++) {
        for (u8 column = 0; column < ENEMY_WORK_SIDE; column++) {
            unsigned place = first + row * ENEMY_WORK_SIDE + column;

            if ((picture->rows[row] >> column & 1) != 0) {
                if (column < width && place < ENEMY_WORK_TILES) {
                    enemy_work[place] = *tile;
                }
                tile++;
            }
        }
    }
}

/* How many tiles a small picture is moved in from the edge of the larger one it stands for. */
static u8 middle_step(u8 size)
{
    return size > 3 ? (u8)((size - 3) / 2) : 0;
}

/*
 * @routine C1:204E BattleGfxFindPicture
 * @routine C1:2023 BattleGfxCentrePicture
 * @routine C1:2113 BattleGfxReadEnemyShape
 * WHAT IT DOES: Puts the picture of an enemy of the formation where the layout has his room, and notes his size, his
 * colours and how far his feet are from his lower edge.
 * HOW: One who was changed gets the imp's picture in the colours of his own, moved towards the middle and the foot of
 * his old one by its size, which he keeps. The monster that is drawn from a background has its size here.
 */
void enemy_picture_load(u8 enemy)
{
    enum { DRAWN_WIDTH = 16, DRAWN_HEIGHT = 14 };
    EnemyFigure *figure = &enemy_figures[enemy];
    u16 monster = battlers[figure_of_enemy(enemy)].monster_number;
    const EnemyRoom *room = &enemy_rooms[formation_layout][enemy];
    const EnemyPicture *picture = &enemy_pictures[picture_of_monster(monster)];
    u16 first = (u16)(room->row * ENEMY_WORK_SIDE + room->column);
    u8 width, height;

    enemy_colour_sets[enemy] = picture->colours;
    if (figure->changed) {
        picture = &enemy_pictures[PICTURE_IMP];
        first = (u16)(first + middle_step(figure->height) * ENEMY_WORK_SIDE + middle_step(figure->width));
    }
    width = picture->width < room->width ? picture->width : room->width;
    height = picture->height < room->height ? picture->height : room->height;
    if (!figure->changed) {
        figure->width = width;
        figure->height = height;
        if (monster == MONSTER_FROM_BACKGROUND) {
            figure->width = DRAWN_WIDTH;
            figure->height = DRAWN_HEIGHT;
        }
        figure->foot_offset = monster_foot_offsets[monster];
    }
    enemy_picture_build(picture, first, width, height);
}

/*
 * @routine C1:22D1 BattleGfxLoadEnemyPalettes
 * WHAT IT DOES: Loads the enemies' colours, each different set once, and tells every enemy which palette is his own.
 * HOW: Only the first three different sets are loaded; an enemy with a fourth one gets the first palette. All of them
 * are over the layers again.
 */
void BattleGfxLoadEnemyPalettes(void)
{
    u16 used[MONSTERS];
    u8 count = 0;

    for (u8 n = 0; n < MONSTERS; n++) {
        used[n] = NO_COLOURS;
    }
    for (u8 enemy = 0; enemy < MONSTERS; enemy++) {
        u8 n = 0;

        while (n < count && used[n] != enemy_colour_sets[enemy]) {
            n++;
        }
        if (n == count && enemy_colour_sets[enemy] != NO_COLOURS) {
            used[count++] = enemy_colour_sets[enemy];
        }
    }
    for (u8 enemy = 0; enemy < MONSTERS; enemy++) {
        u8 palette = 0;

        for (u8 n = 0; n < ENEMY_PALETTES; n++) {
            if (used[n] == enemy_colour_sets[enemy]) {
                palette = n;
                break;
            }
        }
        enemy_figures[enemy].palette = palette;
        enemy_figures[enemy].priority = PRIORITY_OVER;
    }
    for (u8 n = 0; n < ENEMY_PALETTES && n < count; n++) {
        memcpy(&battle_colours[COLOURS_ENEMIES + n * 16], &enemy_palette_colours[used[n]], 16 * sizeof(u16));
    }
}
