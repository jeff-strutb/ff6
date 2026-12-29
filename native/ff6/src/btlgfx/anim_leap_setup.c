/* anim_leap_setup.c: the line from who acts to whom he aims at, for a leap. */
#include "btlgfx/btlgfx_anim_screen.h"
#include "btlgfx/btlgfx_anim_slots.h"

typedef struct LineEnd { u8 x, y; } LineEnd;

/* The middle and the lower edge of a figure. */
static LineEnd stand_of(u8 figure)
{
    if (figure_is_enemy(figure)) {
        const EnemyFigure *enemy = &enemy_figures[enemy_of(figure)];

        return (LineEnd){ seen_place(enemy->middle_x), seen_place(enemy->feet_y) };
    }
    return (LineEnd){ seen_place(member_figures[figure & 3].middle_x), seen_place(member_figures[figure & 3].feet_y) };
}

/*
 * @routine C1:E29C BattleGfxAnimKeepLine
 * WHAT IT DOES: Works out a line's ways and lengths and gives them to the slot.
 * HOW: The longer of the two lengths is the number of steps, all of which are still to be gone.
 */
static void keep_line(LineEnd start, LineEnd end)
{
    LineWay way = BattleGfxMeasureWay(start.x, start.y, end.x, end.y);
    u8 steps = way.length_x < way.length_y ? way.length_y : way.length_x;

    anim_slot->line.way_x = way.way_x;
    anim_slot->line.way_y = way.way_y;
    anim_slot->line.length_x = way.length_x;
    anim_slot->line.length_y = way.length_y;
    anim_slot->line.remainder = 0;
    anim_slot->line.steps = steps;
    anim_slot->line.steps_left = steps;
    anim_script--;
}

/*
 * @routine C1:E26D BattleGfxAnimSetLineByPlaces
 * WHAT IT DOES: Script command: sets the slot's line from the place at its owner to the place on its target, as they
 * were found when the slot was started. While the party rides in armour the far end is 24 dots higher, but
 * for a member on foot.
 */
void BattleGfxAnimSetLineByPlaces(void)
{
    LineEnd start = { seen_place(anim_slot->start_x), seen_place(anim_slot->start_y) };
    LineEnd end = { seen_place(anim_slot->end_x), seen_place(anim_slot->end_y) };

    if (member_in_armour(anim_slot->target) || (member_in_armour(anim_slot->owner) && anim_slot->target >= MEMBERS)) {
        end.y = seen_place((s16)(end.y - 24));
    }
    keep_line(start, end);
}

/*
 * @routine C1:E20F BattleGfxAnimLineBetweenBattlers
 * @routine C1:E299 BattleGfxAnimSetLineByBattlers
 * WHAT IT DOES: Script command: sets the slot's line from where its owner stands to where its target does, four dots
 * below his feet.
 */
void BattleGfxAnimSetLineByBattlers(void)
{
    LineEnd start = stand_of(anim_slot->owner);
    LineEnd end = stand_of(anim_slot->target);

    end.y = seen_place((s16)(end.y + 4));
    keep_line(start, end);
}
