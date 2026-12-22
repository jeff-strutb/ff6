/* The ending's colours and the fades of the whole picture. */
#include "ff6.h"

/*
 * The colours are kept at $7E:3049, rows of sixteen, eight rows for the ground and layers, eight for
 * sprites.
 */
enum { COLOURS = 0x3049, ROW_BYTES = 0x20, COLOURS_BANK = 0xC2, BLACK_BANK = 0xC3 };
enum { FULL = 0x0F, SCREEN_OFF = 0x80 };

static void copy_row(u8 bank, u16 from, u8 row)
{
    MenuPaletteCopy(bank, from, (u16)(COLOURS + row * ROW_BYTES));
}

/*
 * @routine C3:D018 EndingColoursAlike
 * WHAT IT DOES: Gives the first two rows of colours the same set.
 * HOW: Sixteen colours from ROM into rows 0 and 1.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EndingColoursAlike(void)
{
    enum { SET = VER(0x959C, 0x9594) };

    copy_row(COLOURS_BANK, SET, 0);
    copy_row(COLOURS_BANK, SET, 1);
}

/*
 * @routine C3:D15C EndingCreditColoursBlack
 * WHAT IT DOES: Makes the credits' colours black, so that they can be faded in.
 * HOW: Sixteen black colours into rows 12 and 13, the sprites'.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EndingCreditColoursBlack(void)
{
    enum { ALL_BLACK = VER(0x10F4, 0x115F) };

    copy_row(BLACK_BANK, ALL_BLACK, 12);
    copy_row(BLACK_BANK, ALL_BLACK, 13);
}

/*
 * @routine C3:D173 EndingGroundColours
 * WHAT IT DOES: Brings in the ground's colours.
 * HOW: Six sets of sixteen from ROM, one behind the other there, into rows 1 to 4, 6 and 7.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EndingGroundColours(void)
{
    copy_row(COLOURS_BANK, VER(0x95BC, 0x95B4), 1);
    copy_row(COLOURS_BANK, VER(0x95DC, 0x95D4), 2);
    copy_row(COLOURS_BANK, VER(0x95FC, 0x95F4), 3);
    copy_row(COLOURS_BANK, VER(0x961C, 0x9614), 4);
    copy_row(COLOURS_BANK, VER(0x963C, 0x9634), 6);
    copy_row(COLOURS_BANK, VER(0x965C, 0x9654), 7);
}

/*
 * @routine C3:D1CC EndingBrightenTask
 * WHAT IT DOES: The task that lets the picture come up from black.
 * HOW: Goes by its state: the first call sets it up, the others brighten.
 * WAITS: no.
 * Entry: A is twice the state. Exit: true while the task goes on, false when it is over.
 */
bool EndingBrightenTask(u16 a)
{
    return EndingBrightenStateTable(a);
}

/*
 * @routine C3:D1D4 EndingBrightenBegin
 * WHAT IT DOES: Sets up the brightening and does its first step.
 * HOW: The brightness starts at 1, and fifteen steps are to come.
 * WAITS: no.
 * Entry: the task at $2D. Exit: as the state it goes on in.
 */
bool EndingBrightenBegin(void)
{
    u16 slot = rd16(menu_task_slot);

    (void)inc8(menu_task_state + slot);
    wr8(menu_task_down + slot, 1);
    wr8(menu_task_counter + slot, FULL);
    return EndingBrightenStep();
}

/*
 * @routine C3:D1E3 EndingBrightenStep
 * WHAT IT DOES: Makes the picture one step brighter.
 * HOW: The task's own brightness at $344A goes to $44 and up by one, its steps at $3349 down by one. With no
 * step left the brightness is set to full and the task is over.
 * WAITS: no.
 * Entry: the task at $2D. Exit: true while the task goes on, false when it is over.
 */
bool EndingBrightenStep(void)
{
    u16 slot = rd16(menu_task_slot);

    if (rd8(menu_task_counter + slot) == 0) {
        wr8(menu_brightness, FULL);
        return false;
    }
    wr8(menu_brightness, rd8(menu_task_down + slot));
    (void)inc8(menu_task_down + slot);
    (void)dec8(menu_task_counter + slot);
    return true;
}

/*
 * @routine C3:D1FD EndingDarkenTask
 * WHAT IT DOES: The task that lets the picture go down to black.
 * HOW: Goes by its state: the first call sets it up, the others darken.
 * WAITS: no.
 * Entry: A is twice the state. Exit: true while the task goes on, false when it is over.
 */
bool EndingDarkenTask(u16 a)
{
    return EndingDarkenStateTable(a);
}

/*
 * @routine C3:D205 EndingDarkenBegin
 * WHAT IT DOES: Sets up the darkening and does its first step.
 * HOW: The brightness starts at full.
 * WAITS: no.
 * Entry: the task at $2D. Exit: as the state it goes on in.
 */
bool EndingDarkenBegin(void)
{
    u16 slot = rd16(menu_task_slot);

    (void)inc8(menu_task_state + slot);
    wr8(menu_task_across + slot, FULL);
    return EndingDarkenStep();
}

/*
 * @routine C3:D20F EndingDarkenStep
 * WHAT IT DOES: Makes the picture one step darker, for as long as the wait at $20 lasts.
 * HOW: The task's own brightness at $33CA goes to $44 and down by one. When the wait is over the screen is
 * turned off and the task is over. The brightness is not held at 0; the
 * wait of $F frames that goes with it is what keeps it right.
 * WAITS: no.
 * Entry: the task at $2D. Exit: true while the task goes on, false when it is over.
 */
bool EndingDarkenStep(void)
{
    u16 slot;

    if (rd16(menu_wait_frames) == 0) {
        wr8(menu_brightness, SCREEN_OFF);
        return false;
    }
    slot = rd16(menu_task_slot);
    wr8(menu_brightness, rd8(menu_task_across + slot));
    (void)dec8(menu_task_across + slot);
    return true;
}
