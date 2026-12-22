/* What is drawn with sprites on the status screen: the portrait and the signs of what ails someone. */
#include "ff6.h"

enum { GROUP = 3, BLANK = 0xFF, NAME_AT = 0x9E8B, STATE_LETTERS = 8 };

/*
 * @routine C3:61A2 MenuStatusPortraitChange
 * WHAT IT DOES: Sends the portrait on the status screen away and starts the one of the member now
 * chosen.
 * HOW: The old task ends itself when it finds $FF in its byte at $35C9.
 * WAITS: no.
 * Entry: the old portrait's task at $60, the member's place in the party at $28. Exit: nothing.
 */
void MenuStatusPortraitChange(void)
{
    enum { GO_AWAY = 0xFF };
    u16 task = rd8(menu_portrait_slots);

    wr8(menu_task_own + task, GO_AWAY);
    MenuStatusPortraitStart();
}

/*
 * @routine C3:61AC MenuStatusPortraitStart
 * WHAT IT DOES: Starts the portrait of the chosen member, set further right if he fights in the back.
 * HOW: A task, then its place and picture.
 * WAITS: no.
 * Entry: the member's place in the party at $28. Exit: nothing.
 */
void MenuStatusPortraitStart(void)
{
    MenuStatusPortraitPlace(MenuStatusPortraitTask());
}

/*
 * @routine C3:61B2 MenuEquipPortraitStart
 * WHAT IT DOES: Starts the portrait of the chosen member at a fixed place on the right.
 * HOW: 200 dots across, 48 down, whatever his row is.
 * WAITS: no.
 * Entry: the member's place in the party at $28. Exit: nothing.
 */
void MenuEquipPortraitStart(void)
{
    u16 task = MenuStatusPortraitTask();
    u16 member;

    wr16(menu_task_across + task, 200);
    member = rd8(menu_chosen_number);
#if JP
    (void)MenuStatusPortraitPicture(member, task, member);
#else
    (void)MenuPortraitPicture(member, task, member);
    wr16(menu_task_down + task, 48);
    (void)MenuPicturesBegin(task);
#endif
}

/*
 * @routine C3:61DA MenuStatusPortraitTask
 * WHAT IT DOES: Starts a portrait's task and remembers it at $60.
 * HOW: Group 3.
 * WAITS: no.
 * Entry: nothing. Exit: X is the task.
 */
u16 MenuStatusPortraitTask(void)
{
    u16 task = MenuTaskStart(GROUP, at_MenuPortraitTask).x;

    wr8(menu_portrait_slots, LO(task));
    return task;
}

/*
 * @routine C3:61E6 MenuStatusPortraitPlace
 * WHAT IT DOES: Gives a portrait's task the place and picture of the chosen member.
 * HOW: Place across by his row, then the picture.
 * WAITS: no.
 * Entry: X is the task, the member's place in the party at $28. Exit: nothing.
 */
void MenuStatusPortraitPlace(u16 x)
{
    u16 member = rd8(menu_chosen_number);

    (void)MenuPortraitRowPlace(x, member);
    member = rd8(menu_chosen_number);
    (void)MenuStatusPortraitPicture(member, x, member);
}

/*
 * @routine C3:61FB MenuStatusPortraitPicture
 * WHAT IT DOES: Gives a portrait's task its picture and its place down.
 * HOW: 56 dots down in the US version, 48 in the Japanese one.
 * WAITS: no.
 * Entry: A's high byte 0, X the task, Y the member. Exit: carry clear.
 */
bool MenuStatusPortraitPicture(u16 a, u16 x, u16 y)
{
    bool c = MenuPortraitPicture(a, x, y);

    wr16(menu_task_down + x, VER(56, 48));
    (void)MenuPicturesBegin(x);
    return c;
}

/*
 * @routine C3:625B MenuStatusAilments
 * WHAT IT DOES: Shows beside a character's name what ails him: a sign for each lasting state, or a
 * word instead if he has fallen.
 * HOW: Seven bits are put together at $E1: float from record + $15, then petrify, imp, vanish and,
 * moved up by one, bits 2 to 0 of record + $14. Each one that is set starts a task with its picture
 * from D8:EC25, 10 dots right of the last. The place of the word is blanked.
 * WAITS: no.
 * Entry: the character's record at $67. Exit: nothing.
 */
void MenuStatusAilments(void)
{
    enum { FALLEN = 0x80, FLOAT = 0x80, SIGNS = 7, SIGN_WIDTH = 10, ACROSS = 0x50, DOWN = VER(0x20, 0x10) };
    enum { COLOUR_FALLEN = 0x28, COLOUR_PLAIN = 0x20 };
    u16 record, i;
    u8 states, more;

    wr16(menu_scratch_address_1, W(DOWN, ACROSS));
    record = MenuTextBegin(VER(0x399D, 0x38DD)).y;
    states = rd8(menu_send_first_to + record);
    if (states & FALLEN) {
        wr16(WMADDL, NAME_AT);
        i = rd16(zero_word);
        do {
            wr8(WMDATA, rd8(text_dead + i));
            i++;
        } while (i != STATE_LETTERS);
        wr8(WMDATA, 0);
        wr8(menu_text_attribute, COLOUR_FALLEN);
        (void)MenuBuiltText(true);
        return;
    }

    wr8(menu_scratch_byte_2, states & 0x70);
    wr8(menu_scratch_byte_3, (u8)((rd8(menu_send_first_to + record) & 0x07) << 1));
    states = rd8(menu_send_first_to + 1 + record) & FLOAT;
    states |= rd8(menu_scratch_byte_2);
    states |= rd8(menu_scratch_byte_3);
    wr8(menu_scratch_byte_2, states);
    if (states != 0) {
        wr8(menu_scratch_word_1, 0);
        wr8(menu_scratch_word_1 + 1, 0);
        for (i = 0; i < SIGNS; i++) {
            if (states & 0x80) {
                u16 task = MenuTaskStart(GROUP, at_MenuFigureGroupTask).x;

                wr8(menu_task_look + task, 1);
                wr8(menu_task_state + task, 0);
                wr16(menu_task_animation + task, rd16(ailment_pictures + rd16(menu_scratch_word_1)));
                wr8(menu_task_across + task, rd8(menu_scratch_address_1));
                wr8(menu_task_down + task, rd8(menu_scratch_address_1 + 1));
                wr8(menu_task_across + 1 + task, 0);
                wr8(menu_task_down + 1 + task, 0);
                wr8(menu_task_animation_bank + task, BANK(ailment_pictures));
                more = rd8(menu_scratch_address_1);
                wr8(menu_scratch_address_1, (u8)(more + SIGN_WIDTH));
            }
            states = (u8)(states << 1);
            (void)inc8(menu_scratch_word_1);
            (void)inc8(menu_scratch_word_1);
        }
        wr8(menu_text_attribute, COLOUR_PLAIN);
    }
    (void)MenuBuiltText(MenuStatusWordBlank());
}

/*
 * @routine C3:6306 MenuStatusWordBlank
 * WHAT IT DOES: Puts eight blanks into the text at $7E:9E8B, where the word for a fallen character
 * would stand.
 * HOW: Through the work RAM port; the text's place is set already.
 * WAITS: no.
 * Entry: nothing. Exit: carry set.
 */
bool MenuStatusWordBlank(void)
{
    u16 i;

    wr16(WMADDL, NAME_AT);
    i = rd16(zero_word);
    do {
        wr8(WMDATA, BLANK);
        i++;
    } while (i != STATE_LETTERS);
    wr8(WMDATA, 0);
    return true;
}

/*
 * @routine C3:638E MenuLookPortraitPlace
 * WHAT IT DOES: Puts the portrait of a character who is not in the party where his row has it.
 * HOW: Bit 5 of his byte at $1850 is the back row: 26 dots across instead of 14.
 * WAITS: no.
 * Entry: X is the task, Y the character. Exit: nothing.
 */
void MenuLookPortraitPlace(u16 x, u16 y)
{
    enum { BACK_ROW = 0x20 };

    wr16(menu_task_across + x, (rd8(character_flags + y) & BACK_ROW) ? 26 : 14);
}
