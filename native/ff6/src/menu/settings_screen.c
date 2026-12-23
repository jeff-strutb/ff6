/* The settings screen with its two pages, and the windows' colours as the game comes with them. */
#include <string.h>

#include "input/controls.h"
#include "menu/menu_core.h"
#include "menu/menu_party.h"

/* Lets one page slide out and the other in. */
static void slide_page(MenuStep step)
{
    enum { FRAMES = 17 };

    menu_step = step;
    menu_wait_frames = FRAMES;
    MenuSoundHand();
}

/* Fades out to the step that opens another screen. */
static void open_screen(MenuStep step)
{
    MenuSoundChosen();
    menu_step_next = step;
    menu_step = STEP_FADE_OUT;
}

/*
 * @routine C3:23A7 MenuWindowColoursReset
 * WHAT IT DOES: Puts the colours of the window design in use back to those the game comes with.
 */
static void reset_window_colours(void)
{
    u8 design = game.settings.window_design;

    memcpy(game.settings.window_colours[design], window_first_colours[design],
           sizeof game.settings.window_colours[design]);
}

/*
 * @routine C3:2388 MenuSettingColourReset
 * WHAT IT DOES: A on the colour rows of the second page: puts the chosen colours back to those the game comes with: the
 * letters to white, or all seven of the window design.
 */
static void reset_colours(void)
{
    enum { WHITE = 0x7FFF };

    MenuSoundChosen();
    if (game.settings.colour_changed != 0) {
        reset_window_colours();
        MenuWindowDesignSet();
    } else {
        game.settings.text_colour = WHITE;
        MenuLetterColourSet();
    }
    MenuConfigShowColour();
}

/*
 * @routine C3:2342 MenuSettingsSecondPageAct
 * WHAT IT DOES: Does what A means on the row the hand is at, on the second page: only the colours do something.
 */
static void act_on_second_page(void)
{
    enum { ROW_COLOURS = 2 };

    if (menu_hand.number >= ROW_COLOURS) {
        reset_colours();
    }
}

/*
 * @routine C3:2368 MenuSettingCommands
 * @routine C3:2379 MenuSettingController
 * @routine_jp C3:23EC MenuSettingTwoPads
 * WHAT IT DOES: Does what A means on the row the hand is at, on the first page. Three settings have a screen of their
 * own, which opens when their second choice is set: how the commands lie, who has which pad, and, in the Japanese
 * version, what the buttons do.
 */
static void act_on_first_page(void)
{
    enum { ROW_COMMANDS = 3, ROW_PADS = CONFIG_ROWS - 1 };

    switch (menu_hand.number) {
    case ROW_COMMANDS:
        if (game.settings.short_commands) {
            open_screen(STEP_ARRANGE_OPEN);
        }
        break;
#if JP
    case ROW_PADS - 1:
        if (game.settings.own_buttons && controls_can_change(0)) {
            open_screen(STEP_PADS_OPEN);
        }
        break;
#endif
    case ROW_PADS:
        if (game.settings.two_pads && controls_can_change(0)) {
            open_screen(STEP_PADS_OPEN_OWN);
        }
        break;
    default:
        break;
    }
}

/*
 * @routine C3:23EC MenuSettingsOtherPage
 * WHAT IT DOES: Goes to the other page with L or R, without sliding, with the hand on the first row.
 */
static void other_page(void)
{
    if (!(buttons.pressed & (BUTTON_L | BUTTON_R))) {
        return;
    }
    MenuSoundHand();
    menu_row_kept = 0;
    if (config_page == 0) {
        config_page = 1;
        MenuConfigShowPageTwo();
    } else {
        config_page = 0;
        MenuConfigShowPageOne();
    }
}

/* A finger is on a value. Lifted from one that was chosen before it came there, it does what A does: so the settings
   with a screen of their own lead there. */
static void touch_value(MenuTouched at)
{
    static bool changed;                /* since it came down */

    if (at.begins) {
        changed = false;
    }
    if (MenuConfigTouch(at)) {
        changed = true;
    } else if (at.ends && !changed && config_page == 0) {
        menu_row_kept = menu_hand.row;
        act_on_first_page();
    }
}

/*
 * @routine C3:22C5 MenuStepSettings
 * WHAT IT DOES: The settings screen.
 * HOW: Down on the first page's last row and up on the second one's first slide the pages. Otherwise the hand moves, B
 * goes back to the main menu, left and right change the setting, A does what its row has, and L and R go to the other
 * page. A value can also be touched itself.
 */
void MenuStepSettings(void)
{
    if ((buttons.repeating & BUTTON_DOWN) && menu_hand.row == CONFIG_ROWS - 1 && config_page == 0) {
        slide_page(STEP_CONFIG_SCROLL_DOWN);
        return;
    }
    if ((buttons.repeating & BUTTON_UP) && menu_hand.row == 0 && config_page != 0) {
        slide_page(STEP_CONFIG_SCROLL_UP);
        return;
    }
    if (config_page != 0) {
        MenuConfigTwoHandMove();
    } else {
        MenuConfigHandMove();
    }
    if (buttons.pressed & BUTTON_B) {
        MenuSoundHandAlways();
        menu_step_next = STEP_MAIN_OPEN;
        menu_step = STEP_FADE_OUT;
    } else if (buttons.repeating & (BUTTON_RIGHT | BUTTON_LEFT)) {
        MenuConfigChange();
    } else if (MenuTouchValue().there) {
        touch_value(MenuTouchValue());
    } else if (!(buttons.pressed & BUTTON_A)) {
        other_page();
    } else {
        menu_row_kept = menu_hand.row;
        if (config_page != 0) {
            act_on_second_page();
        } else {
            act_on_first_page();
        }
    }
}
