/* attack_sides.c: who stands on which side in a battle, and the lists the target hand moves through. */
#include "btlgfx/btlgfx_acts.h"
#include "btlgfx/btlgfx_targets.h"
#include <string.h>

u8 target_columns[TARGET_COLUMNS][COLUMN_PLACES];
u8 enemies_in_order[ENEMY_ORDERS][MONSTERS];

enum { TILE_DOTS = 8, MEMBER_WIDTH = 32 };

static s16 width_of(const EnemyFigure *enemy)
{
    return enemy->width * TILE_DOTS;
}

static s16 height_of(const EnemyFigure *enemy)
{
    return enemy->height * TILE_DOTS;
}

/* An enemy looks the other way than he was drawn to. */
static void turn_around(EnemyFigure *enemy)
{
    enemy->faces_left = enemy->faces_left == enemy->mirror_now;
}

/*
 * @routine C1:1442 BattleGfxClearSideLists
 * WHAT IT DOES: Empties the lists of who stands where, before a battle's figures are arranged. The enemies look the way
 * they were drawn again, and the hand is at their left edge.
 */
static void clear_sides(void)
{
    memset(target_columns, NOBODY, sizeof target_columns);
    for (int i = 0; i < MONSTERS; i++) {
        enemy_figures[i].hand_offset = 0;
        enemy_figures[i].faces_left = false;
        enemy_figures[i].upside_down = false;
    }
}

/* Puts so many figures into a column, by their numbers from `first` on. */
static void fill_column(u8 column, u8 first, u8 count)
{
    for (u8 i = 0; i < count; i++) {
        target_columns[column][i] = first + i;
    }
}

/*
 * @routine C1:1481 BattleGfxArrangeFrontAttack
 * @routine C1:145A BattleGfxListEnemiesLeft
 * @routine C1:1474 BattleGfxListPartyTogether
 * WHAT IT DOES: An ordinary battle: enemies left, party right. The hand stands at an enemy's right edge.
 */
static void arrange_front_attack(void)
{
    fill_column(COLUMN_ENEMIES, 0, MONSTERS);
    fill_column(COLUMN_PARTY, 0, MEMBERS);
    for (int i = 0; i < MONSTERS; i++) {
        enemy_figures[i].hand_offset = width_of(&enemy_figures[i]);
    }
}

/*
 * @routine C1:149A BattleGfxArrangeBackAttack
 * @routine C1:1467 BattleGfxListEnemiesRight
 * WHAT IT DOES: The party is taken from behind: it stands left and the enemies right, their formation mirrored. The
 * hand stands at the members' right edges.
 */
static void arrange_back_attack(void)
{
    fill_column(COLUMN_ENEMIES_RIGHT, 0, MONSTERS);
    fill_column(COLUMN_PARTY, 0, MEMBERS);
    for (int member = 0; member < MEMBERS; member++) {
        member_figures[member].hand_offset = MEMBER_WIDTH;
    }
    for (int i = 0; i < MONSTERS; i++) {
        EnemyFigure *enemy = &enemy_figures[i];

        enemy->left_x = SCREEN_WIDTH - enemy->left_x - width_of(enemy);
        turn_around(enemy);
    }
}

/*
 * @routine C1:14D7 BattleGfxArrangePincerAttack
 * WHAT IT DOES: The party is in the middle, with enemies on both sides. An enemy who reaches to the middle goes over to
 * the right side, mirrored and nearer to the edge.
 */
static void arrange_pincer_attack(void)
{
    enum { MIDDLE = 104, OUTWARD = 64 };
    u8 left = 0, right = 0;

    fill_column(COLUMN_PARTY, 0, MEMBERS);
    for (u8 i = 0; i < MONSTERS; i++) {
        EnemyFigure *enemy = &enemy_figures[i];

        if (enemy->left_x + width_of(enemy) >= MIDDLE) {
            enemy->left_x = SCREEN_WIDTH + OUTWARD - enemy->left_x - width_of(enemy);
            turn_around(enemy);
            target_columns[COLUMN_ENEMIES_RIGHT][right++] = i;
        } else {
            enemy->hand_offset = width_of(enemy);
            target_columns[COLUMN_ENEMIES][left++] = i;
        }
    }
}

/*
 * @routine C1:1533 BattleGfxArrangeSideAttack
 * WHAT IT DOES: The enemies are in the middle and the party on both sides, members 2 and 3 left and members 0 and 1
 * right. An enemy in the left half of the screen turns round; one in the right half has the hand at his right edge.
 */
static void arrange_side_attack(void)
{
    enum { TO_THE_MIDDLE = 48, FIRST_ON_LEFT = 2, MEMBERS_EACH = 2 };

    fill_column(COLUMN_ENEMIES_RIGHT, 0, MONSTERS);
    fill_column(COLUMN_PARTY_RIGHT, 0, MEMBERS_EACH);
    fill_column(COLUMN_PARTY, FIRST_ON_LEFT, MEMBERS_EACH);
    for (int member = FIRST_ON_LEFT; member < MEMBERS; member++) {
        member_figures[member].hand_offset = MEMBER_WIDTH;
    }
    for (int i = 0; i < MONSTERS; i++) {
        EnemyFigure *enemy = &enemy_figures[i];

        enemy->left_x += TO_THE_MIDDLE;
        if (enemy->left_x + width_of(enemy) / 2 >= SCREEN_WIDTH / 2) {
            enemy->hand_offset = width_of(enemy);
        } else {
            turn_around(enemy);
        }
    }
}

/* The edge of an enemy that an order goes by. */
static s16 edge_of(const EnemyFigure *enemy, EnemyOrder order)
{
    switch (order) {
    case ENEMIES_FROM_LEFT: return enemy->left_x;
    case ENEMIES_FROM_RIGHT: return enemy->left_x + width_of(enemy);
    case ENEMIES_FROM_TOP: return enemy->top_y;
    default: return enemy->top_y + height_of(enemy);
    }
}

/*
 * @routine C1:1752 BattleGfxSortTargets
 * WHAT IT DOES: The enemies' numbers by one of their edges, the smallest first; those level with one another stay in
 * the order of their numbers.
 */
static void sort_enemies(EnemyOrder order, u8 sorted[MONSTERS])
{
    for (u8 enemy = 0; enemy < MONSTERS; enemy++) {
        s16 edge = edge_of(&enemy_figures[enemy], order);
        int place = enemy;

        while (place > 0 && edge_of(&enemy_figures[sorted[place - 1]], order) > edge) {
            sorted[place] = sorted[place - 1];
            place--;
        }
        sorted[place] = enemy;
    }
}

/*
 * @routine C1:1607 BattleGfxListTargets
 * WHAT IT DOES: Makes the lists that say who comes next when the target hand moves right, left, down or up, and the
 * sets of who stands in each column. The orders from the right and from the bottom begin with the greatest edge.
 */
static void list_targets(void)
{
    for (EnemyOrder order = 0; order < ENEMY_ORDERS; order++) {
        bool backward = order == ENEMIES_FROM_RIGHT || order == ENEMIES_FROM_BOTTOM;
        u8 sorted[MONSTERS];

        sort_enemies(order, sorted);
        for (int place = 0; place < MONSTERS; place++) {
            enemies_in_order[order][place] = sorted[backward ? MONSTERS - 1 - place : place];
        }
    }
    for (int column = 0; column < TARGET_COLUMNS; column++) {
        column_masks[column] = 0;
        for (int place = 0; place < COLUMN_PLACES; place++) {
            if (target_columns[column][place] != NOBODY) {
                column_masks[column] |= (u8)(1 << target_columns[column][place]);
            }
        }
    }
}

/* The arena's one enemy is put by his size: in the middle of the left half, a little to the right, with his feet at the
   ground's line or a step from it, or at the top of the screen. */
static void place_in_arena(void)
{
    enum { GROUND = 128, ACROSS = 24 };
    EnemyFigure *enemy = &enemy_figures[0];
    /* the arena's rivals are all among the first 256 monsters */
    const ArenaPlace *place = &arena_places[battlers[MEMBERS].monster_number & 0xFF];

    enemy->left_x = (SCREEN_WIDTH / 2 - width_of(enemy)) / 2 + ACROSS;
    enemy->top_y = place->at_top ? 0 : GROUND - height_of(enemy) + place->step;
}

/*
 * @routine C1:1588 BattleGfxArrangeSides
 * @routine C1:1604 BattleGfxArrangeByKind
 * WHAT IT DOES: Places enemies and party for the way the two sides stand in this battle, makes the lists the target
 * hand uses, and tells the battle's rules which enemies are on which side.
 */
void BattleGfxArrangeSides(void)
{
    enum { FORMATION_ARENA = 0x23F };

    clear_sides();
    switch (sides_stand) {
    case STAND_FACING: arrange_front_attack(); break;
    case STAND_FROM_BEHIND: arrange_back_attack(); break;
    case STAND_PARTY_BETWEEN: arrange_pincer_attack(); break;
    case STAND_MONSTERS_BETWEEN: arrange_side_attack(); break;
    }
    if (battle_request.formation == FORMATION_ARENA) {
        place_in_arena();
    }
    list_targets();
    enemies_on_left = column_masks[COLUMN_ENEMIES];
    enemies_on_right = column_masks[COLUMN_ENEMIES_RIGHT];
}
