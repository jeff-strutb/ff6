/* The settings' screen that puts each member's four battle commands in another order. */
#include "ff6.h"

/* Buttons: $08 pressed or repeating, $09 pressed. */
enum { BUTTON_A = 0x80, BUTTON_B = 0x80, BUTTON_START = 0x10 };
enum {
    STEP_FADE_OUT = 0x00,
    STEP_FADE_IN = 0x01,
    STEP_CONFIG_OPEN = 0x0D,
    STEP_CHOOSE_MEMBER = 0x48,
    STEP_CHOOSE_FIRST = 0x62,
    STEP_CHOOSE_SECOND = 0x63
};
enum { HEADING = 4, NOBODY = 0x80, GOGO = 0x0C };

/*
 * @routine C3:42C2 MenuStepArrangeOpen
 * WHAT IT DOES: Step $47 of the menu loop: opens the screen that arranges the commands.
 * HOW: Screen off, everything drawn, the text spacing effect, the hand laid out, placed and
 * started, then the fade in with step $48 after it.
 * WAITS: for a vertical blank.
 * Entry: nothing. Exit: nothing.
 */
void MenuStepArrangeOpen(void)
{
    MenuScreenOff();
    MenuArrangeDraw();
    MenuArrangeLineSpacing();
    MenuArrangeHandLayout();
    MenuArrangeHandPlace();
    (void)MenuHandTaskStart();
    wr8(menu_step, STEP_FADE_IN);
    wr8(menu_step_next, STEP_CHOOSE_MEMBER);
    MenuScreenOn();
}

/* A was pressed on the heading: all four members get the commands they came with. */
static void arrange_all_as_before(void)
{
    bool c;

    MenuSoundChosen();
    MenuAskLayer3();
    c = MenuArrangeResetFirst(true);    /* the carry of the compare with 4 */
    c = MenuArrangeResetSecond(c);
    (void)MenuArrangeResetThird(c);
    MenuArrangeResetFourth();
}

/*
 * @routine C3:42DF MenuStepArrangeMember
 * WHAT IT DOES: Step $48 of the menu loop: a member is chosen. A on a member goes on to his
 * commands, on the heading it gives all members back the commands they came with, on an empty
 * place it buzzes. B or Start goes back to the settings.
 * HOW: The row the hand stood in is kept at $5E, the member at $64. After the buzz B and Start
 * are still looked at.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuStepArrangeMember(void)
{
    MenuArrangeHandMove();
    if (rd8(menu_buttons_new) & BUTTON_A) {
        u8 place = rd8(menu_hand_number);

        if (place == HEADING) {
            arrange_all_as_before();
            return;
        }
        if (!(rd8(DP(menu_party_members, place)) & NOBODY)) {
            MenuSoundChosen();
            wr8(menu_member_row_kept, rd8(menu_hand_row));
            wr8(menu_number_kept, rd8(menu_hand_number));
            MenuArrangeCommandHandLayout();
            MenuArrangeCommandHandPlace();
            wr8(menu_step, STEP_CHOOSE_FIRST);
            return;
        }
        MenuSoundWrong();
        MenuFlickerStart();
    }
    if ((rd8(menu_buttons_new + 1) & BUTTON_START) || (rd8(menu_buttons_new + 1) & BUTTON_B)) {
        MenuSoundHandAlways();
        wr8(menu_step_next, STEP_CONFIG_OPEN);
        wr8(menu_step, STEP_FADE_OUT);
    }
}

/*
 * @routine C3:4338 MenuStepArrangeFirst
 * WHAT IT DOES: Step $62 of the menu loop: the first of two commands to change places is
 * chosen. B goes back to the choice of a member.
 * HOW: A keeps the command at $28, leaves a second hand there and puts the address of the
 * member's record at $67.
 * WAITS: no.
 * Entry: the member at $64. Exit: nothing.
 */
void MenuStepArrangeFirst(void)
{
    MenuArrangeCommandHandMove();
    if (rd8(menu_buttons_new) & BUTTON_A) {
        MenuSoundChosen();
        wr8(menu_chosen_number, rd8(menu_hand_number));
        MenuChosenHandStart();
        wr8(menu_step, STEP_CHOOSE_SECOND);
        wr16(menu_member_record, rd16(DP(menu_member_records, (u8)(rd8(menu_number_kept) << 1))));
        return;
    }
    if (rd8(menu_buttons_new + 1) & BUTTON_B) {
        MenuSoundHandAlways();
        MenuArrangeHandLayout();
        wr8(menu_hand_row, rd8(menu_member_row_kept));
        MenuArrangeHandPlace();
        wr8(menu_member_row_kept, rd8(menu_hand_row));
        wr8(menu_step, STEP_CHOOSE_MEMBER);
    }
}

/*
 * @routine C3:4376 MenuStepArrangeSecond
 * WHAT IT DOES: Step $63 of the menu loop: the second command is chosen, and the two change
 * places. B gives up the first choice.
 * HOW: The commands are bytes $16 to $19 of the member's record at $67. All four members are
 * drawn again after a change. Either way the second hand goes and step $62 comes back.
 * WAITS: no.
 * Entry: the member at $64, the first command at $28. Exit: nothing.
 */
void MenuStepArrangeSecond(void)
{
    enum { SECOND_HAND = 0x05 };

    MenuArrangeCommandHandMove();
    if (rd8(menu_buttons_new) & BUTTON_A) {
        u16 first, second;
        bool c;

        MenuSoundChosen();
        second = rd8(menu_hand_number);
        second = (u16)(second + rd16(menu_member_record));
        wr8(menu_scratch_byte_1, rd8(menu_send_first_from + second));
        first = rd8(menu_chosen_number);
        c = false;
        first = add16(first, rd16(menu_member_record), &c);
        wr8(menu_scratch_byte_2, rd8(menu_send_first_from + first));
        wr8(menu_send_first_from + first, rd8(menu_scratch_byte_1));
        wr8(menu_send_first_from + second, rd8(menu_scratch_byte_2));
        c = MenuArrangeDrawFirst(c);
        c = MenuArrangeDrawSecond(c);
        c = MenuArrangeDrawThird(c);
        (void)MenuArrangeDrawFourth(c);
        MenuAskLayer3();
    } else if (rd8(menu_buttons_new + 1) & BUTTON_B) {
        MenuSoundHandAlways();
    } else {
        return;
    }
    clear8(menu_hands_shown, SECOND_HAND);
    wr8(menu_step, STEP_CHOOSE_FIRST);
}

/*
 * @routine C3:43D0 MenuArrangeResetFirst
 * WHAT IT DOES: Gives the first member back the commands he came with and draws them.
 * HOW: Resets by the member's place, then goes on into the drawing.
 * WAITS: no.
 * Entry: carry. Exit: carry as the drawing leaves it.
 */
bool MenuArrangeResetFirst(bool c)
{
    return MenuArrangeDrawFirst(MenuArrangeResetCommands(rd16(zero_word), c));
}

/*
 * @routine C3:43D8 MenuArrangeResetSecond
 * WHAT IT DOES: The same for the second member.
 * HOW: As for the first.
 * WAITS: no.
 * Entry: carry. Exit: carry as the drawing leaves it.
 */
bool MenuArrangeResetSecond(bool c)
{
    return MenuArrangeDrawSecond(MenuArrangeResetCommands(2, c));
}

/*
 * @routine C3:43E1 MenuArrangeResetThird
 * WHAT IT DOES: The same for the third member.
 * HOW: As for the first.
 * WAITS: no.
 * Entry: carry. Exit: carry as the drawing leaves it.
 */
bool MenuArrangeResetThird(bool c)
{
    return MenuArrangeDrawThird(MenuArrangeResetCommands(4, c));
}

/*
 * @routine C3:43EA MenuArrangeResetFourth
 * WHAT IT DOES: The same for the fourth member.
 * HOW: As for the first; nobody looks at the carry any more.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuArrangeResetFourth(void)
{
    (void)MenuArrangeDrawFourth(MenuArrangeResetCommands(6, false));
}

/*
 * @routine C3:43F3 MenuArrangeResetCommands
 * WHAT IT DOES: Gives one member back the four commands he came into the game with. An empty
 * place is passed over, and so is Gogo, whose commands are the player's choice.
 * HOW: The table of the characters' beginnings at ED:7CA0 has 22 bytes to a character, the
 * commands from the third on. The machine multiplies.
 * WAITS: no.
 * Entry: X twice the member's place in the party; carry. Exit: carry set for characters from
 * Gogo on, as it was with nobody there.
 */
bool MenuArrangeResetCommands(u16 member, bool c)
{
    enum { START_BYTES = 0x16, COMMANDS = 4 };
    u16 record = rd16(DP(menu_member_records, member));
    u16 from, i;
    u8 character;

    if (record == 0) {
        return c;
    }
    character = rd8(zero_word + record);
    if (character == GOGO) {
        return true;
    }
    wr8(WRMPYA, character);
    wr8(WRMPYB, START_BYTES);
    from = rd16(RDMPYL);
    for (i = 0; i < COMMANDS; i++) {
        wr8(menu_send_first_from + record + i, rd8(character_starting_data + 2 + from + i));
    }
    return character > GOGO;
}

/*
 * @routine C3:442C MenuArrangeDraw
 * WHAT IT DOES: Draws the screen that arranges the commands: nine windows, the heading and the
 * four members with their commands.
 * HOW: Clears the maps, draws and sends the frames, writes the texts and sends both text maps.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuArrangeDraw(void)
{
    enum { WINDOWS = 9, HEADING_COLOUR = 0x30 };
    bool c = false;
    u16 i;

    (void)MenuClearLayer2();
    for (i = 0; i < WINDOWS; i++) {
        c = MenuWindowHere((u16)(VER(0x4490, 0x4571) + 4 * i)).c;
    }
    MenuSendLayer2();
    MenuClearLayer1();
    MenuClearLayer1Second();
    MenuClearLayer3();
    MenuClearLayer3Second();
    wr8(menu_text_attribute, HEADING_COLOUR);
#if JP
    c = MenuFrameTilesOrText(0x4FB3, c).c;
#else
    (void)MenuTextHere(0x4AF1);
#endif
    c = MenuArrangeDrawFirst(c);
    c = MenuArrangeDrawSecond(c);
    c = MenuArrangeDrawThird(c);
    (void)MenuArrangeDrawFourth(c);
    MenuSendLayer1();
    MenuSendLayer3();
}

/* One member of the screen: name, in the Japanese version what he is, and his four commands in
   a cross. All places are the same distance from the name's. */
static bool draw_member(u8 member, u32 record, u16 name_at, bool c)
{
    enum { NAME_COLOUR = 0x30, WHITE = 0x20 };
    enum { SECOND_LINE = 0x80, TOP = 0x1E, LEFT = 0x94, RIGHT = 0xA8, BOTTOM = 0x11E };

    BattleDoorEquipmentStats(member);
    wr16(menu_member_record, rd16(record));
    wr8(menu_text_attribute, NAME_COLOUR);
    (void)MenuNameDraw(name_at, c);
    wr8(menu_text_attribute, WHITE);
#if JP
    MenuCallingDraw((u16)(name_at + SECOND_LINE));
#else
    MenuCallingDrawNothing();
#endif
    MenuArrangeCommandTop((u16)(name_at + TOP));
    MenuArrangeCommandLeft((u16)(name_at + LEFT));
    MenuArrangeCommandRight((u16)(name_at + RIGHT));
    return MenuArrangeCommandBottom((u16)(name_at + BOTTOM));
}

/*
 * @routine C3:44B4 MenuArrangeDrawFirst
 * WHAT IT DOES: Draws the first member with his four commands, if there is one.
 * HOW: Has the battle code work out what his equipment does, since relics change some
 * commands, then writes the name and the commands of the record at $6D.
 * WAITS: no.
 * Entry: carry. Exit: carry as the last command leaves it, as it was with nobody there.
 */
bool MenuArrangeDrawFirst(bool c)
{
    u8 member = rd8(menu_party_members);

    if (member & NOBODY) {
        return c;
    }
    return draw_member(member, menu_member_records, VER(0x798F, 0x794F), c);
}

/*
 * @routine C3:44ED MenuArrangeDrawSecond
 * WHAT IT DOES: Draws the second member with his four commands, if there is one.
 * HOW: As the first, with the record at $6F.
 * WAITS: no.
 * Entry: carry. Exit: as for the first.
 */
bool MenuArrangeDrawSecond(bool c)
{
    u8 member = rd8(menu_party_members + 1);

    if (member & NOBODY) {
        return c;
    }
    return draw_member(member, menu_member_records + 2, VER(0x7B4F, 0x7B0F), c);
}

/*
 * @routine C3:4526 MenuArrangeDrawThird
 * WHAT IT DOES: Draws the third member with his four commands, if there is one.
 * HOW: As the first, with the record at $71.
 * WAITS: no.
 * Entry: carry. Exit: as for the first.
 */
bool MenuArrangeDrawThird(bool c)
{
    u8 member = rd8(menu_party_members + 2);

    if (member & NOBODY) {
        return c;
    }
    return draw_member(member, menu_member_records + 4, VER(0x7D0F, 0x7CCF), c);
}

/*
 * @routine C3:455F MenuArrangeDrawFourth
 * WHAT IT DOES: Draws the fourth member with his four commands, if there is one.
 * HOW: As the first, with the record at $73.
 * WAITS: no.
 * Entry: carry. Exit: as for the first.
 */
bool MenuArrangeDrawFourth(bool c)
{
    u8 member = rd8(menu_party_members + 3);

    if (member & NOBODY) {
        return c;
    }
    return draw_member(member, menu_member_records + 6, VER(0x7ECF, 0x7E8F), c);
}

/*
 * @routine C3:4598 MenuArrangeCommandTop
 * WHAT IT DOES: Writes a member's first command, at the top of the cross.
 * HOW: The place word starts a text at $7E:9E89; the command's name follows it.
 * WAITS: no.
 * Entry: Y the place in the tile map; the member's record at $67. Exit: nothing.
 */
void MenuArrangeCommandTop(u16 at)
{
    struct r_a16_y16 record = MenuTextBegin(at);

    (void)MenuCommandNameOfSlot(record.a, record.y);
}

/*
 * @routine C3:459E MenuArrangeCommandLeft
 * WHAT IT DOES: Writes a member's second command, at the left of the cross.
 * HOW: The same with the record's address one further on.
 * WAITS: no.
 * Entry: Y the place in the tile map; the member's record at $67. Exit: nothing.
 */
void MenuArrangeCommandLeft(u16 at)
{
    struct r_a16_y16 record = MenuTextBegin(at);

    (void)MenuCommandNameOfSlot(record.a, (u16)(record.y + 1));
}

/*
 * @routine C3:45A5 MenuArrangeCommandRight
 * WHAT IT DOES: Writes a member's third command, at the right of the cross.
 * HOW: The same with the record's address two further on.
 * WAITS: no.
 * Entry: Y the place in the tile map; the member's record at $67. Exit: nothing.
 */
void MenuArrangeCommandRight(u16 at)
{
    struct r_a16_y16 record = MenuTextBegin(at);

    (void)MenuCommandNameOfSlot(record.a, (u16)(record.y + 2));
}

/*
 * @routine C3:45AD MenuArrangeCommandBottom
 * WHAT IT DOES: Writes a member's fourth command, at the bottom of the cross.
 * HOW: The same with the record's address three further on.
 * WAITS: no.
 * Entry: Y the place in the tile map; the member's record at $67. Exit: carry as the name
 * writer leaves it.
 */
bool MenuArrangeCommandBottom(u16 at)
{
    struct r_a16_y16 record = MenuTextBegin(at);

    return MenuCommandNameOfSlot(record.a, (u16)(record.y + 3));
}

/*
 * @routine C3:466F MenuArrangeLineSpacing
 * WHAT IT DOES: Sets up the line by line effect that spreads the text lines of this screen.
 * HOW: Transfer channel 5 writes the third layer's scroll down from the table at C3:468E; the
 * channel's bit is added to those the vertical blank switches on.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuArrangeLineSpacing(void)
{
    enum { TWO_BYTES_ONE_PLACE = 0x02, TO_BG3VOFS = 0x12, CHANNEL_5 = 0x20 };

    wr8(DMAP5, TWO_BYTES_ONE_PLACE);
    wr8(BBAD5, TO_BG3VOFS);
    wr16(A1T5L, VER(0x468E, 0x476F));
    wr8(A1B5, 0xC3);
    wr8(DASB5, 0xC3);
    set8(menu_table_channels, CHANNEL_5);
}
