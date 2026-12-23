/* The main menu: what each choice in its list does, and the way over to the party's order. */
#include "menu/ending_scenes.h"
#include "menu/menu_core.h"
#include "menu/menu_gear.h"
#include "menu/menu_items.h"
#include "menu/menu_party.h"

/*
 * @routine C3:2966 MenuStepGearOfAllLeave
 * WHAT IT DOES: The screen that shows what the whole party wears; B goes back to the main menu.
 */
void MenuStepGearOfAllLeave(void)
{
    if (buttons.pressed & BUTTON_B) {
        MenuSoundHandAlways();
        menu_step_next = STEP_MAIN_OPEN;
        menu_step = STEP_FADE_OUT;
    }
}

/* Fades out to another screen. */
static void open_screen(MenuStep step)
{
    MenuSoundChosen();
    menu_step = STEP_FADE_OUT;
    menu_step_next = step;
}

/*
 * @routine C3:2E90 MenuMainForMember
 * WHAT IT DOES: Skills, Equip, Relic and Status: a party member is to be chosen first. A blinking hand stays on the
 * choice.
 */
static void choose_member(void)
{
    MenuSoundChosen();
    menu_hands_shown &= (u8)~HAND_MAIN;
    MenuMemberPlaces();
    MenuTaskStart(TASKS_FRONT, MenuMemberHandTask);
    MenuChosenHandStart();
    menu_step = STEP_MEMBER_CHOOSE;
}

/*
 * @routine C3:2EAA MenuMainSave
 * WHAT IT DOES: Save: goes to the saved games, where saving is allowed. After a save its screen comes again; the main
 * menu when it is given up.
 */
static void save(void)
{
    if (!(menu_request.operand & MENU_MAY_SAVE)) {
        MenuSoundWrong();
        MenuFlickerStart();
        return;
    }
    open_screen(STEP_SAVE_OPEN);
    menu_step_saved = STEP_SAVE_OPEN;
    menu_step_save_left = STEP_MAIN_OPEN;
}

/*
 * @routine C3:2E62 MenuMainChoose
 * @routine C3:2E7A MenuMainSettings
 * @routine C3:2E86 MenuMainItems
 * WHAT IT DOES: A was pressed in the main menu: does what the choice under the hand asks for. The settings open with
 * the hand on their first row.
 */
void MenuMainChoose(void)
{
    enum { CHOICE_ITEMS = 0, CHOICE_SETTINGS = 5, CHOICE_SAVE = 6 };

    menu_main_choice = menu_hand.number;
    switch (menu_main_choice) {
    case CHOICE_ITEMS:
        open_screen(STEP_ITEM_OPEN);
        break;
    case CHOICE_SETTINGS:
        menu_row_kept = 0;
        open_screen(STEP_CONFIG_OPEN);
        break;
    case CHOICE_SAVE:
        save();
        break;
    default:
        choose_member();
        break;
    }
}

/*
 * @routine C3:2EC6 MenuMainToOrder
 * WHAT IT DOES: Left was pressed in the main menu: goes over to the party's order. The hand in the list ends, the one
 * beside the members starts, and the screen slides as far as the members stand on the other screens that have them at
 * the right. The original went 8 dots further, which cut the members' window off at its right edge.
 */
void MenuMainToOrder(void)
{
    enum { SLIDE_DOTS = -8, SLIDE_FRAMES = 8 };

    menu_hands_shown &= (u8)~HAND_MAIN;
    MenuMemberPlaces();
    MenuTaskStart(TASKS_FRONT, MenuMemberHandTask);
    menu_wait_frames = SLIDE_FRAMES;
    menu_slide_speed = SLIDE_DOTS;
    menu_hands_shown &= (u8)~(HAND_CHOSEN | HAND_SECOND);
    menu_step_next = STEP_ORDER_FIRST;
    menu_step = STEP_SLIDE_ACROSS;
}
