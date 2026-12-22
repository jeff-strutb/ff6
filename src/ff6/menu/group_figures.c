/* The small walking figures on the group screen, and the mark on those who may not be moved. */
#include "ff6.h"

enum { PICTURES_BANK = 0xD8, NOBODY = 0x80 };

/* Bits of $47: bit 0 keeps the figures; bits 1 and 2 end those that wait for them. */
enum { SHOW_FIGURES = 0x01, END_FIRST_KIND = 0x02, END_SECOND_KIND = 0x04 };

/* Which of the two kinds of figure a mark belongs to. */
enum { IN_A_GROUP = 0 };

/* Sets the state that a task goes on with and begins its pictures. */
static void begin_with(u8 state)
{
    u16 task = rd16(menu_task_slot);

    wr8(menu_task_state + task, state);
    (void)MenuPicturesBegin(task);
}

/* Starts the task of a character's figure and gives it his number and his pictures. */
static u16 start_figure(u16 routine, u8 who)
{
    enum { TASK_GROUP = 2 };
    u16 task = MenuTaskStart(TASK_GROUP, routine).x;

    wr8(menu_task_own + task, who);
    MenuFigureOfCharacter(who, task);
    return task;
}

/*
 * @routine C3:7683 MenuFiguresUpper
 * WHAT IT DOES: Starts the figures of the characters in no group.
 * HOW: One task for each place taken; the sixteen places' X and Y are at C3:76CA and C3:76DA.
 * WAITS: no.
 * Entry: the list at $7E:9D89. Exit: nothing.
 */
void MenuFiguresUpper(void)
{
    enum { PLACES = 0x10 };
    u16 place = rd16(zero_word);

    do {
        u8 who = rd8(menu_list_entries + place);

        if (!(who & NOBODY)) {
            u16 task = start_figure(at_MenuFigureUpperTask, who);

            wr8(menu_task_across + task, rd8(group_pool_figures_x + place));
            wr8(menu_task_down + task, rd8(group_pool_figures_y + place));
            wr8(menu_task_across + 1 + task, 0);
            wr8(menu_task_down + 1 + task, 0);
            wr8(menu_task_animation_bank + task, PICTURES_BANK);
        }
        place++;
    } while (place != PLACES);
}

/*
 * @routine C3:7853 MenuFiguresGroups
 * WHAT IT DOES: Starts the figures of the characters in the groups.
 * HOW: Each group stands 80 dots right of the one before; at $E4 is where it begins, for the
 * first one -80 times the group shown first. The four places of a group are at C3:78E3
 * and C3:78E7. $F3 points at the group's members, $E6 counts the groups.
 * WAITS: for the part of a line outside the picture, before the multiplication.
 * Entry: the ordered lists from $7E:9DC1 on, number of groups at $0201. Exit: nothing.
 */
void MenuFiguresGroups(void)
{
    enum { MEMBERS = 4, LIST_BYTES = 0x10, GROUP_WIDTH = 0x50, MINUS_WIDTH = 0xB0 };
    enum { OUTSIDE_PICTURE = 0x40 };

    wr8(menu_scratch_row, rd8(menu_operand) & 0x07);
    wr16(menu_scratch_word_2, PTR(group_gathered + 8));
    wr8(menu_scratch_word_3, 0x7E);
    while (!(rd8(HVBJOY) & OUTSIDE_PICTURE)) {
    }
    wr8(M7A, rd8(menu_screen_value_1));
    wr8(M7A, 0);
    wr8(M7B, MINUS_WIDTH);
    wr8(M7B, MINUS_WIDTH);
    wr16(menu_scratch_byte_5, rd16(MPYL));
    do {
        u16 place = rd16(zero_word);

        do {
            u8 who = rd8(rd24(menu_scratch_word_2) + place);

            wr8(menu_scratch_word_3 + 1, who);
            if (!(who & NOBODY)) {
                u16 task = start_figure(at_MenuFigureGroupTask, who);
                u16 across = rd8(group_figures_x + place);

                wr16(menu_task_across + task, (u16)(across + rd16(menu_scratch_byte_5)));
                wr8(menu_task_down + task, rd8(group_figures_y + place));
                wr8(menu_task_down + 1 + task, 0);
                wr8(menu_task_animation_bank + task, PICTURES_BANK);
            }
            place++;
        } while (place != MEMBERS);
        wr16(menu_scratch_word_2, (u16)(rd16(menu_scratch_word_2) + LIST_BYTES));
        wr16(menu_scratch_byte_5, (u16)(rd16(menu_scratch_byte_5) + GROUP_WIDTH));
    } while (dec8(menu_scratch_row) != 0);
}

/*
 * @routine C3:78EB MenuFigureOfCharacter
 * WHAT IT DOES: Gives a task the pictures of a character's figure.
 * HOW: Takes the number of his picture from the second byte of his record.
 * WAITS: no.
 * Entry: A is the character, Y the task's slot. Exit: nothing.
 */
void MenuFigureOfCharacter(u16 a, u16 y)
{
    u16 record = rd16(character_record_addresses + W(HI(a), a << 1));

    (void)MenuFigurePictures(rd8(zero_word + 1 + record), y);
}

/*
 * @routine C3:78FA MenuFigurePictures
 * WHAT IT DOES: Gives a task the list of pictures of one figure.
 * HOW: The table at D8:E917. The original comes back with the data bank set to $7E.
 * WAITS: no.
 * Entry: A is the picture's number, Y the task's slot. Exit: carry is the number's top bit.
 */
bool MenuFigurePictures(u16 a, u16 y)
{
    wr16(menu_task_animation + y, rd16(figure_pictures + W(HI(a), a << 1)));
    return (a & 0x80) != 0;
}

/*
 * @routine C3:7A5F MenuFigureUpperTask
 * WHAT IT DOES: Task: the figure of a character in no group. Also used on another screen.
 * HOW: Jump table of two states.
 * WAITS: no.
 * Entry: A is twice the state. Exit: false when the task is finished.
 */
bool MenuFigureUpperTask(u16 a)
{
    return MenuFigureUpperStateTable(a);
}

/*
 * @routine C3:7A67 MenuFigureUpperBegin
 * WHAT IT DOES: First state of such a figure: takes its pictures, adds the mark for one who may
 * not be moved, and draws.
 * HOW: The original loads 1 to say which kind of mark it wants, but the call after that puts the
 * first picture's frame count in its place; as that is not 0 it does the same.
 * WAITS: no.
 * Entry: the task at $2D. Exit: as MenuFigureUpperDraw.
 */
bool MenuFigureUpperBegin(void)
{
    u16 task, frames;

    set8(ending_names_end, SHOW_FIGURES);
    task = rd16(menu_task_slot);
    (void)inc8(menu_task_state + task);
    frames = MenuPicturesBegin(task);
    MenuFigureLockMark(LO(frames));
    return MenuFigureUpperDraw();
}

/*
 * @routine C3:7A78 MenuFigureUpperDraw
 * WHAT IT DOES: Second state of such a figure: draws it while bit 0 of $47 is set.
 * HOW: Without the bit the task ends.
 * WAITS: no.
 * Entry: the task at $2D. Exit: false when the task is finished.
 */
bool MenuFigureUpperDraw(void)
{
    if (!(rd8(ending_names_end) & SHOW_FIGURES)) {
        return false;
    }
    (void)MenuTaskDraw();
    return true;
}

/*
 * @routine C3:7B42 MenuFigureGroupTask
 * WHAT IT DOES: Task: the figure of a character in a group, and the marks for a character's states.
 * HOW: Jump table of six states: 0 to 2 begin and go on with 3 to 5, which differ in
 * the bit of $47 that they watch.
 * WAITS: no.
 * Entry: A is twice the state. Exit: false when the task is finished.
 */
bool MenuFigureGroupTask(u16 a)
{
    return MenuFigureGroupStateTable(a);
}

/*
 * @routine C3:7B52 MenuFigureGroupBegin
 * WHAT IT DOES: First state of a figure in a group: takes its pictures, adds the mark for one
 * who may not be moved, and draws.
 * HOW: Sets bit 0 of $47 and goes on with state 3.
 * WAITS: no.
 * Entry: the task at $2D. Exit: as MenuFigureGroupDraw.
 */
bool MenuFigureGroupBegin(void)
{
    enum { DRAWS = 3 };

    set8(ending_names_end, SHOW_FIGURES);
    begin_with(DRAWS);
    MenuFigureLockMark(IN_A_GROUP);
    return MenuFigureGroupDraw();
}

/*
 * @routine C3:7B66 MenuFigureBeginSecond
 * WHAT IT DOES: The beginning for a picture that lasts until bit 1 of $47 is set.
 * HOW: Goes on with state 4.
 * WAITS: no.
 * Entry: the task at $2D. Exit: as MenuFigureUntilBit1.
 */
bool MenuFigureBeginSecond(void)
{
    enum { UNTIL_BIT_1 = 4 };

    begin_with(UNTIL_BIT_1);
    return MenuFigureUntilBit1();
}

/*
 * @routine C3:7B72 MenuFigureBeginThird
 * WHAT IT DOES: The beginning for a picture that lasts until bit 2 of $47 is set.
 * HOW: Goes on with state 5.
 * WAITS: no.
 * Entry: the task at $2D. Exit: as MenuFigureUntilBit2.
 */
bool MenuFigureBeginThird(void)
{
    enum { UNTIL_BIT_2 = 5 };

    begin_with(UNTIL_BIT_2);
    return MenuFigureUntilBit2();
}

/*
 * @routine C3:7B7E MenuFigureGroupDraw
 * WHAT IT DOES: Draws a figure in a group while bit 0 of $47 is set.
 * HOW: Without the bit the task ends.
 * WAITS: no.
 * Entry: the task at $2D. Exit: false when the task is finished.
 */
bool MenuFigureGroupDraw(void)
{
    if (!(rd8(ending_names_end) & SHOW_FIGURES)) {
        return false;
    }
    (void)MenuTaskDraw();
    return true;
}

/*
 * @routine C3:7B8D MenuFigureUntilBit1
 * WHAT IT DOES: Draws a picture until bit 1 of $47 is set; then draws it once more and ends.
 * HOW: The two ways differ only in the answer to the task loop.
 * WAITS: no.
 * Entry: the task at $2D. Exit: false when the task is finished.
 */
bool MenuFigureUntilBit1(void)
{
    if (!(rd8(ending_names_end) & END_FIRST_KIND)) {
        return MenuFigureDrawAndStay();
    }
    (void)MenuTaskDraw();
    return false;
}

/*
 * @routine C3:7B9A MenuFigureDrawAndStay
 * WHAT IT DOES: Draws a picture and keeps its task.
 * HOW: The common end of the routines before and after it.
 * WAITS: no.
 * Entry: the task at $2D. Exit: true.
 */
bool MenuFigureDrawAndStay(void)
{
    (void)MenuTaskDraw();
    return true;
}

/*
 * @routine C3:7BA1 MenuFigureUntilBit2
 * WHAT IT DOES: Draws a picture until bit 2 of $47 is set; then draws it once more and ends.
 * HOW: As the one for bit 1.
 * WAITS: no.
 * Entry: the task at $2D. Exit: false when the task is finished.
 */
bool MenuFigureUntilBit2(void)
{
    if (!(rd8(ending_names_end) & END_SECOND_KIND)) {
        return MenuFigureDrawAndStay();
    }
    (void)MenuTaskDraw();
    return false;
}

/*
 * @routine C3:7BAE MenuFigureLockMark
 * WHAT IT DOES: On the group screen: puts a mark over the figure of a character who may not be moved.
 * HOW: Only in menu mode 4, and only if the character's bit is set in the word at $0202. The
 * mark is a task of its own in group 3, of the same kind as the figure and at its place; its character
 * is $FF, so that it does not get a mark itself. $374A has the slot of the figure that started it.
 * WAITS: no.
 * Entry: A is 0 for a figure in a group, anything else for one in none; its task at $2D. Exit:
 * nothing.
 */
void MenuFigureLockMark(u8 a)
{
    enum { MODE_GROUPS = 4, TASK_GROUP = 3, NO_CHARACTER = 0xFF, MARK_PICTURES = VER(0xEBA9, 0xEC33) };
    u16 locked, mark, figure;
    u8 who;

    wr8(menu_scratch_row, a);
    if (rd8(menu_request) != MODE_GROUPS) {
        return;
    }
    who = rd8(menu_task_own + rd16(menu_task_slot));
    if (who & NOBODY) {
        return;
    }
    wr16(menu_scratch_address_1, rd16(party_character_bits + (u32)(who << 1)));
    locked = rd16(menu_operand_second);
    locked &= rd16(menu_scratch_address_1);
    if (locked == 0) {
        return;
    }
    if (rd8(menu_scratch_row) == IN_A_GROUP) {
        mark = MenuTaskStart(TASK_GROUP, at_MenuFigureGroupTask).x;
    } else {
        mark = MenuTaskStart(TASK_GROUP, at_MenuFigureUpperTask).x;
    }
    wr8(menu_task_own + mark, NO_CHARACTER);
    figure = rd16(menu_task_started_by + mark);
    wr16(menu_task_across + mark, rd16(menu_task_across + figure));
    wr16(menu_task_down + mark, rd16(menu_task_down + figure));
    wr16(menu_task_animation + mark, MARK_PICTURES);
    wr8(menu_task_animation_bank + mark, PICTURES_BANK);
}
