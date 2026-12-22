/* Menu tasks that draw the hands and the arrow beside a list that scrolls. */
#include "ff6.h"

enum { THIS_BANK = 0xC3, WORK_BANK = 0x7E };

/* Bits of $46: which of these tasks are to go on. */
enum {
    SHOW_CHOSEN = 0x01,
    SHOW_HAND = 0x06,
    SHOW_ALL_MEMBERS = 0x08,
    SHOW_ARROW_UP = 0x40,
    SHOW_ARROW_DOWN = 0x80,
    SHOW_ARROWS = SHOW_ARROW_UP | SHOW_ARROW_DOWN
};

enum { HAND_STILL = VER(0x088D, 0x0912), HAND_BLINKING = VER(0x0896, 0x091B), ARROW = VER(0x09E3, 0x0A4E) };

/* Gives a task its list of pictures. */
static void set_pictures(u16 task, u16 pictures)
{
    wr16(menu_task_animation + task, pictures);
    wr8(menu_task_animation_bank + task, THIS_BANK);
}

/*
 * @routine C3:07B0 MenuHandTaskStart
 * WHAT IT DOES: Starts the task that draws the hand.
 * HOW: Task routine C3:07B8, in group 1.
 * WAITS: no.
 * Entry: nothing. Exit: carry as the starting leaves it.
 */
bool MenuHandTaskStart(void)
{
    return MenuTaskStart(1, at_MenuHandTask).c;
}

/*
 * @routine C3:07B8 MenuHandTask
 * WHAT IT DOES: Task: the hand that shows the player's choice.
 * HOW: Jump table of two states. MenuHandTaskStart starts it.
 * WAITS: no.
 * Entry: A is twice the state. Exit: true keeps the task, false ends it.
 */
bool MenuHandTask(u16 a)
{
    return MenuHandTaskStateTable(a);
}

/*
 * @routine C3:07C0 MenuHandTaskBegin
 * WHAT IT DOES: First state of the hand: takes its picture, then draws.
 * HOW: Pictures in ROM, next state, and the mark that keeps it from moving with the layer.
 * WAITS: no.
 * Entry: the task at $2D. Exit: as MenuHandTaskDraw.
 */
bool MenuHandTaskBegin(void)
{
    u16 task = rd16(menu_task_slot);

    set_pictures(task, HAND_STILL);
    (void)MenuPicturesBegin(task);
    (void)inc8(menu_task_state + task);
    wr8(menu_task_look + task, 1);
    return MenuHandTaskDraw();
}

/*
 * @routine C3:07DC MenuHandTaskDraw
 * WHAT IT DOES: Second state of the hand: draws it where the choice is.
 * HOW: Ends when neither of bits 1 and 2 of $46 is set. While bit 2 of $45 is off the hand is
 * hidden; otherwise it goes to the place at $55 and $57.
 * WAITS: no.
 * Entry: the task at $2D. Exit: true keeps the task, false ends it.
 */
bool MenuHandTaskDraw(void)
{
    enum { HAND_ON = 0x04 };

    if (!(rd8(menu_hands_shown) & SHOW_HAND)) {
        return false;
    }
    if (rd8(menu_mode_flags) & HAND_ON) {
        u16 task = rd16(menu_task_slot);

        wr16(menu_task_across + task, rd16(menu_hand_place_x));
        wr16(menu_task_down + task, rd16(menu_hand_place_y));
        (void)MenuTaskDraw();
    }
    return true;
}

/*
 * @routine C3:07FF MenuChosenHandTask
 * WHAT IT DOES: Task: the blinking hand left on a first choice while a second is made.
 * HOW: Jump table of four states: 0 and 2 begin, 1 follows a list that scrolls, 3 one that
 * moves sideways. MenuChosenHandStart and MenuChosenHandStartAbove start it.
 * WAITS: no.
 * Entry: A is twice the state. Exit: true keeps the task, false ends it.
 */
bool MenuChosenHandTask(u16 a)
{
    return MenuChosenHandStateTable(a);
}

/*
 * @routine C3:080B MenuChosenHandBegin
 * WHAT IT DOES: First state of the blinking hand: takes its pictures and draws.
 * HOW: Sets bit 0 of $46, which keeps the task going, and moves on to the next state.
 * WAITS: no.
 * Entry: the task at $2D. Exit: as MenuChosenHandScroll.
 */
bool MenuChosenHandBegin(void)
{
    u16 task = rd16(menu_task_slot);

    set8(menu_hands_shown, SHOW_CHOSEN);
    set_pictures(task, HAND_BLINKING);
    (void)MenuPicturesBegin(task);
    wr8(menu_task_look + task, 1);
    (void)inc8(menu_task_state + task);
    return MenuChosenHandScroll();
}

/*
 * @routine C3:082B MenuChosenHandScroll
 * WHAT IT DOES: Draws the blinking hand on a chosen row and moves it with the list.
 * HOW: The scroll at $41 is taken from its height each frame. When a list scrolls (bits 6 and 7
 * of $46) it is hidden unless its row is among those shown: the row at $28 must lie from the
 * first one at $4A to nine below it. The Japanese version's lists there have two entries to a row, so
 * it compares entry numbers.
 * WAITS: no.
 * Entry: the task at $2D. Exit: true keeps the task, false ends it.
 */
bool MenuChosenHandScroll(void)
{
    u16 task, moved;

    if (!(rd8(menu_hands_shown) & SHOW_CHOSEN)) {
        return MenuChosenHandEnd();
    }
    task = rd16(menu_task_slot);
    moved = rd16(menu_list_scroll_moved);
    wr16(menu_task_down + task, (u16)(rd16(menu_task_down + task) - moved));
    if (rd8(menu_hands_shown) & SHOW_ARROWS) {
        u8 row = rd8(menu_chosen_number);
        u8 first, last;

#if JP
        wr8(menu_scratch_byte_1, (u8)((row & 0xFE) + 1));
        first = (u8)(rd8(menu_list_first_row) << 1);
        last = (u8)(first + 0x13);
        if (last < rd8(menu_scratch_byte_1)) {
            return true;
        }
        first = (u8)(rd8(menu_list_first_row) << 1);
#else
        wr8(menu_scratch_byte_2, row);
        wr8(menu_scratch_byte_1, (u8)(row + 1));
        last = (u8)(rd8(menu_list_first_row) + 9);
        if (last < rd8(menu_scratch_byte_2)) {
            return true;
        }
        first = rd8(menu_list_first_row);
#endif
        if (first >= rd8(menu_scratch_byte_1)) {
            return true;
        }
    }
    (void)MenuTaskDraw();
    return true;
}

/*
 * @routine C3:0865 MenuChosenHandEnd
 * WHAT IT DOES: Ends the blinking hand's task.
 * HOW: The two states that follow the chosen row jump here when bit 0 of $46 is off; false tells
 * the task loop to free the slot.
 * WAITS: no.
 * Entry: nothing. Exit: false.
 */
bool MenuChosenHandEnd(void)
{
    return false;
}

/*
 * @routine C3:0867 MenuChosenHandSideways
 * WHAT IT DOES: Draws the blinking hand on a page that slides sideways.
 * HOW: The movement at $97 is taken from its X place each frame; it is drawn only while that is
 * below 256.
 * WAITS: no.
 * Entry: the task at $2D. Exit: true keeps the task, false ends it.
 */
bool MenuChosenHandSideways(void)
{
    u16 task, moved;

    if (!(rd8(menu_hands_shown) & SHOW_CHOSEN)) {
        return MenuChosenHandEnd();
    }
    task = rd16(menu_task_slot);
    moved = rd16(menu_page_slide_moved);
    wr16(menu_task_across + task, (u16)(rd16(menu_task_across + task) - moved));
    if (rd16(menu_task_across + task) < 0x0100) {
        (void)MenuTaskDraw();
    }
    return true;
}

/*
 * @routine C3:089F MenuAllHandsStart
 * WHAT IT DOES: Puts a hand beside every party member, for something used on all of them.
 * HOW: The places are at $85, X and Y a byte each; a member whose X is 0 is not there. Each hand
 * is a task of its own in group 1.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuAllHandsStart(void)
{
    enum { PLACES = 8 };
    u16 at;

    for (at = 0; at != PLACES; at = (u16)(at + 2)) {
        u16 task;

        if (rd8(DP(menu_all_hands_places, at)) == 0) {
            continue;
        }
        task = MenuTaskStart(1, at_MenuAllHandsTask).x;
        wr8(menu_task_across + task, rd8(DP(menu_all_hands_places, at)));
        wr8(menu_task_down + task, rd8(DP(menu_all_hands_places + 1, at)));
        wr8(menu_task_across + 1 + task, 0);
        wr8(menu_task_down + 1 + task, 0);
    }
}

/*
 * @routine C3:08D1 MenuAllHandsTask
 * WHAT IT DOES: Task: one of the blinking hands beside all members.
 * HOW: Jump table of two states.
 * WAITS: no.
 * Entry: A is twice the state. Exit: true keeps the task, false ends it.
 */
bool MenuAllHandsTask(u16 a)
{
    return MenuAllHandsStateTable(a);
}

/*
 * @routine C3:08D9 MenuAllHandsBegin
 * WHAT IT DOES: First state of such a hand: takes its pictures and draws.
 * HOW: Sets bit 3 of $46, which keeps these tasks going, and moves on to the next state.
 * WAITS: no.
 * Entry: the task at $2D. Exit: as MenuAllHandsDraw.
 */
bool MenuAllHandsBegin(void)
{
    u16 task = rd16(menu_task_slot);

    set8(menu_hands_shown, SHOW_ALL_MEMBERS);
    set_pictures(task, HAND_BLINKING);
    (void)MenuPicturesBegin(task);
    (void)inc8(menu_task_state + task);
    wr8(menu_task_look + task, 1);
    return MenuAllHandsDraw();
}

/*
 * @routine C3:08F9 MenuAllHandsDraw
 * WHAT IT DOES: Second state of such a hand: draws it until bit 3 of $46 is cleared.
 * HOW: The place was set when the task was started.
 * WAITS: no.
 * Entry: the task at $2D. Exit: true keeps the task, false ends it.
 */
bool MenuAllHandsDraw(void)
{
    if (!(rd8(menu_hands_shown) & SHOW_ALL_MEMBERS)) {
        return false;
    }
    (void)MenuTaskDraw();
    return true;
}

/*
 * @routine C3:0908 MenuListArrowDirections
 * WHAT IT DOES: Finds which ways a list can still scroll.
 * HOW: Bits 6 and 7 of $46 are both set; at the first row bit 6, up, goes off, and at the last
 * one, which is at $5C, bit 7, down.
 * WAITS: no.
 * Entry: the first row shown at $4A. Exit: nothing.
 */
void MenuListArrowDirections(void)
{
    u8 first;

    set8(menu_hands_shown, SHOW_ARROWS);
    if (rd8(menu_list_first_row) == 0) {
        clear8(menu_hands_shown, SHOW_ARROW_UP);
    }
    first = rd8(menu_list_first_row);
    if (first == rd8(menu_list_last_first_row)) {
        clear8(menu_hands_shown, SHOW_ARROW_DOWN);
    }
}

/*
 * @routine C3:091F MenuListArrowStart
 * WHAT IT DOES: Starts the arrow at the right edge that shows where in a list one is.
 * HOW: A task in group 3 at X $E8. The caller sets its top place and how far a row moves it.
 * WAITS: no.
 * Entry: nothing. Exit: X is the task's slot, carry as the starting leaves it.
 */
struct r_x16_c MenuListArrowStart(void)
{
    struct r_x16_c task = MenuTaskStart(3, at_MenuListArrowTask);

    wr16(menu_task_across + task.x, 0x00E8);
    return task;
}

/*
 * @routine C3:0933 MenuListArrowStartMiddle
 * WHAT IT DOES: The same for a list in the left half of the screen.
 * HOW: X is $78, in the Japanese version $70.
 * WAITS: no.
 * Entry: nothing. Exit: X is the task's slot.
 */
u16 MenuListArrowStartMiddle(void)
{
    u16 task = MenuTaskStart(3, at_MenuListArrowTask).x;

    wr16(menu_task_across + task, VER(0x0078, 0x0070));
    return task;
}

/*
 * @routine C3:0947 MenuListArrowTask
 * WHAT IT DOES: Task: the arrow beside a list.
 * HOW: Jump table of two states.
 * WAITS: no.
 * Entry: A is twice the state. Exit: true keeps the task, false ends it.
 */
bool MenuListArrowTask(u16 a)
{
    return MenuListArrowStateTable(a);
}

/*
 * @routine C3:094F MenuListArrowBegin
 * WHAT IT DOES: First state of the arrow: takes its pictures and draws.
 * HOW: Sets bits 6 and 7 of $46, which keep the task going, and moves on to the next state.
 * WAITS: no.
 * Entry: the task at $2D. Exit: as MenuListArrowDraw.
 */
bool MenuListArrowBegin(void)
{
    u16 task = rd16(menu_task_slot);

    set_pictures(task, ARROW);
    (void)inc8(menu_task_state + task);
    (void)MenuPicturesBegin(task);
    set8(menu_hands_shown, SHOW_ARROWS);
    return MenuListArrowDraw();
}

/*
 * @routine C3:096A MenuListArrowDraw
 * WHAT IT DOES: Second state of the arrow: draws it as high as the list is scrolled, pointing up,
 * down or both ways.
 * HOW: The height is the first row shown at $4A times the task's step (8 bits of fraction),
 * plus its top place. The multiplier takes the row as signed, so the US version adds $70 for
 * rows from 128 on. Bits 6 and 7 of $46 choose the picture from a table at C3:09DB. The task
 * ends when both bits are clear. The Japanese version leaves the height's upper byte in the
 * index of that table; it is 0 for any height on the screen, so nothing comes of it.
 * WAITS: for the part of a line outside the picture, where the multiplier may be used.
 * Entry: the task at $2D. Exit: true keeps the task, false ends it.
 */
bool MenuListArrowDraw(void)
{
    enum { OUTSIDE_PICTURE = 0x40 };
    u16 task, height, ways;
    u8 row;

    if (!(rd8(menu_hands_shown) & SHOW_ARROWS)) {
        return false;
    }
    task = rd16(menu_task_slot);
    MenuListArrowDirections();
    while (!(rd8(HVBJOY) & OUTSIDE_PICTURE)) {
    }
    wr8(M7A, rd8(menu_task_bar_step + task));
    wr8(M7A, rd8(menu_task_bar_step + 1 + task));
    row = rd8(menu_list_first_row);
    wr8(M7B, row);
    wr8(M7B, row);
#if JP
    height = rd8(MPYM);
#else
    row = rd8(menu_list_first_row);
    height = rd8(MPYM);
    if (row & 0x80) {
        height = (u16)(height + 0x0070);
    }
#endif
    height = (u16)(height + rd16(menu_task_bar_begin + task));
    wr16(menu_task_down + task, height);
    ways = (rd8(menu_hands_shown) & SHOW_ARROWS) >> 5;
#if JP
    ways |= height & 0xFF00;
#endif
    wr16(menu_task_animation + task, rd16(menu_list_arrow_pictures + ways));
    (void)MenuTaskDraw();
    return true;
}
