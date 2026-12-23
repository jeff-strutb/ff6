/* The Japanese version's screen where the player says which button does what. */
#include "menu/ending_scenes.h"
#include "menu/menu_core.h"
#include "menu/menu_party.h"

#if JP
/*
 * @routine_jp C3:47AB MenuStepButtons
 * WHAT IT DOES: Left and right change the job of the button whose line the hand is on. Start puts the layout in force
 * and goes back to the settings, but only when every one of the six jobs has a button; if not, it buzzes.
 */
void MenuStepButtons(void)
{
    MenuButtonsHandMove();
    if (buttons.pressed & BUTTON_START) {
        if (!MenuButtonsCheck()) {
            MenuSoundWrong();
            MenuFlickerStart();
            return;
        }
        MenuSoundChosen();
        MenuPadsOwnLayout();
        menu_step_next = STEP_CONFIG_OPEN;
        menu_step = STEP_FADE_OUT;
        return;
    }
    if (buttons.repeating & (BUTTON_RIGHT | BUTTON_LEFT)) {
        MenuButtonsChange();
    } else if (MenuTouchValue().there) {
        MenuButtonsTouch(MenuTouchValue());
    }
}

/*
 * @routine_jp C3:4A2C MenuButtonsDraw
 * WHAT IT DOES: Draws the button screen: two windows, the headings and names of the lines, and the seven lines of jobs.
 */
void MenuButtonsDraw(void)
{
    enum { HEADINGS = 8, LINES = 7 };

    MenuWindow(&party_boxes[PARTY_BOX_BUTTONS]);
    MenuWindow(&party_boxes[PARTY_BOX_BUTTONS + 1]);
    MenuClearMap(LAYER_1, SCREEN_FIRST);
    MenuClearMap(LAYER_1, SCREEN_BELOW);
    MenuClearMap(LAYER_3, SCREEN_FIRST);
    MenuClearMap(LAYER_3, SCREEN_RIGHT);
    MenuTextList(&party_texts, PARTY_TEXT_BUTTONS_HEADINGS, HEADINGS, LETTERS_3_BLUE);
    MenuTextList(&party_texts, PARTY_TEXT_BUTTONS_NAMES, LINES, LETTERS_3_BLUE);
    for (u8 line = 0; line < LINES; line++) {
        MenuButtonsLine(line);
    }
}

/*
 * @routine_jp C3:4A84 MenuButtonsLineSpacing
 * WHAT IT DOES: Spreads the text lines of this screen.
 */
void MenuButtonsLineSpacing(void)
{
    picture_lines_off(NSHVC_LINE_WIN2_LEFT);
    picture_lines_off(NSHVC_LINE_WIN2_RIGHT);
    picture_lines_off(NSHVC_LINE_SCROLL_Y + LAYER_1);
    menu_lines(NSHVC_LINE_SCROLL_Y + LAYER_3, buttons_lines);
}
#endif
