/* equip_steps.c: the equipment screen's steps: the row of choices, taking a slot, taking an item, taking off. */
#include "data/menu_gear_tables.h"
#include "menu/ending_scenes.h"
#include "menu/menu_gear.h"
#include "menu/menu_items.h"

/* In the US version the screen waits until the blur of a wrong choice is over. */
void menu_gear_other_member(MenuStep reopen)
{
#if JP
    MenuMemberSwitch(reopen);
#else
    MenuMemberSwitchSteady(reopen);
#endif
}

/* B on the slots: the hand goes back to the row of choices. */
static void back_to_choices(void)
{
    MenuSoundHandAlways();
    MenuEquipOptionsHandLayout();
    MenuEquipOptionsHandPlace();
    menu_step = STEP_EQUIP_OPTIONS;
}

/*
 * @routine C3:964F MenuTextEquip
 * WHAT IT DOES: Writes the heading "EQUIP" in the bar at the top of the equipment and relic screens.
 */
void MenuTextEquip(void)
{
    MenuTextHere(&menu_gear_texts, GEAR_TEXT_EQUIP, LETTERS_3_BLUE);
}

/*
 * @routine C3:9656 MenuTextRemove
 * WHAT IT DOES: Writes the heading "REMOVE" in the same bar.
 */
void MenuTextRemove(void)
{
    MenuTextHere(&menu_gear_texts, GEAR_TEXT_REMOVE, LETTERS_3_BLUE);
}

/*
 * @routine C3:965D MenuTextHeadingBlank
 * WHAT IT DOES: Wipes the bar the headings stand in.
 */
void MenuTextHeadingBlank(void)
{
    MenuTextHere(&menu_gear_texts, GEAR_TEXT_BLANK, LETTERS_WHITE);
}

/* The hand goes to the slots; the step that follows. */
static void choose_slots(MenuStep step)
{
    MenuEquipSlotsHandLayout();
    MenuEquipSlotsHandPlace();
    menu_step = step;
}

/*
 * @routine C3:9674 MenuEquipChoiceEquip
 * WHAT IT DOES: First choice: the hand goes to the slots, to put something on.
 */
static void MenuEquipChoiceEquip(void)
{
    MenuGearScreenOther();
    MenuTextEquip();
    choose_slots(STEP_EQUIP_SLOT);
}

/*
 * @routine C3:9685 MenuEquipChoiceOptimum
 * WHAT IT DOES: Second choice: puts the best equipment on; the hand goes back to the first choice.
 */
static void MenuEquipChoiceOptimum(void)
{
    MenuEquipBest();
    MenuEquipWornDraw();
    menu_hand.column = 0;
}

/*
 * @routine C3:968E MenuEquipChoiceRemove
 * WHAT IT DOES: Third choice: the hand goes to the slots, to take something off.
 */
static void MenuEquipChoiceRemove(void)
{
    MenuGearScreenOther();
    MenuTextRemove();
    choose_slots(STEP_REMOVE_SLOT);
}

/*
 * @routine C3:969F MenuEquipChoiceEmpty
 * WHAT IT DOES: Fourth choice: takes everything off; the hand goes back to the first choice.
 */
static void MenuEquipChoiceEmpty(void)
{
    MenuEquipTakeAllOff();
    MenuEquipWornDraw();
    menu_hand.column = 0;
}

/*
 * @routine C3:9664 MenuEquipChoice
 * WHAT IT DOES: Does what was chosen in the row of the equipment screen: equip, optimum, remove, empty.
 */
void MenuEquipChoice(void)
{
    static void (*const choices[])(void) = {
        MenuEquipChoiceEquip, MenuEquipChoiceOptimum, MenuEquipChoiceRemove, MenuEquipChoiceEmpty
    };

    choices[menu_hand.number]();
}

/*
 * @routine C3:9884 MenuStepEquipSlot
 * WHAT IT DOES: STEP_EQUIP_SLOT: the player chooses the slot to put something in.
 * HOW: A lists what the bag has for it, best first, and goes to that list; if it is empty the step comes back here. B
 * goes back to the row of choices. L and R open the same screen for another member.
 */
Flow MenuStepEquipSlot(void)
{
    enum { START, LIST_CLEARED };
    FlowStep *step = FLOW_ENTER_PLAIN();

    switch (step->at) {
    case START:
        MenuEquipSlotsHandMove();
        MenuEquipHandNames();
        if (buttons.pressed & BUTTON_A) {
            MenuSoundChosen();
            menu_row_kept = menu_hand.row;
            menu_step = STEP_EQUIP_ITEM;
            MenuListForSlot(menu_hand.number);
            MenuListSort();
            MenuWearListOpen();
            menu_step_next = STEP_EQUIP_SLOT;
            MenuGearFiguresCompare();
            MenuClearMap(LAYER_1, SCREEN_FIRST);
            step->at = LIST_CLEARED;
            return flow_wait();
        }
        if (buttons.pressed & BUTTON_B) {
            back_to_choices();
        } else {
            menu_gear_other_member(STEP_EQUIP_SLOTS_OPEN);
        }
        break;
    case LIST_CLEARED:
        MenuWearListDraw();
        break;
    }
    return flow_done();
}

/*
 * @routine C3:98CF MenuStepRemoveSlot
 * WHAT IT DOES: STEP_REMOVE_SLOT: the player chooses the slot to empty.
 * HOW: A gives what is in the slot back to the bag and stays. B goes back to the row of choices. L and R open the same
 * screen for another member.
 */
void MenuStepRemoveSlot(void)
{
    MenuEquipSlotsHandMove();
    if (buttons.pressed & BUTTON_A) {
        MenuSoundChosen();
        menu_gear_to_bag(&MenuTakeUpChosenMember()->gear[menu_hand.number]);
        MenuEquipWornDraw();
    }
    if (buttons.pressed & BUTTON_B) {
        back_to_choices();
        return;
    }
    menu_gear_other_member(STEP_REMOVE_SLOTS_OPEN);
}

/*
 * @routine C3:990F MenuStepEquipItem
 * @routine C3:9A4A MenuEquipSlotPlace
 * WHAT IT DOES: STEP_EQUIP_ITEM: the player chooses the item to put on, while the figures it would give are shown.
 * HOW: A item that does not go with what the other hand holds is refused, with a blur. Else what was worn goes to the
 * bag and the new item comes out of it. After that, or with B, the list and the new figures go and the hand is on the
 * slot again.
 */
void MenuStepEquipItem(void)
{
    MenuWearListCursor();
    MenuGearFiguresCompare();
    if (buttons.pressed & BUTTON_A) {
        Character *member = MenuTakeUpChosenMember();
        u8 item;

        if (!MenuEquipMayTake(menu_hand.number, menu_row_kept)) {
            MenuSoundWrong();
            MenuFlickerStart();
            return;
        }
        MenuSoundChosen();
        if (member->gear[menu_row_kept] != NOTHING) {
            MenuBagAdd(member->gear[menu_row_kept]);
        }
        item = menu_gear_list_item(menu_hand.number);
        member->gear[menu_row_kept] = item;
        MenuBagTake(item);
        MenuEquipWornDraw();
    } else if (buttons.pressed & BUTTON_B) {
        MenuSoundHandAlways();
    } else {
        return;
    }
    MenuNewFiguresWipe();
    MenuGearListShow(false);
    menu_hands_shown &= (u8)~(HAND_CHOSEN | ARROWS);
    MenuEquipSlotsHandLayout();
    menu_hand.row = menu_row_kept;
    MenuEquipSlotsHandPlace();
    menu_step = STEP_EQUIP_SLOT;
}
