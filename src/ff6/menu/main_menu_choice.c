/* The main menu: what each choice in its list does, and the way over to the party's order. */
#include "ff6.h"

/* Steps of the menu loop these routines ask for. */
enum {
    STEP_FADE_OUT = 0x00,
    STEP_CHOOSE_MEMBER = 0x06,
    STEP_ITEMS_OPEN = 0x07,
    STEP_SETTINGS_OPEN = 0x0D,
    STEP_ORDER_FIRST = 0x0F,
    STEP_SAVE_OPEN = 0x13,
    STEP_MAIN_OPEN = 0x04,
    STEP_SCROLL_SIDEWAYS = 0x65
};

/* Bits of $46: which hands are drawn. */
enum { HAND_CHOSEN = 0x01, HAND_LIST = 0x02, HAND_MEMBER = 0x04 };

enum { BUTTON_B = 0x80 };

/*
 * @routine C3:2966 MenuStepGearOfAllLeave
 * WHAT IT DOES: Step $39: the screen that shows what the whole party wears; B goes back to the
 * main menu.
 * HOW: The fade out is the next step, the opening of the main menu the one after.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuStepGearOfAllLeave(void)
{
    if (rd8(menu_buttons_new + 1) & BUTTON_B) {
        MenuSoundHandAlways();
        wr8(menu_step_next, STEP_MAIN_OPEN);
        wr8(menu_step, STEP_FADE_OUT);
    }
}

/*
 * @routine C3:2E62 MenuMainChoose
 * WHAT IT DOES: A was pressed in the main menu: does what the choice under the hand asks for.
 * HOW: The choice is kept at $25; jump table of seven.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuMainChoose(void)
{
    u8 choice = rd8(menu_hand_number);

    wr8(menu_main_choice, choice);
    MenuMainChoiceTable((u8)(choice << 1));
}

/*
 * @routine C3:2E7A MenuMainSettings
 * WHAT IT DOES: Main menu choice 5, Config: goes to the settings screen.
 * HOW: Fade out, then step $0D, with the screen's page at $5F back to 0.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuMainSettings(void)
{
    MenuSoundChosen();
    wr8(menu_row_kept, 0);
    wr8(menu_step, STEP_FADE_OUT);
    wr8(menu_step_next, STEP_SETTINGS_OPEN);
}

/*
 * @routine C3:2E86 MenuMainItems
 * WHAT IT DOES: Main menu choice 0, Item: goes to the bag.
 * HOW: Fade out, then step $07.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuMainItems(void)
{
    MenuSoundChosen();
    wr8(menu_step, STEP_FADE_OUT);
    wr8(menu_step_next, STEP_ITEMS_OPEN);
}

/*
 * @routine C3:2E90 MenuMainForMember
 * WHAT IT DOES: Main menu choices 1 to 4, Skills, Equip, Relic and Status: a party member is to
 * be chosen first.
 * HOW: Ends the hand in the list, starts the one beside the members, leaves a blinking hand on
 * the choice, and goes on with step $06.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuMainForMember(void)
{
    MenuSoundChosen();
    clear8(menu_hands_shown, HAND_LIST);
    MenuMemberPlaces();
    (void)MenuTaskStart(0, at_MenuMemberHandTask);
    MenuChosenHandStart();
    wr8(menu_step, STEP_CHOOSE_MEMBER);
}

/*
 * @routine C3:2EAA MenuMainSave
 * WHAT IT DOES: Main menu choice 6, Save: goes to the saved games, where saving is allowed.
 * HOW: Bit 7 of $0201 allows it; without it the wrong choice sound and flicker. The steps to
 * come back by are noted at $9E (after a save: the save screen again) and $9F (the main menu).
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuMainSave(void)
{
    enum { SAVING_ALLOWED = 0x80 };

    if (!(rd8(menu_operand) & SAVING_ALLOWED)) {
        MenuSoundWrong();
        MenuFlickerStart();
        return;
    }
    MenuSoundChosen();
    wr8(menu_step, STEP_FADE_OUT);
    wr8(menu_step_next, STEP_SAVE_OPEN);
    wr8(menu_screen_value_2, STEP_SAVE_OPEN);
    wr8(menu_step_save_left, STEP_MAIN_OPEN);
}

/*
 * @routine C3:2EC6 MenuMainToOrder
 * WHAT IT DOES: Left was pressed in the main menu: goes over to the party's order.
 * HOW: Ends the hand in the list and starts the one beside the members. The screen then
 * scrolls for six frames by 12 dots each (step $65, which adds $9C to the scroll), and step
 * $0F follows.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuMainToOrder(void)
{
    enum { SCROLL_STEP = 0xFFF4, SCROLL_FRAMES = 6 };
    clear8(menu_hands_shown, HAND_LIST);
    MenuMemberPlaces();
    (void)MenuTaskStart(0, at_MenuMemberHandTask);
    wr8(menu_wait_frames, SCROLL_FRAMES);
    wr16(menu_slide_speed, SCROLL_STEP);
    clear8(menu_hands_shown, HAND_CHOSEN | HAND_MEMBER);
    wr8(menu_step_next, STEP_ORDER_FIRST);
    wr8(menu_step, STEP_SCROLL_SIDEWAYS);
}
