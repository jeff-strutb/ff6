/* ending_colours.c: the ending's colours and the fades of the whole picture. */
#include <string.h>

#include "menu/ending_scenes.h"

enum { ROW = 16 };                      /* colours; eight rows for the layers, then eight for the sprites */

void ending_palette(u16 *colours, unsigned set)
{
    MenuPaletteCopy(colours, ending_colours[set]);
}

/*
 * @routine C3:D018 EndingColoursAlike
 * WHAT IT DOES: Gives the first two rows of colours the same set.
 */
void EndingColoursAlike(void)
{
    ending_palette(&picture.colours[0], ENDING_SET_ALIKE);
    ending_palette(&picture.colours[ROW], ENDING_SET_ALIKE);
}

/*
 * @routine C3:D15C EndingCreditColoursBlack
 * WHAT IT DOES: Makes the credits' two rows of colours black, so that they can be faded in.
 */
void EndingCreditColoursBlack(void)
{
    enum { CREDITS = 12 * ROW };

    memset(&picture.colours[CREDITS], 0, 2 * ROW * sizeof picture.colours[0]);
}

/*
 * @routine C3:D173 EndingGroundColours
 * WHAT IT DOES: Brings in the ground's colours.
 */
void EndingGroundColours(void)
{
    static const u8 rows[] = { 1, 2, 3, 4, 6, 7 };

    for (unsigned n = 0; n < sizeof rows; n++) {
        ending_palette(&picture.colours[rows[n] * ROW], ENDING_SET_GROUND + n);
    }
}

enum { FULL = 15 };

/*
 * @routine C3:D1CC EndingBrightenTask
 * @routine C3:D1D4 EndingBrightenBegin
 * @routine C3:D1E3 EndingBrightenStep
 * WHAT IT DOES: The task that lets the picture come up from black, a step a frame.
 */
bool EndingBrightenTask(MenuTask *task)
{
    if (task->state == 0) {
        task->state++;
        task->own.light.level = 1;
    }
    if (task->own.light.level > FULL) {
        picture.brightness = FULL;
        return false;
    }
    picture.brightness = task->own.light.level++;
    return true;
}

/*
 * @routine C3:D1FD EndingDarkenTask
 * @routine C3:D205 EndingDarkenBegin
 * @routine C3:D20F EndingDarkenStep
 * WHAT IT DOES: The task that lets the picture go down to black, a step a frame, for as long as menu_wait_frames lasts:
 * 15 frames. Then the screen is off.
 */
bool EndingDarkenTask(MenuTask *task)
{
    if (task->state == 0) {
        task->state++;
        task->own.light.level = FULL;
    }
    if (menu_wait_frames == 0) {
        picture.off = true;
        return false;
    }
    picture.brightness = task->own.light.level;
    if (task->own.light.level > 0) {
        task->own.light.level--;
    }
    return true;
}
