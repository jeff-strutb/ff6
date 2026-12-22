/* The equipment screen's steps: the row of choices, taking a slot, taking an item, taking off. */
#include "ff6.h"

enum { BUTTON_A = 0x80, BUTTON_B = 0x80 };      /* A in the low byte at $08, B in the high byte at $09 */
enum { NOTHING_WORN = 0xFF };
enum { STEP_CHOICES = 0x36, STEP_EQUIP_SLOTS = 0x55, STEP_REMOVE_SLOTS = 0x56, STEP_ITEMS = 0x57 };

/* Writes a text of this bank. The Japanese writer takes a carry too, which only an empty text
   would hand on, and none is empty. */
static void write_text(u16 text)
{
#if JP
    MenuFrameTilesOrText(text, false);
#else
    MenuTextHere(text);
#endif
}

/* L and R change to another member; the step to open for that member is at $E0. */
static void look_at_shoulder_buttons(void)
{
#if JP
    MenuMemberSwitch();
#else
    MenuMemberSwitchSteady();
#endif
}

/* B on the slots: the hand goes back to the row of choices. */
static void back_to_choices(void)
{
    MenuSoundHandAlways();
    MenuEquipOptionsHandLayout();
    MenuEquipOptionsHandPlace();
    wr8(menu_step, STEP_CHOICES);
}

/* The hand goes to the slots; the step that follows. */
static void choose_slots(u8 step)
{
    MenuEquipSlotsHandLayout();
    MenuEquipSlotsHandPlace();
    wr8(menu_step, step);
}

/*
 * @routine C3:964F MenuTextEquip
 * WHAT IT DOES: Writes the heading "EQUIP" in the bar at the top of the equipment and relic screens.
 * HOW: A text of this bank, with the look at $29.
 * WAITS: no.
 * Entry: the text's look at $29. Exit: nothing.
 */
void MenuTextEquip(void)
{
    write_text(VER(0xA309, 0xAB0E));
}

/*
 * @routine C3:9656 MenuTextRemove
 * WHAT IT DOES: Writes the heading "REMOVE" in the same bar.
 * HOW: A text of this bank, with the look at $29.
 * WAITS: no.
 * Entry: the text's look at $29. Exit: nothing.
 */
void MenuTextRemove(void)
{
    write_text(VER(0xA311, 0xAB14));
}

/*
 * @routine C3:965D MenuTextHeadingBlank
 * WHAT IT DOES: Wipes the bar the headings stand in.
 * HOW: A text of this bank made of blanks.
 * WAITS: no.
 * Entry: the text's look at $29. Exit: nothing.
 */
void MenuTextHeadingBlank(void)
{
    write_text(VER(0xA2EA, 0xAAF1));
}

/*
 * @routine C3:9664 MenuEquipChoice
 * WHAT IT DOES: Does what was chosen in the row of the equipment screen: equip, optimum, remove, empty.
 * HOW: Jump table by the number of the choice at $4B.
 * WAITS: as the choice does.
 * Entry: nothing. Exit: nothing.
 */
void MenuEquipChoice(void)
{
    MenuEquipChoiceTable((u8)(rd8(menu_hand_number) << 1));
}

/*
 * @routine C3:9674 MenuEquipChoiceEquip
 * WHAT IT DOES: First choice: the hand goes to the slots, to put something on.
 * HOW: Slides the row of choices away, writes the heading and goes to step $55.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuEquipChoiceEquip(void)
{
    MenuGearScreenOther();
    MenuTextEquip();
    choose_slots(STEP_EQUIP_SLOTS);
}

/*
 * @routine C3:9685 MenuEquipChoiceOptimum
 * WHAT IT DOES: Second choice: puts the best equipment on.
 * HOW: Chooses it, draws the slots and figures anew, and puts the hand back on the first choice's
 * column by clearing $4D.
 * WAITS: for the part of a line outside the picture, where the multiplier may be used.
 * Entry: nothing. Exit: nothing.
 */
void MenuEquipChoiceOptimum(void)
{
    MenuEquipBest();
    MenuEquipWornDraw();
    wr8(menu_hand_column, 0);
}

/*
 * @routine C3:968E MenuEquipChoiceRemove
 * WHAT IT DOES: Third choice: the hand goes to the slots, to take something off.
 * HOW: As the first choice, with the other heading and step $56.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuEquipChoiceRemove(void)
{
    MenuGearScreenOther();
    MenuTextRemove();
    choose_slots(STEP_REMOVE_SLOTS);
}

/*
 * @routine C3:969F MenuEquipChoiceEmpty
 * WHAT IT DOES: Fourth choice: takes everything off.
 * HOW: Empties the four slots into the bag, draws anew, and clears the hand's column at $4D.
 * WAITS: for the part of a line outside the picture, where the multiplier may be used.
 * Entry: nothing. Exit: nothing.
 */
void MenuEquipChoiceEmpty(void)
{
    MenuEquipTakeAllOff();
    MenuEquipWornDraw();
    wr8(menu_hand_column, 0);
}

/*
 * @routine C3:9884 MenuStepEquipSlot
 * WHAT IT DOES: Menu step $55: the player chooses the slot to put something in.
 * HOW: A: remembers the slot at $5F, lists what the bag has for it, best first, and goes to step
 * $57; $27 says to come back here if the list is empty. B: back to the row of choices. L and R
 * open the same screen (step $7E) for another member.
 * WAITS: for a vertical blank when A is pressed.
 * Entry: nothing. Exit: nothing.
 */
void MenuStepEquipSlot(void)
{
    MenuEquipSlotsHandMove();
    MenuEquipHandNames();
    if (rd8(menu_buttons_new) & BUTTON_A) {
        MenuSoundChosen();
        wr8(menu_row_kept, rd8(menu_hand_row));
        wr8(menu_step, STEP_ITEMS);
        MenuListForSlot();
        MenuListSort();
        MenuWearListOpen();
        wr8(menu_step_next, STEP_EQUIP_SLOTS);
        MenuGearFiguresCompare();
        MenuClearLayer1();
        MenuWaitVblank();
        MenuWearListDraw();
        return;
    }
    if (rd8(menu_buttons_new + 1) & BUTTON_B) {
        back_to_choices();
        return;
    }
    wr8(menu_scratch_byte_1, 0x7E);
    look_at_shoulder_buttons();
}

/*
 * @routine C3:98CF MenuStepRemoveSlot
 * WHAT IT DOES: Menu step $56: the player chooses the slot to empty.
 * HOW: A: what is in the slot goes back to the bag and the slots and figures are drawn anew; the
 * step stays. B: back to the row of choices. L and R open step $7F for another member. The
 * slot's address is the member's record plus the slot's number, added to its low byte alone.
 * Taking off an empty slot goes through the bag as item $FF would: see MenuBagAdd.
 * WAITS: for the part of a line outside the picture when A is pressed.
 * Entry: nothing. Exit: nothing.
 */
void MenuStepRemoveSlot(void)
{
    MenuEquipSlotsHandMove();
    if (rd8(menu_buttons_new) & BUTTON_A) {
        u16 record, slot;

        MenuSoundChosen();
        record = MenuTakeUpChosenMember().y;
        slot = W(HI(record), LO(record) + rd8(menu_hand_number));
        MenuBagAdd(rd8(menu_send_second_from + 2 + slot));
        wr8(menu_send_second_from + 2 + slot, NOTHING_WORN);
        MenuEquipWornDraw();
    }
    if (rd8(menu_buttons_new + 1) & BUTTON_B) {
        back_to_choices();
        return;
    }
    wr8(menu_scratch_byte_1, 0x7F);
    look_at_shoulder_buttons();
}

/*
 * @routine C3:990F MenuStepEquipItem
 * WHAT IT DOES: Menu step $57: the player chooses the item to put on, while the figures it would
 * give are shown.
 * HOW: A: if the item does not go with what the other hand holds, the wrong sound and the mosaic.
 * Else what was worn goes to the bag, the new item comes out of it, and all is drawn anew.
 * After that, or with B, the list and the new figures are taken away and the hand goes back to
 * the slot it came from, step $55.
 * WAITS: for the part of a line outside the picture, where the multiplier may be used.
 * Entry: nothing. Exit: nothing.
 */
void MenuStepEquipItem(void)
{
    MenuWearListCursor();
    MenuGearFiguresCompare();
    if (rd8(menu_buttons_new) & BUTTON_A) {
        struct r_y16_c slot = MenuEquipMayTakeChosen();
        u8 worn, item;
        u16 number, place;

        if (!slot.c) {
            MenuSoundWrong();
            MenuFlickerStart();
            return;
        }
        MenuSoundChosen();
        worn = rd8(menu_send_second_from + 2 + slot.y);
        if (worn != NOTHING_WORN) {
            MenuBagAdd(worn);
        }
        number = rd8(menu_hand_number);
        place = rd8(menu_counted_list + number);
        item = rd8(bag_items + place);
        wr8(menu_send_second_from + 2 + slot.y, item);
        MenuBagTake(item);
        MenuEquipWornDraw();
    } else if (rd8(menu_buttons_new + 1) & BUTTON_B) {
        MenuSoundHandAlways();
    } else {
        return;
    }
    MenuNewFiguresWipe();
    wr16(menu_line_scroll_table + 7, 0x0100);
    clear8(menu_hands_shown, 0xC1);
    MenuEquipSlotsHandLayout();
    wr8(menu_hand_row, rd8(menu_row_kept));
    MenuEquipSlotsHandPlace();
    wr8(menu_step, STEP_EQUIP_SLOTS);
}
