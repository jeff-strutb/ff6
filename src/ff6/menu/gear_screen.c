/* The screens for equipment and for relics: windows, words, and what the member wears now. */
#include "ff6.h"

enum { STEP_FADE_OUT = 0x00, STEP_MAIN = 0x04, STEP_EQUIP_AGAIN = 0x35 };

enum { TEXT = 0x20, LABEL = 0x2C };

/* Texts by a list of their addresses; in the Japanese version those with voicing marks. */
static bool print_marked(u8 colour, u16 list, u16 bytes)
{
    wr8(menu_text_attribute, colour);
#if JP
    return MenuTextListTall(list, bytes);
#else
    return MenuTextList(list, bytes);
#endif
}

/*
 * @routine C3:9032 MenuEquipScreenDraw
 * WHAT IT DOES: Draws the equipment screen.
 * HOW: What it shares with the relic screen, the things worn, the labels for head and body, and the
 * four options.
 * WAITS: for the part of a line outside the picture; the screen is off.
 * Entry: the member's place in the party at $28. Exit: carry as the options' words leave it.
 */
bool MenuEquipScreenDraw(void)
{
    bool c;

    MenuGearScreenDraw();
    MenuEquipWornDraw();
    (void)print_marked(LABEL, VER(0xA2AE, 0xAABC), 0x0004);
    c = MenuEquipOptionsWrite();
    MenuSendLayer3();
    MenuEquipSend();
    return c;
}

/*
 * @routine C3:904E MenuEquipOptionsWrite
 * WHAT IT DOES: Writes the equipment screen's four options: equip, optimum, remove and empty.
 * HOW: A list of four texts.
 * WAITS: no.
 * Entry: nothing. Exit: carry as the text writer leaves it.
 */
bool MenuEquipOptionsWrite(void)
{
    return print_marked(TEXT, VER(0xA2A6, 0xAAB4), 0x0008);
}

/*
 * @routine C3:905C MenuRelicOptionsWrite
 * WHAT IT DOES: Writes the relic screen's two options: equip and remove.
 * HOW: A list of two texts.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuRelicOptionsWrite(void)
{
    (void)print_marked(TEXT, VER(0xA2B2, 0xAAC0), 0x0004);
}

/*
 * @routine C3:906A MenuRelicScreenDraw
 * WHAT IT DOES: Draws the relic screen.
 * HOW: The two relics worn are noted at $B0 and $B1, to see later whether they were changed.
 * WAITS: for the part of a line outside the picture; the screen is off.
 * Entry: the member's place in the party at $28. Exit: carry as the last tiles leave it.
 */
bool MenuRelicScreenDraw(void)
{
    u16 record;
    bool c;

    MenuGearScreenDraw();
    record = MenuTakeUpChosenMember().y;
    wr8(menu_relic_first_before, rd8(menu_blank_count + record));
    wr8(menu_relic_second_before, rd8(menu_frame_ready + record));
    MenuRelicWornDraw();
    (void)print_marked(LABEL, VER(0xA2B6, 0xAAC4), 0x0004);
    MenuRelicOptionsWrite();
    c = MenuRelicDescriptionTiles();
    MenuSendLayer3();
    return c;
}

/*
 * @routine C3:9093 MenuGearScreenDraw
 * WHAT IT DOES: Draws what the equipment screen and the relic screen have in common: windows, the
 * member's name and portrait, and the labels of the figures.
 * HOW: Six window descriptions of four bytes stand in a row in ROM.
 * WAITS: no; the screen is off.
 * Entry: the member's place in the party at $28. Exit: nothing.
 */
void MenuGearScreenDraw(void)
{
    enum { FIRST_WINDOW = VER(0x947F, 0x9C6E), WINDOWS = 6, WINDOW_BYTES = 4 };
    u16 window;

    MenuGearSumsUp();
    wr16(menu_line_scroll_table + 7, 0x0100);
    wr8(BG1SC, 0x01);
    wr8(BG3SC, 0x42);
    MenuGearScreenTop();
    (void)MenuClearLayer2();
    MenuClearLayer2Second();
    for (window = 0; window < WINDOWS; window++) {
        (void)MenuWindowHere((u16)(FIRST_WINDOW + window * WINDOW_BYTES));
    }
    MenuSendLayer2();
    MenuClearLayer1();
    MenuClearLayer1Second();
    MenuSendLayer1();
    MenuSendLayer1Second();
    MenuClearLayer3();
    MenuClearLayer3Second();
    MenuGearMemberName();
    MenuEquipPortraitStart();
    wr8(menu_text_attribute, LABEL);
    (void)MenuTextList(VER(0xA34D, 0xAB44), 0x001C);
    (void)print_marked(LABEL, VER(0xA369, 0xAB60), 0x0008);
    MenuSendLayer3();
}

/*
 * @routine C3:911B MenuEquipWornDraw
 * WHAT IT DOES: Writes the member's figures and what he wears in both hands, on head and body.
 * HOW: The Japanese version also writes a list of abilities that relics give.
 * WAITS: for the part of a line outside the picture.
 * Entry: the member's place in the party at $28. Exit: nothing.
 */
void MenuEquipWornDraw(void)
{
    MenuEquipHandNames();
    wr8(menu_text_attribute, TEXT);
    MenuGearFiguresDraw();
#if JP
    MenuGearAbilitiesWrite();
#else
    MenuGearAbilitiesNone();
#endif
    MenuEquipHandsWrite();
    MenuEquipHeadWrite();
    MenuEquipBodyWrite();
}

/*
 * @routine C3:9131 MenuRelicWornDraw
 * WHAT IT DOES: Writes the member's figures and his two relics.
 * HOW: The figures' colour is the plain one.
 * WAITS: for the part of a line outside the picture.
 * Entry: the member's place in the party at $28. Exit: nothing.
 */
void MenuRelicWornDraw(void)
{
    wr8(menu_text_attribute, TEXT);
    MenuGearFiguresDraw();
    MenuRelicFirstWrite();
    MenuRelicSecondWrite();
}

#if JP
/*
 * @routine_jp C3:99D6 MenuGearAbilitiesWrite
 * WHAT IT DOES: Writes five words about how weapons may be held, the last three of them in the bright
 * colour when the member's relics give him the ability.
 * HOW: Bits 5, 4 and 3 of $11D8, what the worn things do. Once a word is bright, the ones after it are
 * bright too, as the colour is set back only at the end.
 * WAITS: no.
 * Entry: the colour at $29. Exit: nothing.
 */
void MenuGearAbilitiesWrite(void)
{
    enum { BIT_THIRD = 0x20, BIT_FOURTH = 0x10, BIT_FIFTH = 0x08 };
    bool c;

    c = MenuFrameTilesOrText(0xABD6, false).c;
    c = MenuFrameTilesOrText(0xABDF, c).c;
    if ((rd8(relic_effects_equipment) & BIT_THIRD) != 0) {
        MenuGearAbilityColour();
        c = MenuFrameTilesOrText(0xABE8, c).c;
    }
    if ((rd8(relic_effects_equipment) & BIT_FOURTH) != 0) {
        MenuGearAbilityColour();
        c = MenuFrameTilesOrText(0xABF1, c).c;
    }
    if ((rd8(relic_effects_equipment) & BIT_FIFTH) != 0) {
        MenuGearAbilityColour();
        (void)MenuFrameTilesOrText(0xABFA, c);
    }
    wr8(menu_text_attribute, TEXT);
    MenuGearAbilitiesNone();
}
#endif

/*
 * @routine C3:922D MenuGearAbilitiesNone
 * WHAT IT DOES: Nothing: in the US version all that is left of the list of abilities.
 * HOW: It returns.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuGearAbilitiesNone(void)
{
}

/*
 * @routine C3:922E MenuGearAbilityColour
 * WHAT IT DOES: Sets the label colour for an ability the member has; unused in the US version.
 * HOW: The letters' attribute at $29.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuGearAbilityColour(void)
{
    wr8(menu_text_attribute, LABEL);
}

/*
 * @routine C3:93E5 MenuGearMemberName
 * WHAT IT DOES: Writes the member's name; the Japanese version also what he is by calling.
 * HOW: Takes up his record and hands the place in the tile map on.
 * WAITS: no.
 * Entry: his place in the party at $28. Exit: nothing.
 */
void MenuGearMemberName(void)
{
    bool c = MenuTakeUpChosenMember().c;

    wr8(menu_text_attribute, TEXT);
#if JP
    (void)MenuNameDraw(0x7AEF, c);
    MenuCallingDraw(0x7B6F);
#else
    (void)MenuNameDraw(0x7BB7, c);
#endif
}

/*
 * @routine C3:93F2 MenuTakeUpChosenMember
 * WHAT IT DOES: Takes up the record of the member whose screen is shown.
 * HOW: His entry among the four addresses at $6D goes to $67.
 * WAITS: no.
 * Entry: his place in the party at $28. Exit: Y is the record, also at $67; A twice the place, carry its
 * top bit.
 */
struct r_a16_y16_c MenuTakeUpChosenMember(void)
{
    u8 place = rd8(menu_chosen_number);
    u16 entry = (u8)(place << 1);
    u16 record = rd16(DP(menu_member_records, entry));

    wr16(menu_member_record, record);
    return (struct r_a16_y16_c){ entry, record, (place & 0x80) != 0 };
}

/*
 * @routine C3:93FC MenuEquipHandsWrite
 * WHAT IT DOES: Writes what the member holds in his two hands.
 * HOW: Before each it is found out anew whether both are empty.
 * WAITS: for the part of a line outside the picture.
 * Entry: his place in the party at $28. Exit: nothing.
 */
void MenuEquipHandsWrite(void)
{
    struct r_y16_c member;
    bool c;

    MenuGearHandsEmpty();
    member = MenuGearNameAt(VER(0x7A1B, 0x79DB));
    c = MenuBuildGearName(rd8(menu_send_second_from + 2 + member.y), member.c);
    (void)MenuBuiltText(c);
    MenuGearHandsEmpty();
    member = MenuGearNameAt(VER(0x7A9B, 0x7A5B));
    MenuGearNameWrite(rd8(menu_wait_frames + member.y));
}

/*
 * @routine C3:941D MenuGearHandsEmpty
 * WHAT IT DOES: Finds out whether a member has nothing in either hand.
 * HOW: Both places must hold $FF.
 * WAITS: no.
 * Entry: his place in the party at $28. Exit: $E0 is $FF if so, else 0.
 */
void MenuGearHandsEmpty(void)
{
    enum { NOTHING = 0xFF };
    u16 record = MenuTakeUpChosenMember().y;

    if (rd8(menu_send_second_from + 2 + record) == NOTHING && rd8(menu_wait_frames + record) == NOTHING) {
        wr8(menu_scratch_byte_1, NOTHING);
    } else {
        wr8(menu_scratch_byte_1, 0);
    }
}

/*
 * @routine C3:9435 MenuEquipHeadWrite
 * WHAT IT DOES: Writes what the member wears on his head.
 * HOW: Its name, or blanks.
 * WAITS: for the part of a line outside the picture.
 * Entry: his place in the party at $28. Exit: nothing.
 */
void MenuEquipHeadWrite(void)
{
    u16 record = MenuGearNameAt(VER(0x7B1B, 0x7ADB)).y;

    wr8(menu_scratch_byte_1, 0);
    MenuGearNameWrite(rd8(menu_wait_frames + 1 + record));
}

/*
 * @routine C3:9443 MenuEquipBodyWrite
 * WHAT IT DOES: Writes what the member wears on his body.
 * HOW: Its name, or blanks.
 * WAITS: for the part of a line outside the picture.
 * Entry: his place in the party at $28. Exit: nothing.
 */
void MenuEquipBodyWrite(void)
{
    u16 record = MenuGearNameAt(VER(0x7B9B, 0x7B5B)).y;

    wr8(menu_scratch_byte_1, 0);
    MenuGearNameWrite(rd8(menu_swap_wait + record));
}

/*
 * @routine C3:9451 MenuRelicFirstWrite
 * WHAT IT DOES: Writes the member's first relic.
 * HOW: Its name, or blanks.
 * WAITS: for the part of a line outside the picture.
 * Entry: his place in the party at $28. Exit: nothing.
 */
void MenuRelicFirstWrite(void)
{
    u16 record = MenuGearNameAt(VER(0x7B1B, 0x7ADB)).y;

    wr8(menu_scratch_byte_1, 0);
    MenuGearNameWrite(rd8(menu_blank_count + record));
}

/*
 * @routine C3:945F MenuRelicSecondWrite
 * WHAT IT DOES: Writes the member's second relic.
 * HOW: Its name, or blanks.
 * WAITS: for the part of a line outside the picture.
 * Entry: his place in the party at $28. Exit: nothing.
 */
void MenuRelicSecondWrite(void)
{
    u16 record = MenuGearNameAt(VER(0x7B9B, 0x7B5B)).y;

    wr8(menu_scratch_byte_1, 0);
    MenuGearNameWrite(rd8(menu_frame_ready + record));
}

/*
 * @routine C3:946D MenuGearNameAt
 * WHAT IT DOES: Sets where the name of a thing worn is to stand, and takes up the member.
 * HOW: The place heads the text at $7E:9E89.
 * WAITS: no.
 * Entry: X is the place in the tile map. Exit: Y is the member's record, carry clear.
 */
struct r_y16_c MenuGearNameAt(u16 x)
{
    struct r_a16_y16_c member;

    wr16(menu_built_text, x);
    member = MenuTakeUpChosenMember();
    return (struct r_y16_c){ member.y, member.c };
}

/*
 * @routine C3:9479 MenuGearNameWrite
 * WHAT IT DOES: Writes the name of a thing worn, or blanks.
 * HOW: Puts the text together and writes it.
 * WAITS: for the part of a line outside the picture.
 * Entry: A is the item; $E0 whether both hands are empty; the place at $7E:9E89. Exit: nothing.
 */
void MenuGearNameWrite(u8 a)
{
    bool c = MenuBuildGearName(a, false);

    (void)MenuBuiltText(c);
}

/*
 * @routine C3:960C MenuGearScreenTop
 * WHAT IT DOES: Shows the upper part of the screen's map, with the options.
 * HOW: Writes a text over the options' line and sets the second layer's place across to 0.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuGearScreenTop(void)
{
    MenuTextHeadingBlank();
    wr16(menu_layer2_across, rd16(zero_word));
}

/*
 * @routine C3:9614 MenuGearScreenOther
 * WHAT IT DOES: Shows the other half of the second layer, whose top window has no options.
 * HOW: Writes a text over the options' line, sets the layer's place across to 256 and the label colour.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuGearScreenOther(void)
{
    MenuTextHeadingBlank();
    wr16(menu_layer2_across, 0x0100);
    wr8(menu_text_attribute, LABEL);
}

/*
 * @routine C3:9621 MenuStepEquipOptions
 * WHAT IT DOES: Step $36: the hand is on the equipment screen's options. A takes one, B goes back to the
 * main menu.
 * HOW: Otherwise the common routine looks for a change to another member; step $35 would draw the
 * screen for him.
 * WAITS: for the part of a line outside the picture.
 * Entry: nothing. Exit: the next step at $26 and $27 if there is another.
 */
void MenuStepEquipOptions(void)
{
    enum { BUTTON_A = 0x80, BUTTON_B = 0x80 };

    MenuGearScreenTop();
    (void)MenuEquipOptionsWrite();
    MenuEquipOptionsHandMove();
    if ((rd8(menu_buttons_new) & BUTTON_A) != 0) {
        MenuSoundChosen();
        MenuEquipChoice();
        return;
    }
    if ((rd8(menu_buttons_new + 1) & BUTTON_B) != 0) {
        MenuSoundHandAlways();
        MenuGearSumsUp();
        wr8(menu_step_next, STEP_MAIN);
        wr8(menu_step, STEP_FADE_OUT);
        return;
    }
    wr8(menu_scratch_byte_1, STEP_EQUIP_AGAIN);
#if JP
    MenuMemberSwitch();
#else
    MenuMemberSwitchSteady();
#endif
}
