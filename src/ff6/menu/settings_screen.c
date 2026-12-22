/* The settings screen with its two pages, and the windows' colours as the game comes with them. */
#include "ff6.h"

/* New presses at $08 and $09, presses that repeat while held at $0B. */
enum {
    BUTTON_A = 0x80, BUTTON_B = 0x80, BUTTON_L = 0x20, BUTTON_R = 0x10,
    BUTTON_UP = 0x08, BUTTON_DOWN = 0x04, BUTTON_LEFT = 0x02, BUTTON_RIGHT = 0x01
};

enum { STEP_FADE_OUT = 0x00, STEP_TO_SECOND_PAGE = 0x50, STEP_TO_FIRST_PAGE = 0x51 };

/* Lets one page slide out and the other in. */
static void slide_page(u8 step)
{
    enum { FRAMES = 17 };

    wr8(menu_step, step);
    wr8(menu_wait_frames, FRAMES);
    MenuSoundHand();
}

/* Fades out to the step that opens another screen. */
static void open_screen(u8 step)
{
    MenuSoundChosen();
    wr8(menu_step_next, step);
    wr8(menu_step, STEP_FADE_OUT);
}

/*
 * @routine C3:22C5 MenuStepSettings
 * WHAT IT DOES: Menu step $0E: the settings screen.
 * HOW: $4A is the page, 0 or 1. Down on the first page's last row and up on the second one's first
 * slide the pages. Otherwise the cursor moves, B fades out to the main menu, left and right
 * change the setting, and A does what the row's entry in its page's table of routines says.
 * L and R go to the other page. The test for the last row does not look at the page; the second
 * one has too few rows for it to matter.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuStepSettings(void)
{
    enum { LAST_ROW = VER(8, 9) };
    u16 row;

    MenuAskLayer1Both();
    if ((rd8(menu_buttons_repeating + 1) & BUTTON_DOWN) && rd8(menu_hand_row) == LAST_ROW) {
        slide_page(STEP_TO_SECOND_PAGE);
        return;
    }
    if ((rd8(menu_buttons_repeating + 1) & BUTTON_UP) && rd8(menu_hand_row) == 0 && rd8(menu_list_first_row) != 0) {
        slide_page(STEP_TO_FIRST_PAGE);
        return;
    }
    if (rd8(menu_list_first_row) != 0) {
        MenuConfigTwoHandMove();
    } else {
        MenuConfigHandMove();
    }
    if (rd8(menu_buttons_new + 1) & BUTTON_B) {
        MenuSoundHandAlways();
        wr8(menu_step_next, 0x04);
        wr8(menu_step, STEP_FADE_OUT);
        return;
    }
    if ((rd8(menu_buttons_repeating + 1) & BUTTON_RIGHT) || (rd8(menu_buttons_repeating + 1) & BUTTON_LEFT)) {
        MenuConfigChange();
        return;
    }
    if (!(rd8(menu_buttons_new) & BUTTON_A)) {
        MenuSettingsOtherPage();
        return;
    }
    wr8(menu_row_kept, rd8(menu_hand_row));
    if (rd8(menu_list_first_row) != 0) {
        MenuSettingsSecondPageAct();
        return;
    }
    row = rd8(menu_hand_number);
    MenuSettingsFirstPageActTable((u8)(row << 1));
}

/*
 * @routine C3:2341 MenuSettingNoAction
 * WHAT IT DOES: What A does on the settings that left and right alone can change: nothing.
 * HOW: A bare return.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuSettingNoAction(void)
{
}

/*
 * @routine C3:2342 MenuSettingsSecondPageAct
 * WHAT IT DOES: Does what A means on the row the cursor is at, on the second page.
 * HOW: Jumps by the page's table of routines.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuSettingsSecondPageAct(void)
{
    u16 row = rd8(menu_hand_number);

    MenuSettingsSecondPageActTable((u8)(row << 1));
}

/*
 * @routine C3:2368 MenuSettingCommands
 * WHAT IT DOES: A on the setting for the battle commands: opens the screen that puts them on the buttons.
 * HOW: Only with bit 7 of $1D4D set, the setting's second choice. Step $47 follows the fade.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuSettingCommands(void)
{
    if (!(rd8(config_battle) & 0x80)) {
        MenuSettingNoAction();
        return;
    }
    open_screen(0x47);
}

/*
 * @routine C3:2379 MenuSettingController
 * WHAT IT DOES: A on the ninth row of the first page. In the US version that is the setting for one pad or
 * two, and A opens the screen that gives each character a pad. In the Japanese version it is
 * another setting for the pad, and A opens its screen.
 * HOW: Only if the setting's second choice is on: bit 7 of $1D54 and step $4B in the US version, bit 6
 * and step $49 in the Japanese.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuSettingController(void)
{
    if (!(rd8(config_other) & VER(0x80, 0x40))) {
        MenuSettingNoAction();
        return;
    }
    open_screen(VER(0x4B, 0x49));
}

#if JP
/*
 * @routine_jp C3:23EC MenuSettingTwoPads
 * WHAT IT DOES: A on the setting for one pad or two: opens the screen that gives each character a pad.
 * HOW: Only with two pads chosen, bit 7 of $1D54. Step $4B follows the fade.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuSettingTwoPads(void)
{
    if (!(rd8(config_other) & 0x80)) {
        MenuSettingNoAction();
        return;
    }
    open_screen(0x4B);
}
#endif

/*
 * @routine C3:2388 MenuSettingColourReset
 * WHAT IT DOES: A on the colour rows of the second page: puts the chosen colours back to those the game
 * comes with.
 * HOW: Bits 3 to 5 of $1D54 say what is being coloured: 0 the text, which goes back to white, else
 * the window, whose whole palette is loaded and shown. Then the colour bars are drawn anew.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuSettingColourReset(void)
{
    enum { COLOURED_PART = 0x38, WHITE = 0x7FFF };

    MenuSoundChosen();
    if (rd8(config_other) & COLOURED_PART) {
        MenuWindowColoursReset();
        MenuWindowDesignSet();
    } else {
        wr16(text_colour_chosen, WHITE);
        MenuLetterColourSet();
    }
    MenuConfigShowColour();
}

/*
 * @routine C3:23A7 MenuWindowColoursReset
 * WHAT IT DOES: Puts the colours of the window style in use back to those the game comes with.
 * HOW: Seven colours, 14 bytes, go from the ROM's palettes, 32 bytes apart, to the player's own at $1D57,
 * 14 bytes apart, and through the work RAM port to the colours at $7E:312B that are shown.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuWindowColoursReset(void)
{
    enum { STYLE = 0x0F, OWN_BYTES = 14, ROM_BYTES = 32, SHOWN_COLOURS = 0x312B };
    u8 style = rd8(config_display) & STYLE;
    u16 own, from;

    wr16(menu_scratch_address_2, 0);
    wr16(menu_scratch_bank_2, 0);
    for (; style != 0; style--) {
        wr16(menu_scratch_address_2, (u16)(rd16(menu_scratch_address_2) + OWN_BYTES));
        wr16(menu_scratch_bank_2, (u16)(rd16(menu_scratch_bank_2) + ROM_BYTES));
    }
    wr16(WMADDL, SHOWN_COLOURS);
    own = rd16(menu_scratch_address_2);
    from = rd16(menu_scratch_bank_2);
    wr8(menu_scratch_bank_1, OWN_BYTES);
    do {
        u8 half = rd8(starting_window_colours + from);

        wr8(window_colours_own + own, half);
        wr8(WMDATA, half);
        from++;
        own++;
    } while (dec8(menu_scratch_bank_1) != 0);
}

/*
 * @routine C3:23EC MenuSettingsOtherPage
 * WHAT IT DOES: On the settings screen, goes to the other page with L or R.
 * HOW: The page at $4A changes between 0 and 1, the cursor goes to the first row, and the layer jumps to
 * the page without sliding.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuSettingsOtherPage(void)
{
    u8 pressed = rd8(menu_buttons_new);

    if (!(pressed & (BUTTON_R | BUTTON_L))) {
        return;
    }
    MenuSoundHand();
    wr8(menu_row_kept, 0);
    if (rd8(menu_list_first_row) == 0) {
        wr8(menu_list_first_row, 1);
        MenuConfigShowPageTwo();
        return;
    }
    wr8(menu_list_first_row, 0);
    MenuConfigShowPageOne();
}
