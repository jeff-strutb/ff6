/* enemy_sprite_lists.c: the parts of 32 dots that an enemy's picture is drawn with. */
#include <string.h>
#include "btlgfx/btlgfx_enemies.h"
#include "btlgfx/btlgfx_party.h"

enum { PART_DOTS = 32, PART_TILES = 4, PARTS_IN_ROW = 4 };

EnemyParts enemy_parts[MONSTERS];

/*
 * @routine C1:3E6F BattleGfxBuildEnemySprites
 * WHAT IT DOES: Lists the parts of all six enemies, by the formation's layout.
 * HOW: The layout says which of the sixteen blocks of the room belong to an enemy; a part's place counts from the
 * upper left tile of his room.
 */
void BattleGfxBuildEnemySprites(void)
{
    for (u8 enemy = 0; enemy < MONSTERS; enemy++) {
        const EnemyRoom *room = &enemy_rooms[formation_layout][enemy];
        EnemyParts *parts = &enemy_parts[enemy];

        memset(parts, 0, sizeof *parts);
        for (u8 block = 0; block < ENEMY_PARTS; block++) {
            u8 across = block % PARTS_IN_ROW;
            u8 down = block / PARTS_IN_ROW;

            if ((room->blocks >> block & 1) != 0) {
                parts->parts[parts->count++] = (EnemyPart){
                    .x = (s16)(across * PART_DOTS - room->column * 8),
                    .y = (s16)(down * PART_DOTS - room->row * 8),
                    .tile = (u16)(SPRITE_TILES_ENEMIES + (down * ENEMY_WORK_SIDE + across) * PART_TILES),
                };
            }
        }
    }
}

/* Mirrored, a part lies as far from the picture's other edge as it does from this one. */
void enemy_part_place(u8 enemy, u8 part, bool mirrored, bool upside_down, s16 *x, s16 *y)
{
    const EnemyPart *at = &enemy_parts[enemy].parts[part];
    const EnemyFigure *figure = &enemy_figures[enemy];

    *x = mirrored ? (s16)(figure->width * 8 - PART_DOTS - at->x) : at->x;
    *y = upside_down ? (s16)(figure->height * 8 - PART_DOTS - at->y) : at->y;
}
