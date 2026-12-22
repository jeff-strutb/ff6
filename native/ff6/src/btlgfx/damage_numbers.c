/* damage_numbers.c: the damage numbers that jump up over the figures. */
#include "btlgfx/btlgfx_acts.h"

ShownNumber shown_numbers[BATTLERS];
SingleNumber single_numbers[SINGLE_NUMBERS];
bool numbers_ready;

/* Where a figure's number starts from: his middle and his feet. */
typedef struct NumberPlace {
    bool there;                         /* the figure can be seen */
    s16 x, y;
} NumberPlace;

/*
 * @routine C1:2BF9 BattleGfxFindNumberPlace
 * WHAT IT DOES: Finds where a figure's number starts from, and whether the figure is there at all.
 */
static NumberPlace number_place(u8 figure)
{
    if (figure_is_enemy(figure)) {
        const EnemyFigure *enemy = &enemy_figures[enemy_of(figure)];

        return (NumberPlace){ (enemies_in_battle & enemies_shown) >> enemy_of(figure) & 1, enemy->middle_x,
                              enemy->feet_y };
    }
    return (NumberPlace){ (members_in_battle & members_shown) >> figure & 1, member_figures[figure].middle_x,
                          member_figures[figure].feet_y };
}

/* A number's picture: two sprites side by side, at a step of its jump. */
static void draw_at(NumberPlace place, u8 half_width, u8 step, bool heals, u16 tile)
{
    enum { PALETTE_DAMAGE = 4, PALETTE_HEALING = 5, SPRITES_EACH = 2, SPRITE_DOTS = 16, SPRITE_COLUMNS = 2 };
    Sprite *sprites = battle_sprites_take(SPRITES_EACH);

    for (int i = 0; i < SPRITES_EACH; i++) {
        sprites[i] = (Sprite){
            .x = place.x - half_width + i * SPRITE_DOTS, .y = place.y - number_jump[step],
            .tile = tile + i * SPRITE_COLUMNS, .palette = heals ? PALETTE_HEALING : PALETTE_DAMAGE,
            .priority = PRIORITY_OVER, .shown = true
        };
    }
}

/*
 * @routine C1:2C64 BattleGfxDrawRowNumbers
 * @routine C1:2CBF BattleGfxDrawRowNumber
 * WHAT IT DOES: Draws the numbers of hits in a row over one figure, up to four at once at different heights of their
 * jump, and moves each on by a step. If the figure is gone, its numbers are dropped. One that has sunk to the windows is
 * not drawn.
 */
static void draw_single_numbers(u8 figure, NumberPlace place)
{
    enum { TILES_EACH = 4, WINDOWS_TOP = 151 };

    for (int i = 0; i < SINGLE_NUMBERS; i++) {
        SingleNumber *number = &single_numbers[i];

        if (!number->shown || number->over != figure) {
            continue;
        }
        if (!place.there || number->step == NUMBER_JUMP_STEPS) {
            number->shown = false;
            number->step = 0;
            continue;
        }
        if (place.y - number_jump[number->step] < WINDOWS_TOP) {
            draw_at(place, number->half_width, number->step, number->heals,
                    SPRITE_TILES_SINGLE_NUMBERS + i * TILES_EACH);
        }
        number->step++;
    }
}

/*
 * @routine C1:2B27 BattleGfxDrawNumber
 * WHAT IT DOES: Draws the numbers over one figure and moves them on by a step: first those of hits in a row, then the
 * one it has together with the others.
 * HOW: number_jump has the height for each step: one high jump, a low one, and rest. After the last step, or when the
 * figure is gone, the number is dropped.
 */
void BattleGfxDrawNumber(u8 figure)
{
    enum { TILES_EACH = 4, NUMBERS_IN_ROW = 4, ROW_TILES = 32 };
    NumberPlace place = number_place(figure);
    ShownNumber *number = &shown_numbers[figure];

    draw_single_numbers(figure, place);
    if (!numbers_ready) {
        return;
    }
    if (!place.there || !number->shown || number->step == NUMBER_JUMP_STEPS) {
        number->shown = false;
        number->step = 0;
        return;
    }
    draw_at(place, number->half_width, number->step, number->heals,
            SPRITE_TILES_NUMBERS + figure % NUMBERS_IN_ROW * TILES_EACH + figure / NUMBERS_IN_ROW * ROW_TILES);
    number->step++;
}
