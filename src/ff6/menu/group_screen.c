/* What stands on the group screen: windows, texts, and the portrait and vitals of who is under the hand. */
#include "ff6.h"

enum { TEXT_BLUE = 0x24, TEXT_WHITE = 0x20, THIS_BANK = 0xC3 };

static u8 hand_slot(bool *c)
{
    u8 slot = rd8(menu_hand_number);

    *c = false;
    slot = add8(slot, rd8(menu_list_first_row), c);
    return add8(slot, rd8(menu_list_page_rows), c);
}

/* The two tile text writer of the Japanese version takes a carry, which its first letter
   overwrites. */
static void print(u16 text)
{
#if JP
    (void)MenuFrameTilesOrText(text, false);
#else
    (void)MenuTextHere(text);
#endif
}

/*
 * @routine C3:7522 MenuGroupsDraw
 * WHAT IT DOES: Draws the group screen: windows, one more for each group, and the texts.
 * HOW: The frames go to layer 2 and are sent at once, then layer 3's map is cleared and sent,
 * then layer 1's map with the texts is built and sent.
 * WAITS: no; the screen is off.
 * Entry: number of groups at $0201. Exit: nothing.
 */
void MenuGroupsDraw(void)
{
    enum { WINDOW_TITLE = VER(0x75A0, 0x7D34), WINDOW_HEADING = VER(0x759C, 0x7D30) };
    enum { WINDOW_VITALS = VER(0x75A4, 0x7D38), WINDOW_POOL = VER(0x75A8, 0x7D3C) };
    enum { WINDOW_BACK = VER(0x7598, 0x7D2C), TEXT_LINEUP = VER(0x7AAE, 0x823D) };

    (void)MenuWindowHere(WINDOW_TITLE);
    (void)MenuWindowHere(WINDOW_HEADING);
    (void)MenuWindowHere(WINDOW_VITALS);
    (void)MenuWindowHere(WINDOW_POOL);
    (void)MenuWindowHere(WINDOW_BACK);
    MenuGroupsWindows();
    MenuSendLayer2();
    MenuGroupsClearLayer3();
    MenuSendLayer3();
    MenuClearLayer1();
    wr8(menu_text_attribute, TEXT_BLUE);
    print(TEXT_LINEUP);
    (void)MenuGroupsTitle();
    MenuSendLayer1();
}

/*
 * @routine C3:755F MenuGroupsClearLayer3
 * WHAT IT DOES: Clears the first screen of layer 3's tile map.
 * HOW: A jump to the common routine.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuGroupsClearLayer3(void)
{
    MenuClearLayer3();
}

/*
 * @routine C3:7562 MenuGroupsTitle
 * WHAT IT DOES: Writes how many groups are to be formed.
 * HOW: The text, then the number put into the gap in it.
 * WAITS: no.
 * Entry: number of groups at $0201. Exit: carry as MenuGroupsNumber.
 */
bool MenuGroupsTitle(void)
{
    enum { TEXT_FORM = VER(0x7A95, 0x8229), NUMBER_PLACE = VER(0x3927, 0x3929) };

    wr8(menu_text_attribute, TEXT_WHITE);
    print(TEXT_FORM);
    return MenuGroupsNumber(NUMBER_PLACE);
}

/*
 * @routine C3:7572 MenuGroupsWindows
 * WHAT IT DOES: Draws the windows of the groups, as many as there are.
 * HOW: Jump table by the number of groups, 1 to 3; the entry for 0 holds no address.
 * WAITS: no.
 * Entry: number of groups at $0201. Exit: nothing.
 */
void MenuGroupsWindows(void)
{
    MenuGroupsWindowTable((u8)((rd8(menu_operand) & 0x7F) << 1));
}

/*
 * @routine C3:7585 MenuGroupsWindowThird
 * WHAT IT DOES: Draws the third group's window, then the two others.
 * HOW: Runs on into the next routine.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuGroupsWindowThird(void)
{
    (void)MenuWindowHere(VER(0x75B4, 0x7D48));
    MenuGroupsWindowSecond();
}

/*
 * @routine C3:758B MenuGroupsWindowSecond
 * WHAT IT DOES: Draws the second group's window, then the first.
 * HOW: Runs on into the next routine.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuGroupsWindowSecond(void)
{
    (void)MenuWindowHere(VER(0x75B0, 0x7D44));
    MenuGroupsWindowFirst();
}

/*
 * @routine C3:7591 MenuGroupsWindowFirst
 * WHAT IT DOES: Draws the first group's window.
 * HOW: Window description in this bank.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuGroupsWindowFirst(void)
{
    (void)MenuWindowHere(VER(0x75AC, 0x7D40));
}

/*
 * @routine C3:75B8 MenuGroupsShowMember
 * WHAT IT DOES: Shows portrait, name and vitals of whoever is under the hand; done every frame.
 * HOW: Bits 1 and 2 of $47 are set again, the portrait is asked for with its colours, and the
 * texts are written.
 * WAITS: no.
 * Entry: the hand's place. Exit: nothing.
 */
void MenuGroupsShowMember(void)
{
    set8(ending_names_end, 0x06);
    MenuGroupAskPortrait();
    MenuGroupPortraitColours();
    (void)MenuGroupsVitals();
}

/*
 * @routine C3:75C5 MenuGroupsScrollTable
 * WHAT IT DOES: Sets the table that spreads the lines of the vitals a little apart.
 * HOW: HDMA channel 5 writes layer 1's vertical scroll from the table at C3:75E4.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuGroupsScrollTable(void)
{
    enum { ONE_REGISTER_TWICE = 0x02, TO_BG1VOFS = 0x0E, CHANNEL_5 = 0x20 };

    wr8(DMAP5, ONE_REGISTER_TWICE);
    wr8(BBAD5, TO_BG1VOFS);
    wr16(A1T5L, VER(0x75E4, 0x7D78));
    wr8(A1B5, THIS_BANK);
    wr8(DASB5, THIS_BANK);
    set8(menu_table_channels, CHANNEL_5);
}

/*
 * @routine C3:75F7 MenuGroupsNumber
 * WHAT IT DOES: Writes the number of groups as one digit.
 * HOW: Puts a text together at $F7: the place, the digit, the end.
 * WAITS: no.
 * Entry: X is the place in the tile map. Exit: carry clear.
 */
bool MenuGroupsNumber(u16 x)
{
    enum { DIGIT_0 = VER(0xB4, 0x53) };

    wr8(menu_digits + 2, (u8)((rd8(menu_operand) & 0x07) + DIGIT_0));
    wr8(menu_digits + 3, 0);
    wr16(menu_digits, x);
    wr16(menu_scratch_address_1, PTR(menu_digits));
    wr8(menu_scratch_bank_1, 0);
    (void)MenuText();
    return false;
}

/*
 * @routine C3:793F MenuGroupsPortrait
 * WHAT IT DOES: Starts the portrait on the group screen and sends its picture at once.
 * HOW: Starts the task and puts it at line $2F. The send request it carries out first is the one
 * left at $19 to $1F; then the portrait under the hand is asked for.
 * WAITS: no; the screen is off.
 * Entry: nothing. Exit: nothing.
 */
void MenuGroupsPortrait(void)
{
    enum { LINE = 0x2F };
    u16 task;

    wr8(menu_chosen_number, 0);
    task = MenuGroupsPortraitStart();
    wr8(menu_task_down + task, LINE);
    MenuSendVideoSecond();
    MenuGroupAskPortrait();
    MenuGroupPortraitColours();
}

/*
 * @routine C3:7953 MenuGroupsVitals
 * WHAT IT DOES: Writes name, level, hit and magic points, esper and states of the character
 * under the hand. For a place with nobody in it the lines are only cleared.
 * HOW: Notes the character at $C9 and his record at $67, which the text routines use; $48 is
 * the state in which the state marks' tasks begin.
 * WAITS: no.
 * Entry: the hand's place. Exit: carry as the last routine leaves it.
 */
bool MenuGroupsVitals(void)
{
    enum { LABELS = VER(0x79C9, 0x815D), LABEL_BYTES = 6 };
    enum { SLASH_FIRST = VER(0x79DE, 0x8172), SLASH_SECOND = VER(0x79E2, 0x8176) };
    enum { NUMBER_PLACES = VER(0x79E6, 0x817A), STATES_PLACE = 0x3048 };
    bool c;
    u8 who;

    MenuGroupsClearVitals();
    who = rd8(menu_list_entries + hand_slot(&c));
    if (who & 0x80) {
        return c;
    }
    wr8(ending_ground_sine, who);
    wr16(menu_member_record, rd16(character_record_addresses + (u8)(who << 1)));
    wr8(menu_text_attribute, TEXT_BLUE);
    (void)MenuTextList(LABELS, LABEL_BYTES);
    wr8(menu_ailment_state, 1);
    MenuAilmentsDraw(STATES_PLACE, VER(0x3A5B, 0x3A1B));
    (void)MenuNameDraw(VER(0x3ADB, 0x3A9B), false);    /* the first letter overwrites the carry */
    (void)MenuEsperNameDraw(VER(0x3B5B, 0x3B1B));
    (void)MenuTextHere(SLASH_FIRST);
    (void)MenuTextHere(SLASH_SECOND);
    return MenuVitals(NUMBER_PLACES);
}

/*
 * @routine C3:79AC MenuGroupsClearVitals
 * WHAT IT DOES: Clears the lines of layer 1's tile map where the vitals stand.
 * HOW: $180 bytes from line 7 on.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuGroupsClearVitals(void)
{
    enum { FROM = 0x01C0, BYTES = 0x0180 };
    u16 blank = rd16(zero_word);
    u16 at;

    for (at = FROM; at != FROM + BYTES; at = (u16)(at + 2)) {
        wr16(menu_layer1_map + at, blank);
    }
}

/*
 * @routine C3:7AE5 MenuGroupsPortraitStart
 * WHAT IT DOES: Starts the task that draws the portrait on the group screen.
 * HOW: The portrait task in group 3, 26 dots from the left edge. The task's slot is noted at $60
 * as the first member's.
 * WAITS: no.
 * Entry: which picture list at $28. Exit: X is the task's slot.
 */
u16 MenuGroupsPortraitStart(void)
{
    enum { TASK_GROUP = 3, LEFT = 0x001A };
    u16 task = MenuTaskStart(TASK_GROUP, at_MenuPortraitTask).x;

    wr8(menu_portrait_slots, LO(task));
    wr16(menu_task_across + task, LEFT);
    MenuPortraitPictures(rd8(menu_chosen_number), task);
    wr8(menu_task_down + 1 + task, 0);
    (void)MenuPicturesBegin(task);
    return task;
}

/*
 * @routine C3:7B0E MenuPortraitPictures
 * WHAT IT DOES: Gives a portrait's task its list of pictures.
 * HOW: The table at C3:0AE9 has one list for each of the four places in the party.
 * WAITS: no.
 * Entry: A is the place, X the task's slot. Exit: nothing.
 */
void MenuPortraitPictures(u16 a, u16 x)
{
    wr16(menu_task_animation + x, rd16(menu_portrait_pictures + W(HI(a), a << 1)));
    wr8(menu_task_animation_bank + x, THIS_BANK);
}
