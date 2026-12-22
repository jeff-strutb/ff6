/* The relic screen: opening it, its steps, and what follows when relics change the hands' use. */
#include "ff6.h"

enum { BUTTON_A = 0x80, BUTTON_B = 0x80 };      /* A in the low byte at $08, B in the high byte at $09 */
enum { NOTHING_WORN = 0xFF };
enum {
    STEP_FADE_IN = 0x01, STEP_RELIC_CHOICES = 0x59, STEP_RELIC_SLOTS = 0x5A, STEP_RELIC_ITEMS = 0x5B,
    STEP_RELIC_REMOVE = 0x5C, STEP_EQUIPMENT_CHANGED = 0x6C
};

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
    MenuRelicOptionsHandLayout();
    MenuRelicOptionsHandPlace();
    wr8(menu_step, STEP_RELIC_CHOICES);
}

/* The member's record plus a slot's number, added to its low byte alone. $23 is still to be added. */
static u16 relic_slot(u32 number_at)
{
    u16 record = MenuTakeUpChosenMember().y;

    return W(HI(record), LO(record) + rd8(number_at));
}

/*
 * @routine C3:9E0F MenuEquipSend
 * WHAT IT DOES: Asks for two maps of the equipment screen to be sent at the vertical blanks.
 * HOW: Sets both blocks of the sending.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuEquipSend(void)
{
    MenuSendSecondLayer3();
    MenuSendFirstLayer1();
}

/*
 * @routine C3:9E14 MenuRelicSend
 * WHAT IT DOES: Asks for the relic screen's maps, and by turns for the picture of the description.
 * HOW: The first block is the first layer's map. The second is the third layer's map when bit 0 of
 * the clock at $021E is set, else the letters of the description.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuRelicSend(void)
{
    MenuSendFirstLayer1();
    if (rd8(play_time_frames) & 0x01) {
        MenuSendSecondLayer3();
    } else {
        MenuLetterStripAsk();
    }
}

/*
 * @routine C3:9E23 MenuSendSecondLayer3
 * WHAT IT DOES: Makes the map at $7E:7849 the second block sent at each vertical blank.
 * HOW: Goes to video address $4000, $0880 bytes of it.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuSendSecondLayer3(void)
{
    enum { MAP = 0x7E7849, BYTES = 0x0880 };

    wr16(menu_send_second_to, 0x4000);
    wr16(menu_send_second_from, PTR(MAP));
    wr8(menu_send_second_from + 2, BANK(MAP));
    wr16(menu_send_second_size, BYTES);
}

/*
 * @routine C3:9E37 MenuSendFirstLayer1
 * WHAT IT DOES: Makes the map at $7E:3849 the first block sent at each vertical blank.
 * HOW: Goes to video address 0, $0800 bytes of it.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuSendFirstLayer1(void)
{
    enum { MAP = 0x7E3849, BYTES = 0x0800 };

    wr16(menu_send_first_to, 0x0000);
    wr16(menu_send_first_from, PTR(MAP));
    wr8(menu_send_first_from + 2, BANK(MAP));
    wr16(menu_send_first_size, BYTES);
}

/*
 * @routine C3:9E4B MenuStepRelicOpen
 * WHAT IT DOES: Menu step $58: opens the relic screen of the chosen member.
 * HOW: The shared beginning and the shared end.
 * WAITS: for a vertical blank, at the end.
 * Entry: the member's place in the party at $28. Exit: nothing.
 */
void MenuStepRelicOpen(void)
{
    MenuRelicReady();
    MenuRelicFinish();
}

/*
 * @routine C3:9E50 MenuRelicReady
 * WHAT IT DOES: Begins a relic screen: screen off, scrolling set up, the description line made
 * ready, the cursor on the row of choices.
 * HOW: Bit 4 of $45 keeps the description from being written for now; $99 is cleared, which later
 * tells that relics have changed the use of the hands.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuRelicReady(void)
{
    MenuScreenOff();
    MenuWindowMaskStop();
    wr8(menu_list_first_row, 0);
    wr8(menu_list_map_row, 0);
    set8(menu_mode_flags, 0x10);
    wr8(menu_screen_value_1, 0);
    MenuDescriptionReady();
    MenuGearLineSpacing();
    MenuRelicOptionsHandLayout();
    MenuRelicOptionsHandPlace();
    MenuHandTaskStart();
}

/*
 * @routine C3:9E6F MenuRelicFinish
 * WHAT IT DOES: Draws the relic screen and lets it fade in, to step $59.
 * HOW: Draws, then sets the two steps.
 * WAITS: for a vertical blank.
 * Entry: nothing. Exit: nothing.
 */
void MenuRelicFinish(void)
{
    MenuRelicScreenDraw();
    wr8(menu_step, STEP_FADE_IN);
    wr8(menu_step_next, STEP_RELIC_CHOICES);
    MenuScreenOn();
}

/*
 * @routine C3:9E7D MenuStepRelicSlotsOpen
 * WHAT IT DOES: Menu step $79: opens the relic screen straight at the slots, under "EQUIP".
 * HOW: Used when L or R changes the member; step $5A follows.
 * WAITS: for a vertical blank, at the end.
 * Entry: the member's place in the party at $28. Exit: nothing.
 */
void MenuStepRelicSlotsOpen(void)
{
    MenuRelicSlotsReady();
    MenuTextEquip();
    MenuRelicSlotsCursor();
    MenuRelicFinishOpening(STEP_RELIC_SLOTS);
}

/*
 * @routine C3:9E8B MenuStepRelicRemoveOpen
 * WHAT IT DOES: Menu step $7A: opens the relic screen straight at the slots, under "REMOVE".
 * HOW: As step $79, with step $5C to follow.
 * WAITS: for a vertical blank, at the end.
 * Entry: the member's place in the party at $28. Exit: nothing.
 */
void MenuStepRelicRemoveOpen(void)
{
    MenuRelicSlotsReady();
    MenuTextRemove();
    MenuRelicSlotsCursor();
    MenuRelicFinishOpening(STEP_RELIC_REMOVE);
}

/*
 * @routine C3:9E99 MenuRelicSlotsReady
 * WHAT IT DOES: Draws the relic screen for choosing a slot: the row of choices is out of sight.
 * HOW: The plain beginning and drawing, the two maps to send, then the change that hides the choices.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuRelicSlotsReady(void)
{
    MenuRelicReady();
    MenuRelicScreenDraw();
    MenuSendFirstLayer1();
    MenuSendSecondLayer3();
    MenuGearScreenOther();
}

/*
 * @routine C3:9EA8 MenuRelicSlotsCursor
 * WHAT IT DOES: Puts the cursor on the relic slots and asks for a fade in.
 * HOW: Takes in the slots' cursor data and places the cursor by them.
 * WAITS: no.
 * Entry: nothing. Exit: carry as the cursor routine leaves it.
 */
bool MenuRelicSlotsCursor(void)
{
    bool carry;

    MenuRelicSlotsHandLayout();
    carry = MenuRelicSlotsHandPlace();
    wr8(menu_step, STEP_FADE_IN);
    return carry;
}

/*
 * @routine C3:9EB3 MenuRelicFinishOpening
 * WHAT IT DOES: Names the step that follows the fade in and lets the picture come on.
 * HOW: Sets $27.
 * WAITS: for a vertical blank.
 * Entry: the step. Exit: nothing.
 */
void MenuRelicFinishOpening(u8 a)
{
    wr8(menu_step_next, a);
    MenuScreenOn();
}

/*
 * @routine C3:9EB8 MenuStepRelicChoices
 * WHAT IT DOES: Menu step $59: the row of choices of the relic screen, equip or remove.
 * HOW: A does what was chosen. B leaves the screen, by way of the check whether the equipment has
 * to be changed as well; the original then goes on into the part for L and R. Those open step
 * $58 for another member, after the same check.
 * WAITS: for the part of a line outside the picture, if equipment is changed.
 * Entry: nothing. Exit: nothing.
 */
void MenuStepRelicChoices(void)
{
    MenuSendSecondLayer3();
    MenuGearScreenTop();
    MenuRelicOptionsWrite();
    MenuRelicOptionsHandMove();
    if (rd8(menu_buttons_new) & BUTTON_A) {
        MenuSoundChosen();
        MenuRelicChoice();
        return;
    }
    if (rd8(menu_buttons_new + 1) & BUTTON_B) {
        MenuSoundHandAlways();
        MenuRelicLeave();
    }
    MenuRelicNoteStep();
    wr8(menu_scratch_byte_1, 0x58);
    look_at_shoulder_buttons();
}

/*
 * @routine C3:9EE6 MenuRelicNoteStep
 * WHAT IT DOES: Notes the step the relic screen is at, for the place of the notice about equipment.
 * HOW: Copies $26 to $D1.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuRelicNoteStep(void)
{
    wr8(relic_step_before, rd8(menu_step));
}

/*
 * @routine C3:9EEB MenuRelicLeave
 * WHAT IT DOES: Leaves a member's relics: back to the main menu, or, if a relic that changes the use
 * of the hands was put on or taken off, to the notice that the equipment is changed.
 * HOW: Character $0D is never asked. The notice stays for up to 240 frames, step $6C, and step
 * $6D or $6E follows, which equips the best or takes all off.
 * WAITS: no.
 * Entry: the relics worn on opening at $B0. Exit: $99 is not 0 if the notice
 * comes.
 */
void MenuRelicLeave(void)
{
    enum { UMARO = 0x0D, STEP_MAIN_OPEN = 0x04, NOTICE_FRAMES = 0xF0 };
    u16 record;

    MenuGearSumsUp();
    record = MenuTakeUpChosenMember().y;
    if (rd8(zero_word + record) != UMARO) {
        MenuRelicChangeCheck();
        if (rd8(menu_screen_value_1) != 0) {
            clear8(menu_hands_shown, 0x06);
            MenuSendFirstLayer1();
            MenuSendSecondLayer3();
            MenuRelicNotice();
            wr8(menu_swap_wait, NOTICE_FRAMES);
            wr8(menu_step, STEP_EQUIPMENT_CHANGED);
            return;
        }
    }
    wr8(menu_step_next, STEP_MAIN_OPEN);
    wr8(menu_step, 0);
}

/*
 * @routine C3:9F1C MenuRelicNotice
 * WHAT IT DOES: Writes the notice "Equipment changed" with "Optimum" or "Empty", and sets the step
 * that does it.
 * HOW: The player's setting, bit 4 of $1D4E: set, everything is taken off (step $6E); clear, the
 * best is put on ($6D). The second text's place depends on the step noted at $D1: two lines
 * higher from the row of choices.
 * WAITS: no.
 * Entry: the text's look at $29. Exit: nothing.
 */
void MenuRelicNotice(void)
{
    enum { TAKE_ALL_OFF = 0x10, STEP_EQUIP_BEST = 0x6D, STEP_EQUIP_EMPTY = 0x6E };

    MenuTextHeadingBlank();
    write_text(VER(0xA40F, 0xAC33));
    if (rd8(config_display) & TAKE_ALL_OFF) {
        wr8(menu_step_next, STEP_EQUIP_EMPTY);
        if (rd8(relic_step_before) == STEP_RELIC_CHOICES) {
            write_text(VER(0xA3EB, 0xAC03));
        } else {
            write_text(VER(0xA3FD, 0xAC1B));
        }
        return;
    }
    wr8(menu_step_next, STEP_EQUIP_BEST);
    if (rd8(relic_step_before) == STEP_RELIC_CHOICES) {
        write_text(VER(0xA3F3, 0xAC0E));
    } else {
        write_text(VER(0xA405, 0xAC26));
    }
}

/* Whether a relic changes what the hands and the body may carry. */
static bool changes_equipment(u8 relic)
{
    enum { GAUNTLET = 0xD0, GENJI_GLOVE = 0xD1, MERIT_AWARD = 0xDA };

    return relic == GENJI_GLOVE || relic == GAUNTLET || relic == MERIT_AWARD;
}

/*
 * @routine C3:9F5C MenuRelicChangeCheck
 * WHAT IT DOES: Finds out whether the change of relics means that the equipment must be changed.
 * HOW: If both relics are the ones worn when the screen was opened, no. Else yes if one of the old
 * or of the new ones is the Gauntlet, the Genji Glove or the Merit Award, even if that one stayed
 * on. The same two relics changed about count as a change.
 * WAITS: no.
 * Entry: the relics worn on opening at $B0. Exit: $99 is 1 for yes, 0 for no.
 */
void MenuRelicChangeCheck(void)
{
    u16 record = MenuTakeUpChosenMember().y;
    u8 worn = rd8(menu_blank_count + record);
    bool same = worn == rd8(menu_relic_first_before);

    if (same) {
        worn = rd8(menu_frame_ready + record);
        same = worn == rd8(menu_relic_second_before);
    }
    if (!same && (changes_equipment(rd8(menu_relic_first_before)) || changes_equipment(rd8(menu_relic_second_before)) ||
                  changes_equipment(rd8(menu_blank_count + record)) || changes_equipment(rd8(menu_frame_ready + record)))) {
        wr8(menu_screen_value_1, 1);
    } else {
        wr8(menu_screen_value_1, 0);
    }
}

/*
 * @routine C3:9FB1 MenuStepRelicNotice
 * WHAT IT DOES: Menu step $6C: shows the notice about the equipment until its time is up or a button
 * is pressed.
 * HOW: $22 counts frames. L, R or B end it early. Step 0, the fade out, comes next.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuStepRelicNotice(void)
{
    enum { BUTTON_R = 0x10, BUTTON_L = 0x20 };

    if (rd8(menu_swap_wait) == 0) {
        wr8(menu_step, 0);
        return;
    }
    (void)dec8(menu_swap_wait);
    if ((rd8(menu_buttons_new) & BUTTON_R) || (rd8(menu_buttons_new) & BUTTON_L) || (rd8(menu_buttons_new + 1) & BUTTON_B)) {
        wr8(menu_step, 0);
    }
}

/*
 * @routine C3:9FCF MenuRelicChoice
 * WHAT IT DOES: Does what was chosen in the row of the relic screen: equip or remove.
 * HOW: Jump table by the number of the choice at $4B.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuRelicChoice(void)
{
    MenuRelicChoiceTable((u8)(rd8(menu_hand_number) << 1));
}

/* The hand goes to the relic slots; the step that follows. */
static void choose_slots(u8 step)
{
    MenuRelicSlotsHandLayout();
    MenuRelicSlotsHandPlace();
    wr8(menu_step, step);
}

/*
 * @routine C3:9FDB MenuRelicChoiceEquip
 * WHAT IT DOES: First choice: the hand goes to the slots, to put a relic on.
 * HOW: Slides the row of choices away, writes the heading and goes to step $5A.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuRelicChoiceEquip(void)
{
    MenuGearScreenOther();
    MenuTextEquip();
    choose_slots(STEP_RELIC_SLOTS);
}

/*
 * @routine C3:9FEC MenuRelicChoiceRemove
 * WHAT IT DOES: Second choice: the hand goes to the slots, to take a relic off.
 * HOW: As the first, with the other heading and step $5C.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuRelicChoiceRemove(void)
{
    MenuGearScreenOther();
    MenuTextRemove();
    choose_slots(STEP_RELIC_REMOVE);
}

/*
 * @routine C3:9FFD MenuStepRelicSlot
 * WHAT IT DOES: Menu step $5A: the player chooses the slot to put a relic in.
 * HOW: A: remembers the slot at $5F, lists the relics in the bag, strongest byte first, and goes to
 * step $5B; $27 says to come back here if there are none. B: back to the row of choices. L and R
 * open step $79 for another member.
 * WAITS: for two vertical blanks when A is pressed.
 * Entry: nothing. Exit: nothing.
 */
void MenuStepRelicSlot(void)
{
    MenuRelicSend();
    MenuRelicSlotsHandMove();
    if (rd8(menu_buttons_new) & BUTTON_A) {
        MenuSoundChosen();
        wr8(menu_row_kept, rd8(menu_hand_row));
        wr8(menu_step, STEP_RELIC_ITEMS);
        MenuListRelics();
        MenuListSort();
        MenuWearListOpen();
        wr8(menu_step_next, STEP_RELIC_SLOTS);
        MenuClearLayer1();
        MenuWaitVblank();
        MenuWearListDraw();
        MenuGearFiguresCompare();
        MenuSendSecondLayer3();
        MenuWaitVblank();
        return;
    }
    if (rd8(menu_buttons_new + 1) & BUTTON_B) {
        back_to_choices();
        return;
    }
    MenuRelicNoteStep();
    wr8(menu_scratch_byte_1, 0x79);
    look_at_shoulder_buttons();
}

/*
 * @routine C3:A097 MenuStepRelicItem
 * WHAT IT DOES: Menu step $5B: the player chooses the relic to put on, while its description and the
 * figures it would give are shown.
 * HOW: Bit 4 of $45 is cleared so that the description is written. A: the relic worn before goes to
 * the bag, the new one comes out of it, and all is drawn anew. After that, or with B, the list,
 * the figures and the description are taken away and the hand goes back to the slot, step $5A.
 * WAITS: for the part of a line outside the picture, where the multiplier may be used.
 * Entry: nothing. Exit: nothing.
 */
void MenuStepRelicItem(void)
{
    clear8(menu_mode_flags, 0x10);
    MenuRelicSend();
    MenuWearListCursor();
    MenuGearFiguresCompare();
    MenuRelicDescribe();
    if (rd8(menu_buttons_new) & BUTTON_A) {
        u16 slot, number, place;
        u8 worn, item;

        MenuSoundChosen();
        slot = relic_slot(menu_row_kept);
        worn = rd8(menu_blank_count + slot);
        if (worn != NOTHING_WORN) {
            MenuBagAdd(worn);
        }
        number = rd8(menu_hand_number);
        place = rd8(menu_counted_list + number);
        item = rd8(bag_items + place);
        wr8(menu_blank_count + slot, item);
        MenuBagTake(item);
        MenuRelicWornDraw();
    } else if (rd8(menu_buttons_new + 1) & BUTTON_B) {
        MenuSoundHandAlways();
    } else {
        return;
    }
    set8(menu_mode_flags, 0x10);
    MenuNewFiguresWipe();
    wr16(menu_line_scroll_table + 7, 0x0100);
    clear8(menu_hands_shown, 0xC1);
    MenuRelicSlotsHandLayout();
    wr8(menu_hand_row, rd8(menu_row_kept));
    MenuRelicSlotsHandPlace();
    wr8(menu_step, STEP_RELIC_SLOTS);
}

/*
 * @routine C3:A10A MenuStepRelicRemoveSlot
 * WHAT IT DOES: Menu step $5C: the player chooses the relic to take off.
 * HOW: A: what is in the slot goes back to the bag and the slots and figures are drawn anew; the
 * step stays. B: back to the row of choices. L and R open step $7A for another member. An empty
 * slot goes through the bag as item $FF would: see MenuBagAdd.
 * WAITS: for the part of a line outside the picture when A is pressed.
 * Entry: nothing. Exit: nothing.
 */
void MenuStepRelicRemoveSlot(void)
{
    MenuSendSecondLayer3();
    MenuRelicSlotsHandMove();
    if (rd8(menu_buttons_new) & BUTTON_A) {
        u16 slot;

        MenuSoundChosen();
        slot = relic_slot(menu_hand_number);
        MenuBagAdd(rd8(menu_blank_count + slot));
        wr8(menu_blank_count + slot, NOTHING_WORN);
        MenuRelicWornDraw();
    }
    if (rd8(menu_buttons_new + 1) & BUTTON_B) {
        back_to_choices();
        return;
    }
    MenuRelicNoteStep();
    wr8(menu_scratch_byte_1, 0x7A);
    look_at_shoulder_buttons();
}

/*
 * @routine C3:A1C3 MenuRelicDescribeWorn
 * WHAT IT DOES: Makes ready the description of the relic in the slot under the hand. Nothing calls it.
 * HOW: Hand on 0: the first relic, else the second.
 * WAITS: no.
 * Entry: the member's place in the party at $28. Exit: the text at $9EC9.
 */
void MenuRelicDescribeWorn(void)
{
    u16 record;
    u8 relic;

    MenuItemDescriptionTables();
    record = MenuTakeUpChosenMember().y;
    if (rd8(menu_hand_number) == 0) {
        relic = rd8(menu_blank_count + record);
    } else {
        relic = rd8(menu_frame_ready + record);
    }
    MenuExplain(relic);
}

/*
 * @routine C3:A1D8 MenuRelicDescribe
 * WHAT IT DOES: Makes ready the description of the relic under the hand in the list.
 * HOW: Looks the relic up in the bag and hands its number to the common part.
 * WAITS: no.
 * Entry: nothing. Exit: the text at $9EC9.
 */
void MenuRelicDescribe(void)
{
    u16 number, place;

    MenuItemDescriptionTables();
    number = rd8(menu_hand_number);
    place = rd8(menu_counted_list + number);
    MenuExplain(rd8(bag_items + place));
}
