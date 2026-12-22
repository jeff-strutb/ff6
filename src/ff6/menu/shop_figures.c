/* The shop: the characters' figures under the goods, and the signs beside them. */
#include "ff6.h"

/*
 * All of these are tasks. A task's slot has its state at $3649, its list of pictures at $32C9 with
 * the bank at $35CA, and its place at $33CA and $344A. $34CA keeps the first list, from which the
 * others are reckoned, and $35C9 the character or his place in the line.
 */
enum { PICTURES_BANK = 0xD8, EVERYBODY = 14, NOBODY = 0xFF };

/* Bits of $47. */
enum { FIGURES_STAY = 0x01, FIGURES_STILL = 0x08 };

/*
 * @routine C3:C09A ShopStartFigures
 * WHAT IT DOES: Puts the figure of every character the party has under the goods.
 * HOW: Makes the line of characters and the list of those in the party, then starts a task for
 * each in group 2. The places are in two lists in this bank, seven to a row.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void ShopStartFigures(void)
{
    enum { GROUP = 2, END = 0x80 };
    u16 n, slot;
    u8 who;

    ShopLineUp();
    ShopListParty();
    for (n = 0; ; n++) {
        who = rd8(menu_second_list + n);
        if (who & END) {
            return;
        }
        slot = MenuTaskStart(GROUP, at_ShopFigureTask).x;
        wr8(menu_task_own + slot, who);
        wr16(menu_task_animation + slot, rd16(figure_pictures + (u8)(who << 1)));
        wr8(menu_task_across + slot, rd8(shop_figure_across + n));
        wr8(menu_task_down + slot, rd8(shop_figure_down + n));
        wr8(menu_task_across + 1 + slot, 0);
        wr8(menu_task_down + 1 + slot, 0);
        wr8(menu_task_animation_bank + slot, PICTURES_BANK);
    }
}

/*
 * @routine C3:C109 ShopLineUp
 * WHAT IT DOES: Makes the line of the characters who are to be shown.
 * HOW: Takes those of the sixteen records that the roster at $1EDC has and whose number is below
 * 14, writes the numbers at $7E:9E09 on, and ends the line with $FF.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void ShopLineUp(void)
{
    enum { RECORDS = 16 };
    u16 n, at, roster, bit, record;
    u8 who;

    wr16(WMADDL, PTR(menu_second_list));
    n = rd16(zero_word);
    do {
        at = (u16)(n << 1);
        roster = rd16(event_roster_first);
        bit = rd16(character_bits + at);
        if (roster & bit) {
            record = rd16(character_record_addresses + at);
            who = rd8(zero_word + record);
            if (who < EVERYBODY) {
                wr8(WMDATA, who);
            }
        }
        n++;
    } while (n != RECORDS);
    wr8(WMDATA, NOBODY);
}

/*
 * @routine C3:C141 ShopFigureTask
 * WHAT IT DOES: Task: the figure of one character.
 * HOW: Jump table of two states.
 * WAITS: as the state does.
 * Entry: A is twice the state. Exit: false ends the task, true keeps it.
 */
bool ShopFigureTask(u16 a)
{
    return ShopFigureStateTable(a);
}

/*
 * @routine C3:C149 ShopFigureBegin
 * WHAT IT DOES: First state of a figure: keeps its list of pictures, marks it if he is in the
 * party, and draws it.
 * HOW: Sets bit 0 of $47, which keeps the figures and the signs going, and moves on to the next
 * state. While bit 3 is set there are no marks.
 * WAITS: for the part of a line outside the picture.
 * Entry: the task at $2D. Exit: as ShopFigureDraw.
 */
bool ShopFigureBegin(void)
{
    u16 task, pictures;

    set8(ending_names_end, FIGURES_STAY);
    task = rd16(menu_task_slot);
    (void)inc8(menu_task_state + task);
    pictures = rd16(menu_task_animation + task);
    wr16(menu_task_bar_begin + task, pictures);
    (void)MenuPicturesBegin(task);
    if (!(rd8(ending_names_end) & FIGURES_STILL)) {
        ShopFigureMark();
    }
    return ShopFigureDraw();
}

/*
 * @routine C3:C16A ShopFigureDraw
 * WHAT IT DOES: Second state of a figure: he moves if he may wear the chosen one of the goods, and stands
 * still if not.
 * HOW: The list of pictures for moving is nine bytes behind the one for standing. The task ends
 * when bit 0 of $47 is cleared.
 * WAITS: for the part of a line outside the picture.
 * Entry: the task at $2D. Exit: false ends the task, true keeps it.
 */
bool ShopFigureDraw(void)
{
    enum { MOVING = 9 };
    u16 task, pictures;
    bool moves = false;

    if (!(rd8(ending_names_end) & FIGURES_STAY)) {
        return false;
    }
    task = rd16(menu_task_slot);
    if (!(rd8(ending_names_end) & FIGURES_STILL)) {
        moves = ShopMayWear(task);
    }
    task = rd16(menu_task_slot);
    pictures = rd16(menu_task_bar_begin + task);
    if (moves) {
        pictures = (u16)(pictures + MOVING);
    }
    wr16(menu_task_animation + task, pictures);
    (void)MenuTaskDraw();
    return true;
}

/*
 * @routine C3:C1CC ShopListParty
 * WHAT IT DOES: Lists the characters in the party's four places.
 * HOW: The records' addresses are at $6D on, 0 for none; the numbers go to $7E:9E01, $FF for none.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void ShopListParty(void)
{
    enum { PLACES = 4 };
    u16 at, record;
    u8 who;

    wr16(WMADDL, PTR(shop_party));
    at = rd16(zero_word);
    do {
        record = rd16(DP(menu_member_records, at));
        who = record != 0 ? rd8(zero_word + record) : NOBODY;
        wr8(WMDATA, who);
        at = (u16)(at + 2);
    } while (at != 2 * PLACES);
}

/*
 * @routine C3:C1F0 ShopFigureMark
 * WHAT IT DOES: Puts a mark over a figure whose character is in the party.
 * HOW: Looks for him in the four numbers at $7E:9E01 and starts a task in group 0 for each that
 * fits, two dots above the figure's own place, which it finds by the slot kept at $374A.
 * WAITS: no.
 * Entry: the figure's task at $2D. Exit: nothing.
 */
void ShopFigureMark(void)
{
    enum { PLACES = 4, ABOVE = 2, MARK = VER(0xEBA9, 0xEC33) };
    u16 n = rd16(zero_word);
    u16 task = rd16(menu_task_slot);
    u16 mark, figure, place;
    u8 mine, member;

    do {
        mine = rd8(menu_task_own + task);
        member = rd8(shop_party + n);
        if (mine == member) {
            mark = MenuTaskStart(0, at_MenuFigureGroupTask).x;
            wr8(menu_task_own + mark, 0);
            figure = rd16(menu_task_started_by + mark);
            place = rd16(menu_task_across + figure);
            wr16(menu_task_across + mark, place);
            place = rd16(menu_task_down + figure);
            wr16(menu_task_down + mark, (u16)(place - ABOVE));
            wr16(menu_task_animation + mark, MARK);
            wr8(menu_task_animation_bank + mark, PICTURES_BANK);
        }
        n++;
    } while (n != PLACES);
}

/*
 * @routine C3:C23B ShopStartSigns
 * WHAT IT DOES: Starts the signs that tell whether the chosen thing would make a character stronger.
 * HOW: Fourteen tasks in group 4, one for each place in the line; those without a character draw
 * nothing that the table of signs does not ask for.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void ShopStartSigns(void)
{
    enum { GROUP = 4 };
    u16 n;

    for (n = 0; n != EVERYBODY; n++) {
        u16 task = MenuTaskStart(GROUP, at_ShopSignTask).x;

        wr8(menu_task_own + task, LO(n));
    }
}

/*
 * @routine C3:C253 ShopSignTask
 * WHAT IT DOES: Task: the sign beside one character.
 * HOW: Jump table of two states.
 * WAITS: as the state does.
 * Entry: A is twice the state. Exit: false ends the task, true keeps it.
 */
bool ShopSignTask(u16 a)
{
    return ShopSignStateTable(a);
}

/*
 * @routine C3:C25B ShopSignBegin
 * WHAT IT DOES: First state of a sign: finds its place and goes on to draw it.
 * HOW: The places are in two lists in bank $D8, seven to a row.
 * WAITS: for the part of a line outside the picture.
 * Entry: the task at $2D, the place in the line in its slot. Exit: as ShopSignDraw.
 */
bool ShopSignBegin(void)
{
    enum { SIGNS = VER(0xEBCD, 0xEC57) };
    u16 task = rd16(menu_task_slot);
    u16 n;

    wr16(menu_task_animation + task, SIGNS);
    wr16(menu_task_bar_begin + task, SIGNS);
    (void)inc8(menu_task_state + task);
    wr8(menu_task_animation_bank + task, PICTURES_BANK);
    n = rd8(menu_task_own + task);
    wr8(menu_task_across + task, rd8(shop_sign_across + n));
    wr8(menu_task_down + task, rd8(shop_sign_down + n));
    (void)MenuPicturesBegin(rd16(menu_task_slot));
    return ShopSignDraw();
}

/*
 * @routine C3:C28B ShopSignDraw
 * WHAT IT DOES: Second state of a sign: draws the one that fits the chosen thing.
 * HOW: The four lists of pictures are twelve bytes apart: he wears it, it is better, worse, or the same.
 * With no sign nothing is drawn. The task ends when bit 0 of $47 is cleared.
 * WAITS: for the part of a line outside the picture.
 * Entry: the task at $2D. Exit: false ends the task, true keeps it.
 */
bool ShopSignDraw(void)
{
    enum { WEARS_IT = 1, IS_BETTER = 2, IS_THE_SAME = 4, SIGN_BYTES = 12 };
    struct r_a8_z sign;
    u16 task, first, offset;

    if (!(rd8(ending_names_end) & FIGURES_STAY)) {
        return false;
    }
    task = rd16(menu_task_slot);
    wr8(menu_scratch_byte_1, rd8(menu_task_own + task));
    sign = ShopSignFor();
    if (sign.z) {
        return true;
    }
    switch (sign.a) {
    case WEARS_IT:
        offset = 0;
        break;
    case IS_BETTER:
        offset = SIGN_BYTES;
        break;
    case IS_THE_SAME:
        offset = 3 * SIGN_BYTES;
        break;
    default:
        offset = 2 * SIGN_BYTES;
        break;
    }
    task = rd16(menu_task_slot);
    first = rd16(menu_task_bar_begin + task);
    wr16(menu_task_animation + task, (u16)(first + offset));
    (void)MenuTaskDraw();
    return true;
}
