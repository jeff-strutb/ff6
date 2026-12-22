/* The status screen: its windows and words, a character's figures, and the look at someone who is
   being put into a party. */
#include "ff6.h"

enum { COLOUR_PLAIN = 0x20, COLOUR_GREY = 0x24, COLOUR_TITLE = 0x2C };

/* A number up to 255, three digits wide. */
static bool write_byte_number(u8 value, u16 place)
{
    (void)MenuNumberByte(value);
    return MenuDigitsThree(place);
}

/*
 * @routine C3:5D05 MenuStatusDraw
 * WHAT IT DOES: Draws the whole status screen of the chosen member and starts his portrait.
 * HOW: Windows, the choice of commands, words, figures, then all maps to video memory.
 * WAITS: no; the screen is off.
 * Entry: the member's place in the party at $28. Exit: nothing.
 */
void MenuStatusDraw(void)
{
    MenuStatusWindows();
    MenuCommandChoiceDraw();
    MenuStatusWords();
    MenuStatusMember();
    MenuStatusSend();
    MenuStatusPortraitStart();
}

/*
 * @routine C3:5D17 MenuStatusWindows
 * WHAT IT DOES: Empties the maps the status screen uses and draws its three windows.
 * HOW: One screen of layer 1, the fourth of layer 1, four of layer 3; the windows are on layer 2.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuStatusWindows(void)
{
    MenuClearLayer1();
    MenuClearLayer1Fourth();
    MenuClearLayer3();
    MenuClearLayer3Second();
    (void)MenuClearLayer3Third();
    MenuClearLayer3Fourth();
    (void)MenuWindowHere(VER(0x5F81, 0x65D7));
    (void)MenuWindowHere(VER(0x5F79, 0x65CF));
    (void)MenuWindowHere(VER(0x5F7D, 0x65D3));
}

/*
 * @routine C3:5D3C MenuStatusWords
 * WHAT IT DOES: Writes all the fixed words of the status screen.
 * HOW: The plain and grey ones, then the titles.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuStatusWords(void)
{
    MenuStatusWordsPlain();
    MenuStatusWordsTitles();
}

/*
 * @routine C3:5D41 MenuStatusWordsPlain
 * WHAT IT DOES: Writes the small words of the status screen: four in the plain colour, three in
 * the second one.
 * HOW: Two lists of texts.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuStatusWordsPlain(void)
{
    wr8(menu_text_attribute, COLOUR_PLAIN);
    (void)MenuTextList(VER(0x645B, 0x6A9E), 4 * 2);
    wr8(menu_text_attribute, COLOUR_GREY);
    (void)MenuTextList(VER(0x6455, 0x6A98), 3 * 2);
}

/*
 * @routine C3:5D5C MenuStatusWordsTitles
 * WHAT IT DOES: Writes the names of the figures on the status screen.
 * HOW: Two lists of texts; the Japanese version's second one has voicing marks above the letters.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuStatusWordsTitles(void)
{
    wr8(menu_text_attribute, COLOUR_TITLE);
    (void)MenuTextList(VER(0x6437, 0x6A80), VER(15, 12) * 2);
    wr8(menu_text_attribute, COLOUR_TITLE);
#if JP
    (void)MenuTextListTall(0x6AA6, 6 * 2);
#else
    (void)MenuTextList(0x6463, 6 * 2);
#endif
}

/*
 * @routine C3:5D77 MenuStatusSend
 * WHAT IT DOES: Sends the status screen's maps to video memory at once.
 * HOW: Two screens of layer 2, two of layer 1, four of layer 3.
 * WAITS: no; the screen is off.
 * Entry: nothing. Exit: nothing.
 */
void MenuStatusSend(void)
{
    MenuSendLayer2();
    MenuSendLayer1();
    MenuSendLayer3();
    MenuSendLayer3Third();
}

/*
 * @routine C3:5D83 MenuStatusRedraw
 * WHAT IT DOES: Shows another member on the open status screen.
 * HOW: Words and figures again, the old portrait sent away and the new one started, then the maps
 * of layers 1 and 3 are sent at one vertical blank and the second screen of layer 3 at the next.
 * WAITS: for two vertical blanks.
 * Entry: the member's place in the party at $28. Exit: nothing.
 */
void MenuStatusRedraw(void)
{
    enum { ONE_SCREEN = 0x0800, LAYER_1_MAP = 0x3849, LAYER_3_MAP = 0x7849, LAYER_3_THIRD = 0x8849 };

    MenuStatusWordsPlain();
    (void)MenuStatusMember();
    MenuStatusPortraitChange();
    wr16(menu_send_first_to, 0x0000);
    wr16(menu_send_first_from, LAYER_1_MAP);
    wr16(menu_send_first_size, ONE_SCREEN);
    wr16(menu_send_second_to, 0x4000);
    wr16(menu_send_second_from, LAYER_3_MAP);
    wr16(menu_send_second_size, ONE_SCREEN);
    (void)MenuTasksRun();
    MenuWaitVblank();
    wr16(menu_send_second_to, rd16(zero_word));
    wr16(menu_send_first_to, 0x4800);
    wr16(menu_send_first_from, LAYER_3_THIRD);
    MenuWaitVblank();
}

/*
 * @routine C3:5F8D MenuStatusMember
 * WHAT IT DOES: Fills in the figures of the chosen party member.
 * HOW: Jump table by his place in the party.
 * WAITS: no.
 * Entry: the place at $28. Exit: nothing.
 */
void MenuStatusMember(void)
{
    MenuStatusMemberTable((u8)(rd8(menu_chosen_number) << 1));
}

/* The figures of one party member. */
static void show_member(u32 record, u32 character)
{
    wr16(menu_member_record, rd16(record));
    MenuStatusFigures(rd8(character));
}

/*
 * @routine C3:5F9D MenuStatusMemberFirst
 * WHAT IT DOES: Fills in the figures of the first party member.
 * HOW: His record's address goes to $67.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuStatusMemberFirst(void)
{
    show_member(menu_member_records, menu_party_members);
}

/*
 * @routine C3:5FA7 MenuStatusMemberSecond
 * WHAT IT DOES: Fills in the figures of the second party member.
 * HOW: As for the first.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuStatusMemberSecond(void)
{
    show_member(menu_member_records + 2, menu_party_members + 1);
}

/*
 * @routine C3:5FB1 MenuStatusMemberThird
 * WHAT IT DOES: Fills in the figures of the third party member.
 * HOW: As for the first.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuStatusMemberThird(void)
{
    show_member(menu_member_records + 4, menu_party_members + 2);
}

/*
 * @routine C3:5FBB MenuStatusMemberFourth
 * WHAT IT DOES: Fills in the figures of the fourth party member.
 * HOW: As for the first.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuStatusMemberFourth(void)
{
    show_member(menu_member_records + 6, menu_party_members + 3);
}

/*
 * @routine C3:5FC2 MenuStatusFigures
 * WHAT IT DOES: Fills in a character's figures: vigor, speed, stamina, magic power, battle power,
 * defence, evasion, magic defence, magic evasion, name, esper, commands, level and points,
 * experience and what is missing to the next level, and what ails him.
 * HOW: The battle code works out the figures with everything worn, at $11A0 to $11BB. Battle power
 * is the sum of both hands. The US version also loads the place of a word it no longer writes and
 * calls an empty routine; the Japanese one writes it. At the end all tasks run once, for a first
 * list of sprites.
 * WAITS: no.
 * Entry: A is the character's number, his record at $67. Exit: nothing.
 */
void MenuStatusFigures(u8 a)
{
    u16 record;
    u8 hand;
    bool c;

    BattleDoorEquipmentStats(a);
    MenuEquipNoteHands(rd16(menu_member_record));
    wr8(menu_text_attribute, COLOUR_PLAIN);
    (void)write_byte_number(rd8(worn_vigor), 0x7EE1);
    (void)write_byte_number(rd8(worn_speed), 0x7F61);
    (void)write_byte_number(rd8(worn_stamina), 0x7FE1);
    (void)write_byte_number(rd8(worn_magic_power), 0x8861);

    MenuGearPowerNew();
    c = false;
    hand = rd8(power_first_hand);
    wr8(menu_scratch_word_2, add8(hand, rd8(power_second_hand), &c));
    wr8(menu_scratch_word_2 + 1, c);
    MenuNumberWord();
    MenuDigitsLastThreeOfFive(0x7E7D);
    (void)write_byte_number(rd8(worn_defence), 0x7EFD);
    (void)write_byte_number(rd8(worn_evasion), 0x7F7D);
    (void)write_byte_number(rd8(worn_magic_defence), 0x7FFD);
    c = write_byte_number(rd8(worn_magic_evasion), 0x887D);

    (void)MenuNameDraw(VER(0x398F, 0x394F), c);
#if JP
    MenuCallingDraw(0x395D);
#else
    MenuCallingDrawNothing();
#endif
    (void)MenuEsperNameDraw(VER(0x39B1, 0x3971));
    MenuStatusCommands();
    wr8(menu_text_attribute, COLOUR_PLAIN);
    (void)MenuVitals(VER(0x6096, 0x66EC));

    record = rd16(menu_member_record);
    wr8(menu_scratch_word_1, rd8(menu_sprite_bits_place + 1 + record));
    wr8(menu_scratch_word_1 + 1, rd8(menu_send_first_size + record));
    wr8(menu_scratch_word_2, rd8(menu_send_first_size + 1 + record));
    MenuNumberLong();
    MenuDigitsEight(0x7CD7);
    MenuExperienceMissing();
    MenuNumberLong();
    MenuDigitsEight(0x7DD7);
    wr8(ending_names_end, 0);
    (void)MenuTasksRun();
    MenuStatusAilments();
}

/*
 * @routine C3:60A0 MenuExperienceMissing
 * WHAT IT DOES: Works out how much experience a character still needs for his next level.
 * HOW: The sum for the next level minus his own at record + $11, 24 bits. At level 99 it is 0.
 * WAITS: no.
 * Entry: the character's record at $67. Exit: the number at $F1 to $F3.
 */
void MenuExperienceMissing(void)
{
    enum { LEVEL_MOST = 99 };
    u16 record = rd16(menu_member_record);
    u8 level = rd8(menu_buttons_new + record);
    bool c = true;
    u8 low;
    u16 high;

    if (level == LEVEL_MOST) {
        wr16(menu_scratch_word_1, 0);
        wr8(menu_scratch_word_2, 0);
        return;
    }
    MenuExperienceForLevel(level);
    record = rd16(menu_member_record);
    low = rd8(menu_scratch_word_1);
    wr8(menu_scratch_word_1, sub8(low, rd8(menu_sprite_bits_place + 1 + record), &c));
    high = rd16(menu_scratch_word_1 + 1);
    wr16(menu_scratch_word_1 + 1, sub16(high, rd16(menu_send_first_size + record), &c));
}

/*
 * @routine C3:60CA MenuExperienceForLevel
 * WHAT IT DOES: Works out the experience that a level's successor takes, from the beginning.
 * HOW: Adds the words of the table at ED:8220, one for each level so far, and multiplies by 8.
 * WAITS: no.
 * Entry: A is the present level, not 0. Exit: the number at $F1 to $F4.
 */
void MenuExperienceForLevel(u8 a)
{
    u16 at = 0;
    int i;

    wr8(menu_scratch_address_2, (u8)(a << 1));
    wr16(menu_scratch_word_1, 0);
    wr16(menu_scratch_word_2, 0);
    wr8(menu_scratch_address_2 + 1, 0);
    do {
        bool c = false;
        u8 part = rd8(level_experience + at);

        wr8(menu_scratch_word_1, add8(part, rd8(menu_scratch_word_1), &c));
        at++;
        part = rd8(level_experience + at);
        wr8(menu_scratch_word_1 + 1, add8(part, rd8(menu_scratch_word_1 + 1), &c));
        wr8(menu_scratch_word_2, add8(0, rd8(menu_scratch_word_2), &c));
        at++;
    } while (at != rd16(menu_scratch_address_2));
    for (i = 0; i < 3; i++) {
        u16 low = rd16(menu_scratch_word_1);
        u16 high;

        wr16(menu_scratch_word_1, (u16)(low << 1));
        high = rd16(menu_scratch_word_2);
        wr16(menu_scratch_word_2, (u16)(high << 1 | low >> 15));
    }
}

/*
 * @routine C3:631D MenuStepLookOpen
 * WHAT IT DOES: Menu step $42: opens the status screen of a character who is not in the party, to
 * look at while parties are put together.
 * HOW: The menu's mode at $0200 is put aside at $22 and is 0 meanwhile. The line effect of channel 6
 * is stopped, that of the status screen set up. The fade in leads to step $43.
 * WAITS: for a vertical blank, at the end.
 * Entry: the character at $C9. Exit: nothing.
 */
void MenuStepLookOpen(void)
{
    enum { CHANNEL_6 = 0x40, STEP_FADE_IN = 0x01, STEP_LOOK = 0x43 };

    MenuScreenOff();
    wr8(menu_swap_wait, rd8(menu_request));
    wr8(menu_request, 0);
    wr8(menu_main_choice, 0);
    clear8(menu_table_channels, CHANNEL_6);
    MenuStatusLineEffect();
    (void)MenuLookDraw();
    wr8(menu_step, STEP_FADE_IN);
    wr8(menu_step_next, STEP_LOOK);
    MenuScreenOn();
}

/*
 * @routine C3:633F MenuStepLook
 * WHAT IT DOES: Menu step $43: the status screen stays until the player cancels.
 * HOW: Button B fades out to the step at $4C and gives $0200 its mode back.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuStepLook(void)
{
    enum { BUTTON_B = 0x80, STEP_FADE_OUT = 0 };

    if (rd8(menu_buttons_new + 1) & BUTTON_B) {
        MenuSoundHandAlways();
        wr8(menu_step_next, rd8(menu_step_after_status));
        wr8(menu_step, STEP_FADE_OUT);
        wr8(menu_request, rd8(menu_swap_wait));
    }
}

/*
 * @routine C3:6354 MenuLookDraw
 * WHAT IT DOES: Draws the status screen of a character who is not in the party, with his portrait.
 * HOW: As the usual one, but the portrait's place across comes from his own flags, and its picture
 * is the one loaded for the first place in the party.
 * WAITS: no; the screen is off.
 * Entry: the character at $C9. Exit: as MenuStatusPortraitPicture.
 */
bool MenuLookDraw(void)
{
    u16 portrait;

    MenuStatusWindows();
    MenuStatusWords();
    MenuStatusFigures(MenuLookTakeCharacter());
    MenuStatusSend();
    portrait = MenuStatusPortraitTask();
    MenuLookPortraitPlace(portrait, rd8(menu_chosen_number));
    return MenuStatusPortraitPicture(0, portrait, 0);
}

/*
 * @routine C3:6379 MenuLookTakeCharacter
 * WHAT IT DOES: Takes up the character to be looked at.
 * HOW: His number goes to $28 and his record's address, from a table in ROM, to $67.
 * WAITS: no.
 * Entry: the character at $C9. Exit: A is his number.
 */
u8 MenuLookTakeCharacter(void)
{
    u8 who = rd8(ending_ground_sine);

    wr8(menu_chosen_number, who);
    wr16(menu_member_record, rd16(character_record_addresses + (u8)(who << 1)));
    return rd8(ending_ground_sine);
}
