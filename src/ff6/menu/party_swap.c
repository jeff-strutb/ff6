/* Two party members change places on the main menu: their boxes close and open again. */
#include "ff6.h"

/* What a line of a box shows: while it is dark only layers 2 and 3, else all layers and sprites. */
enum { LINE_DARK = 0x06, LINE_LIGHT = 0x17 };

/* A box's lines, how many of them change in a frame, and the count at $22 when half the time is over. */
enum { BOX_LINES = 48, LINES_A_FRAME = 4, SWAP_MIDDLE = 12 };

/* Bit 3 of $45: the members have changed places and their panels are drawn. */
enum { PANELS_DRAWN = 0x08 };

/*
 * @routine C3:3582 MenuPartySwapStart
 * WHAT IT DOES: Starts the effect for two party members who change places: the lines of their
 * two boxes go dark and light up again, one box from the top down and one from the bottom up.
 * HOW: Two tasks of group 3 work on the table of lines at $7E:9A09. The first is always given
 * the member who stands higher up, the second the lower one; which of the two choices that is
 * comes from comparing them. The tasks are MenuPartySwapUpperTask and MenuPartySwapLowerTask.
 * WAITS: no.
 * Entry: the first choice at $28, the second at $4B. Exit: nothing.
 */
void MenuPartySwapStart(void)
{
    enum { GROUP = 3 };
    u8 first = rd8(menu_chosen_number);
    u8 second = rd8(menu_hand_number);
    u16 task = MenuTaskStart(GROUP, at_MenuPartySwapUpperTask).x;

    if (first >= second) {
        MenuPartySwapLineSecond(task);
        MenuPartySwapLineFirst(MenuTaskStart(GROUP, at_MenuPartySwapLowerTask).x);
        return;
    }
    MenuPartySwapLineFirst(task);
    MenuPartySwapLineSecond(MenuTaskStart(GROUP, at_MenuPartySwapLowerTask).x);
}

/*
 * @routine C3:35B2 MenuPartySwapLineFirst
 * WHAT IT DOES: Gives a task the first line of the box of the member chosen first.
 * HOW: Table of the four boxes' first lines, 48 apart.
 * WAITS: no.
 * Entry: X the task, twice its number; the member at $28. Exit: nothing.
 */
void MenuPartySwapLineFirst(u16 task)
{
    wr8(menu_task_across + task, rd8(menu_member_first_lines + rd8(menu_chosen_number)));
}

/*
 * @routine C3:35C1 MenuPartySwapLineSecond
 * WHAT IT DOES: Gives a task the first line of the box of the member chosen second.
 * HOW: The same table, with the member under the hand.
 * WAITS: no.
 * Entry: X the task, twice its number; the member at $4B. Exit: nothing.
 */
void MenuPartySwapLineSecond(u16 task)
{
    wr8(menu_task_across + task, rd8(menu_member_first_lines + rd8(menu_hand_number)));
}

/*
 * @routine C3:35D4 MenuPartySwapUpperTask
 * WHAT IT DOES: Task: takes the box of the member who stands higher up off the screen, and puts it
 * back when the two have changed places.
 * HOW: Jump table of three states: begin, dark, light. MenuPartySwapStart starts it.
 * WAITS: no.
 * Entry: A is twice the state. Exit: true keeps the task, false ends it.
 */
bool MenuPartySwapUpperTask(u16 a)
{
    return MenuPartySwapUpperStateTable(a);
}

/*
 * @routine C3:35DE MenuPartySwapUpperBegin
 * WHAT IT DOES: First state of the upper box: nothing to prepare, it begins at the box's first line.
 * HOW: The next state runs at once.
 * WAITS: no.
 * Entry: the task at $2D. Exit: as MenuPartySwapUpperDark.
 */
bool MenuPartySwapUpperBegin(void)
{
    (void)inc8(menu_task_state + rd16(menu_task_slot));
    return MenuPartySwapUpperDark();
}

/*
 * @routine C3:35E3 MenuPartySwapUpperDark
 * WHAT IT DOES: Second state of the upper box: four more of its lines go dark each frame, from the
 * top down.
 * HOW: The task's place at $33CA is a line in the table at $7E:9A09. At the middle of the change,
 * when $22 is 12, all 48 lines are done: the place goes back to the box's last line and the next
 * state runs at once.
 * WAITS: no.
 * Entry: the task at $2D, frames left at $22. Exit: true keeps the task, false ends it.
 */
bool MenuPartySwapUpperDark(void)
{
    u16 task = rd16(menu_task_slot);

    if (rd8(menu_swap_wait) != SWAP_MIDDLE) {
        u8 line = rd8(menu_task_across + task);

        wr8(menu_task_across + task, MenuPartySwapLinesDown(LINE_DARK, line));
        return true;
    }
    task = rd16(menu_task_slot);
    (void)inc8(menu_task_state + task);
    (void)dec8(menu_task_across + task);
    return MenuPartySwapUpperLight();
}

/*
 * @routine C3:3602 MenuPartySwapUpperLight
 * WHAT IT DOES: Third state of the upper box: four more of its lines light up each frame, from the
 * bottom up, until the time is over.
 * HOW: Stands still until bit 3 of $45 says that the panels are drawn in their new order.
 * The lower box's task counts $22 down for both.
 * WAITS: no; it is called once a frame.
 * Entry: the task at $2D, frames left at $22. Exit: true keeps the task, false ends it.
 */
bool MenuPartySwapUpperLight(void)
{
    if (rd8(menu_mode_flags) & PANELS_DRAWN) {
        u16 task = rd16(menu_task_slot);
        u8 line;

        if (rd8(menu_swap_wait) == 0) {
            return false;
        }
        line = rd8(menu_task_across + task);
        wr8(menu_task_across + task, MenuPartySwapLinesUp(LINE_LIGHT, line));
    }
    return true;
}

/*
 * @routine C3:361F MenuPartySwapLowerTask
 * WHAT IT DOES: Task: the same for the box of the member who stands lower down, the other way up.
 * HOW: Jump table of three states: begin, dark, light. MenuPartySwapStart starts it.
 * WAITS: no.
 * Entry: A is twice the state. Exit: true keeps the task, false ends it.
 */
bool MenuPartySwapLowerTask(u16 a)
{
    return MenuPartySwapLowerStateTable(a);
}

/*
 * @routine C3:3629 MenuPartySwapLowerBegin
 * WHAT IT DOES: First state of the lower box: goes from the box's first line to its last.
 * HOW: Adds 47 to the task's place; the next state runs at once.
 * WAITS: no.
 * Entry: the task at $2D. Exit: as MenuPartySwapLowerDark.
 */
bool MenuPartySwapLowerBegin(void)
{
    u16 task = rd16(menu_task_slot);
    u8 line;

    (void)inc8(menu_task_state + task);
    line = rd8(menu_task_across + task);
    wr8(menu_task_across + task, (u8)(line + BOX_LINES - 1));
    return MenuPartySwapLowerDark();
}

/*
 * @routine C3:3637 MenuPartySwapLowerDark
 * WHAT IT DOES: Second state of the lower box: four more of its lines go dark each frame, from the
 * bottom up.
 * HOW: Counts $22 down, for the upper box's task and for the menu's step as well. At 12 the place
 * goes back to the box's first line and the next state runs at once.
 * WAITS: no.
 * Entry: the task at $2D, frames left at $22. Exit: true keeps the task, false ends it.
 */
bool MenuPartySwapLowerDark(void)
{
    u16 task = rd16(menu_task_slot);

    if (rd8(menu_swap_wait) != SWAP_MIDDLE) {
        u8 line = rd8(menu_task_across + task);

        wr8(menu_task_across + task, MenuPartySwapLinesUp(LINE_DARK, line));
        (void)dec8(menu_swap_wait);
        return true;
    }
    task = rd16(menu_task_slot);
    (void)inc8(menu_task_state + task);
    (void)inc8(menu_task_across + task);
    return MenuPartySwapLowerLight();
}

/*
 * @routine C3:3658 MenuPartySwapLowerLight
 * WHAT IT DOES: Third state of the lower box: four more of its lines light up each frame, from the
 * top down, until the time is over.
 * HOW: Stands still until bit 3 of $45 says that the panels are drawn in their new order, then
 * counts $22 down again.
 * WAITS: no; it is called once a frame.
 * Entry: the task at $2D, frames left at $22. Exit: true keeps the task, false ends it.
 */
bool MenuPartySwapLowerLight(void)
{
    if (rd8(menu_mode_flags) & PANELS_DRAWN) {
        u16 task = rd16(menu_task_slot);
        u8 line;

        if (rd8(menu_swap_wait) == 0) {
            return false;
        }
        line = rd8(menu_task_across + task);
        wr8(menu_task_across + task, MenuPartySwapLinesDown(LINE_LIGHT, line));
        (void)dec8(menu_swap_wait);
    }
    return true;
}

/*
 * @routine C3:3677 MenuPartySwapLinesDown
 * WHAT IT DOES: Sets which layers four lines show, going down the screen.
 * HOW: Four bytes in the table at $7E:9A09, which line effect 6 sends to the main screen's register.
 * WAITS: no.
 * Entry: A is the layers, X the first line. Exit: A is the line after the last one.
 */
u8 MenuPartySwapLinesDown(u8 layers, u16 line)
{
    int left;

    for (left = LINES_A_FRAME; left != 0; left--) {
        wr8(menu_layer_line_table + line, layers);
        line++;
    }
    return LO(line);
}

/*
 * @routine C3:368D MenuPartySwapLinesUp
 * WHAT IT DOES: Sets which layers four lines show, going up the screen.
 * HOW: As MenuPartySwapLinesDown, backwards.
 * WAITS: no.
 * Entry: A is the layers, X the first line. Exit: A is the line before the last one.
 */
u8 MenuPartySwapLinesUp(u8 layers, u16 line)
{
    int left;

    for (left = LINES_A_FRAME; left != 0; left--) {
        wr8(menu_layer_line_table + line, layers);
        line--;
    }
    return LO(line);
}

/*
 * @routine C3:36A3 MenuMainLineSpacing
 * WHAT IT DOES: Sets up the line by line effect that spreads the text lines of the main menu
 * and of the save screens.
 * HOW: Transfer channel 5 writes the third layer's scroll down from the table at C3:36C2; the
 * channel's bit is added to those the vertical blank switches on.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuMainLineSpacing(void)
{
    enum { TWO_BYTES_ONE_PLACE = 0x02, TO_BG3VOFS = 0x12, TABLE = VER(0x36C2, 0x378A), CHANNEL_5 = 0x20 };

    wr8(DMAP5, TWO_BYTES_ONE_PLACE);
    wr8(BBAD5, TO_BG3VOFS);
    wr16(A1T5L, TABLE);
    wr8(A1B5, 0xC3);
    wr8(DASB5, 0xC3);
    set8(menu_table_channels, CHANNEL_5);
}

/*
 * @routine C3:36E7 MenuStepSlideAcross
 * WHAT IT DOES: Step $65 of the menu loop: slides the three layers sideways, and goes on to
 * the step at $27 when the time is over.
 * HOW: Adds the signed speed at $9C to the first layer's place across and stores the sum for
 * all three. The sum is added once more in the round that ends the slide.
 * WAITS: no.
 * Entry: frames left at $20. Exit: nothing.
 */
void MenuStepSlideAcross(void)
{
    u16 across;

    if (rd8(menu_wait_frames) == 0) {
        wr8(menu_step, rd8(menu_step_next));
    }
    across = rd16(menu_layer1_across);
    across = (u16)(across + rd16(menu_slide_speed));
    wr16(menu_layer1_across, across);
    wr16(menu_layer2_across, across);
    wr16(menu_layer3_across, across);
}
