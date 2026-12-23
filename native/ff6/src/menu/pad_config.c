/* The settings' screen that says which controller each party member obeys. */
#include "menu/ending_scenes.h"
#include "menu/menu_core.h"
#include "menu/menu_gear.h"
#include "menu/menu_party.h"

/*
 * @routine C3:47B4 MenuPadsLineFirst
 * @routine C3:47DF MenuPadsFirstTextOne
 * @routine C3:47E8 MenuPadsFirstTextTwo
 * @routine C3:47F0 MenuPadsFirstEnd
 * @routine C3:47F1 MenuPadsLineSecond
 * @routine C3:481C MenuPadsSecondTextOne
 * @routine C3:4825 MenuPadsSecondTextTwo
 * @routine C3:482D MenuPadsSecondEnd
 * @routine C3:482E MenuPadsLineThird
 * @routine C3:4859 MenuPadsThirdTextOne
 * @routine C3:4862 MenuPadsThirdTextTwo
 * @routine C3:486A MenuPadsThirdEnd
 * @routine C3:486B MenuPadsLineFourth
 * @routine C3:4896 MenuPadsFourthTextOne
 * @routine C3:489F MenuPadsFourthTextTwo
 * @routine C3:48A7 MenuPadsFourthEnd
 * WHAT IT DOES: Draws a member's name and the two controllers, his own in white. Nothing for an empty place.
 */
static void draw_member(u8 member)
{
    enum { NAME_COLUMN = 3, FIRST_ROW = 14, ROWS_APART = 2 };
    unsigned pads = PARTY_TEXT_PADS + 2u * member;
    bool second = (game.settings.second_pad_members >> member & 1) != 0;

    if (menu_party[member].character == NULL) {
        return;
    }
    menu_member = menu_party[member].character;
    MenuNameDraw(MENU_PLACE(LAYER_3, NAME_COLUMN, (u8)(FIRST_ROW + ROWS_APART * member)), menu_member, LETTERS_WHITE);
    MenuTextHere(&party_texts, pads, second ? LETTERS_3_GREY : LETTERS_WHITE);
    MenuTextHere(&party_texts, pads + 1, second ? LETTERS_WHITE : LETTERS_3_GREY);
}

/*
 * @routine C3:46F5 MenuPadsDraw
 * WHAT IT DOES: Draws the controller screen: its window, the heading and the four members.
 */
static void draw_pads(void)
{
    enum { LETTERS_HEADING = 4 };

    MenuWindow(&party_boxes[PARTY_BOX_PADS]);
    MenuTextHere(&party_texts, PARTY_TEXT_PADS_HEADING, LETTERS_HEADING);
    for (u8 member = 0; member < MENU_MEMBERS; member++) {
        draw_member(member);
    }
}

/*
 * @routine C3:48A8 MenuPadsMaskOn
 * @routine_jp C3:47E2 MenuStepPadsOpenOwn
 * WHAT IT DOES: Opens the screen with each member's controller, and keeps what lies outside of its window from being
 * seen.
 */
static void open_pads(void)
{
    MenuScreenOff();
    draw_pads();
    config_mask(pads_mask_lines);
    MenuPadHandLayout();
    MenuPadHandPlace();
    MenuHandTaskStart();
    menu_step = STEP_FADE_IN;
    menu_step_next = STEP_PADS;
    MenuScreenOn();
}

/*
 * @routine C3:46AD MenuStepPadsOpen
 * WHAT IT DOES: In English: opens the screen with each member's controller. In Japanese: opens the screen where
 * the buttons get their jobs; the other one is opened by MenuStepPadsOpenOwn there.
 */
void MenuStepPadsOpen(void)
{
    if (!JP) {
        open_pads();
        return;
    }
    MenuScreenOff();
    MenuButtonsDraw();
    MenuButtonsLineSpacing();
    MenuButtonsHandLayout();
    MenuButtonsHandPlace();
    MenuHandTaskStart();
    menu_step = STEP_FADE_IN;
    menu_step_next = STEP_BUTTONS;
    MenuScreenOn();
}

void MenuStepPadsOpenOwn(void)
{
    open_pads();
}

/*
 * @routine C3:4717 MenuPadsChange
 * @routine C3:4732 MenuPadsChangeFirst
 * @routine C3:4751 MenuPadsChangeSecond
 * @routine C3:4772 MenuPadsChangeThird
 * @routine C3:4793 MenuPadsChangeFourth
 * WHAT IT DOES: Left or right was pressed: right gives the member under the hand the second controller, left the first.
 * Nothing for an empty place.
 */
static void change_pad(bool to_second)
{
    u8 member = menu_hand.number;
    u8 bit = (u8)(1 << member);

    if (menu_party[member].character == NULL) {
        return;
    }
    MenuSoundHand();
    if (to_second) {
        game.settings.second_pad_members |= bit;
    } else {
        game.settings.second_pad_members &= (u8)~bit;
    }
    draw_member(member);
}

/* A finger is on one of the two. */
static void touch_pad(MenuTouched at)
{
    enum { LETTER_DOTS = 8, DOTS_BEFORE = 8 };
    bool second = at.column >= party_texts.texts[PARTY_TEXT_PADS + 1].x * LETTER_DOTS - DOTS_BEFORE;

    if (second != ((game.settings.second_pad_members >> menu_hand.number & 1) != 0)) {
        change_pad(second);
    }
}

/*
 * @routine C3:46CA MenuStepPads
 * WHAT IT DOES: Left and right give the member under the hand the first or the second controller; B or Start goes back
 * to the settings.
 */
void MenuStepPads(void)
{
    MenuPadHandMove();
    if (buttons.pressed & (BUTTON_START | BUTTON_B)) {
        MenuSoundHandAlways();
        menu_step_next = STEP_CONFIG_OPEN;
        menu_step = STEP_FADE_OUT;
        return;
    }
    if (buttons.repeating & (BUTTON_RIGHT | BUTTON_LEFT)) {
        change_pad((buttons.repeating & BUTTON_RIGHT) != 0);
    } else if (MenuTouchValue().there) {
        touch_pad(MenuTouchValue());
    }
}
