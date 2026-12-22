/* The item list's window made by scrolling line by line: the tables, and how a row slides in. */
#include "ff6.h"

enum { WORK_BANK = 0x7E, THIS_BANK = 0xC3 };

/* Where the lines of the ten rows begin and end in the table at $7E:9849. */
enum { ROWS_BEGIN = 0x12, ROWS_END = 0x6C, TABLE_BYTES = 0x70, AFTER_ROWS = 0x1E };

/* One byte of the scroll table from ROM. */
static void copy_scroll_byte(u16 at)
{
    wr8(menu_list_scroll_table + at, rd8(list_scroll_table_start + at));
}

/* Moves the scroll of one group of lines. */
static void add_scroll(u16 at, u32 by)
{
    u16 v = rd16(by);

    v = (u16)(v + rd16(menu_list_scroll_table + at));
    wr16(menu_list_scroll_table + at, v);
}

/*
 * @routine C3:7E2B MenuItemListEffects
 * WHAT IT DOES: Sets the three line by line tables of the item screen.
 * HOW: HDMA channel 5 writes layer 3's vertical scroll from a table in ROM, channel 6 layer 1's
 * horizontal scroll from $7E:9A09, channel 7 layer 1's vertical scroll from $7E:9849, which
 * moves with the list. $43 has the channels that are switched on.
 * WAITS: no.
 * Entry: the list's scroll at $49. Exit: carry set.
 */
bool MenuItemListEffects(void)
{
    enum { ONE_REGISTER_TWICE = 0x02, TO_BG3VOFS = 0x12, TO_BG1HOFS = 0x0D, TO_BG1VOFS = 0x0E };
    enum { CHANNEL_5 = 0x20, CHANNELS_6_7 = 0xC0, ACROSS_BYTES = 0x0D };
    u16 at;

    wr8(DMAP5, ONE_REGISTER_TWICE);
    wr8(BBAD5, TO_BG3VOFS);
    wr16(A1T5L, VER(0x7F57, 0x8706));
    wr8(A1B5, THIS_BANK);
    wr8(DASB5, THIS_BANK);
    set8(menu_table_channels, CHANNEL_5);

    MenuItemScrollTable();
    at = rd16(zero_word);
    do {
        wr8(menu_layer_line_table + at, rd8(item_across_table + at));
        at++;
    } while (at != ACROSS_BYTES);

    wr8(DMAP6, ONE_REGISTER_TWICE);
    wr8(BBAD6, TO_BG1HOFS);
    wr16(A1T6L, PTR(menu_layer_line_table));
    wr8(A1B6, WORK_BANK);
    wr8(DASB6, WORK_BANK);

    wr8(DMAP7, ONE_REGISTER_TWICE);
    wr8(BBAD7, TO_BG1VOFS);
    wr16(A1T7L, PTR(menu_list_scroll_table));
    wr8(A1B7, WORK_BANK);
    wr8(DASB7, WORK_BANK);
    set8(menu_table_channels, CHANNELS_6_7);
    return true;
}

/*
 * @routine C3:7E95 MenuItemScrollTable
 * WHAT IT DOES: Builds the table that scrolls the item list's lines, for the row it is scrolled to.
 * HOW: Copies C3:7EE7 to $7E:9849: a head of six entries, thirty for the ten rows, and the end.
 * An entry is a count of lines and a word; sixteen times $49 is added to the words of the rows.
 * WAITS: no.
 * Entry: the scroll in rows at $49. Exit: nothing.
 */
void MenuItemScrollTable(void)
{
    u16 at = rd16(zero_word);

    do {
        copy_scroll_byte(at);
        at++;
    } while (at != ROWS_BEGIN);
    do {
        u16 scroll;

        copy_scroll_byte(at);
        at++;
        scroll = (u8)(rd8(menu_list_map_row) << 4);
        scroll = (u16)(scroll + rd16(list_scroll_table_start + at));
        wr16(menu_list_scroll_table + at, scroll);
        at = (u16)(at + 2);
    } while (at != ROWS_END);
    do {
        copy_scroll_byte(at);
        at++;
    } while (at != TABLE_BYTES);
}

/*
 * @routine C3:8105 MenuListSlide
 * WHAT IT DOES: One frame of a list sliding by a row.
 * HOW: Each row has three entries in the table at $7E:9849, and each of these moves by its own
 * amount in a frame, so that the letters are squeezed at the edges. The amounts are at C3:815F,
 * C3:816B and C3:8177, three words for the frames of one direction and three for the other;
 * the sign of $41 says which.
 * WAITS: no.
 * Entry: frames left at $20. Exit: nothing.
 */
void MenuListSlide(void)
{
    enum { FRAMES_ONE_WAY = 3 };
    u16 at = ROWS_BEGIN;

    while (rd8(menu_list_scroll_table + at) != AFTER_ROWS) {
        u16 step;

        at++;
        step = rd8(menu_wait_frames);
        if (rd16(menu_list_scroll_moved) & 0x8000) {
            step += FRAMES_ONE_WAY;
        }
        step <<= 1;
        add_scroll(at, list_slide_upper + step);
        at = (u16)(at + 3);
        add_scroll(at, list_slide_middle + step);
        at = (u16)(at + 3);
        add_scroll(at, list_slide_lower + step);
        at = (u16)(at + 2);
    }
}

/* The bit of $46 that asks for MenuListSlide at the end of each frame. */
enum { LIST_SLIDES = 0x20 };

/*
 * @routine C3:8183 MenuListSlideTask
 * WHAT IT DOES: The task that lets a list slide by a row when it is scrolled.
 * HOW: Four states: back, on, the start of the wait, and the wait. Whoever scrolls the list sets the first
 * or the second. The sliding itself is MenuListSlide, at the end of each frame.
 * WAITS: no.
 * Entry: A is twice the state. Exit: true while the task goes on, false when it is over.
 */
bool MenuListSlideTask(u16 state)
{
    return MenuListSlideStateTable(state);
}

/*
 * @routine C3:818F MenuListSlideBack
 * WHAT IT DOES: First state: the list slides back.
 * HOW: The dots of a frame at $41 are -4; then the wait starts.
 * WAITS: no.
 * Entry: $2D is the task's slot. Exit: true while the task goes on, false when it is over.
 */
bool MenuListSlideBack(void)
{
    (void)rd16(menu_task_slot);
    wr16(menu_list_scroll_moved, (u16)-4);
    return MenuListSlideStart();
}

/*
 * @routine C3:819C MenuListSlideOn
 * WHAT IT DOES: Second state: the list slides on.
 * HOW: The dots of a frame at $41 are 4; then the wait starts.
 * WAITS: no.
 * Entry: $2D is the task's slot. Exit: true while the task goes on, false when it is over.
 */
bool MenuListSlideOn(void)
{
    (void)rd16(menu_task_slot);
    wr16(menu_list_scroll_moved, 4);
    return MenuListSlideStart();
}

/*
 * @routine C3:81A7 MenuListSlideStart
 * WHAT IT DOES: Starts the wait for the sliding: three frames.
 * HOW: The count at $20 is the one that the vertical blank takes down. The fourth state follows, at once
 * for the first time.
 * WAITS: no.
 * Entry: $2D is the task's slot. Exit: true while the task goes on, false when it is over.
 */
bool MenuListSlideStart(void)
{
    enum { STATE_WAIT = 3, FRAMES = 3 };
    u16 task = rd16(menu_task_slot);

    wr8(menu_task_state + task, STATE_WAIT);
    wr8(menu_wait_frames, FRAMES);
    return MenuListSlideWait();
}

/*
 * @routine C3:81B0 MenuListSlideWait
 * WHAT IT DOES: Fourth state: asks for the sliding until the frames are over, then ends it.
 * HOW: Bit 5 of $46 asks for it. At the end the bit is cleared and $41 is 0 again, so that what moves
 * with the list stands still.
 * WAITS: no.
 * Entry: $2D is the task's slot. Exit: true while the task goes on, false when it is over.
 */
bool MenuListSlideWait(void)
{
    (void)rd16(menu_task_slot);
    if (rd8(menu_wait_frames) != 0) {
        set8(menu_hands_shown, LIST_SLIDES);
        return true;
    }
    wr16(menu_list_scroll_moved, rd16(zero_word));
    clear8(menu_hands_shown, LIST_SLIDES);
    return false;
}
