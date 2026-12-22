/* The status screen: from one member to the next, and Gogo's choice of commands. */
#include "ff6.h"

/* New button presses: the pad's low byte at $08 and its high byte at $09. */
enum { BUTTON_A = 0x80, BUTTON_B = 0x80, BUTTON_L = 0x20, BUTTON_R = 0x10 };

/* Goes round the party's four places to the next that is taken, and shows who is there. A sound
   says that it is another member than before. */
static void show_member_next(u8 way)
{
    enum { NOBODY = 0x80 };
    u8 place, now;

    wr8(skill_kind_attributes, rd8(menu_chosen_number));
    do {
        place = (u8)(rd8(menu_chosen_number) + way) & 0x03;
        wr8(menu_chosen_number, place);
    } while (rd8(DP(menu_party_members, place)) & NOBODY);
    now = rd8(menu_chosen_number);
    if (now != rd8(skill_kind_attributes)) {
        MenuSoundHand();
    }
    (void)MenuStatusCommandCursor();
    MenuStatusRedraw();
}

/* The record of the member at $28. */
static u16 shown_record(void)
{
    u8 entry = (u8)(rd8(menu_chosen_number) << 1);

    return rd16(DP(menu_member_records, entry));
}

/*
 * @routine C3:21F5 MenuStepStatus
 * WHAT IT DOES: Menu step $0C: the status screen.
 * HOW: R and L go to the next member and the one before, and the screen is drawn anew at once. B fades
 * out to the main menu. For Gogo there is a cursor on his four commands; A on one of them, except
 * Mimic, which he always keeps, opens the list of commands he can have instead: a second hand
 * stays, the window slides in through step $65 for 6 frames, and step $6A follows.
 * WAITS: for two vertical blanks, when the screen is drawn anew.
 * Entry: nothing. Exit: nothing.
 */
void MenuStepStatus(void)
{
    enum { GOGO = 0x0C, MIMIC = 0x12, SLIDE_FRAMES = 6, SLIDE_STEP = 0x000C };
    u16 record, row, slot;

    MenuAskLayer3();
    if (rd8(menu_buttons_new) & BUTTON_R) {
        show_member_next(1);
        return;
    }
    if (rd8(menu_buttons_new) & BUTTON_L) {
        show_member_next(0xFF);
        return;
    }
    if (rd8(menu_buttons_new + 1) & BUTTON_B) {
        MenuSoundHandAlways();
        wr8(menu_step_next, 0x04);
        wr8(menu_step, 0x00);
        return;
    }
    record = shown_record();
    if (rd8(zero_word + record) != GOGO) {
        return;
    }
    MenuGogoHandMove();
    if (!(rd8(menu_buttons_new) & BUTTON_A)) {
        return;
    }
    MenuSoundChosen();
    wr8(menu_scratch_address_1, rd8(menu_hand_number));
    wr8(menu_scratch_address_1 + 1, 0);
    record = shown_record();
    row = rd16(menu_scratch_address_1);
    slot = (u16)(record + row);
    if (rd8(menu_send_first_from + slot) == MIMIC) {
        return;
    }
    MenuChosenHandStart();
    wr8(menu_member_row_kept, rd8(menu_hand_row));
    wr8(menu_number_kept, rd8(menu_hand_number));
    wr8(menu_wait_frames, SLIDE_FRAMES);
    wr16(menu_slide_speed, SLIDE_STEP);
    wr8(menu_step_next, 0x6A);
    wr8(menu_step, 0x65);
    MenuCommandChoiceHand();
    wr8(menu_hand_rows, rd8(menu_list_entries));
    MenuCommandChoicePlace();
}

/*
 * @routine C3:22B4 MenuStepBackOnly
 * WHAT IT DOES: Menu step $6B: waits for B, which fades out to the main menu.
 * HOW: Looks at the one button and at nothing else.
 * WAITS: no; it is called once a frame.
 * Entry: nothing. Exit: nothing.
 */
void MenuStepBackOnly(void)
{
    if (rd8(menu_buttons_new + 1) & BUTTON_B) {
        MenuSoundHandAlways();
        wr8(menu_step_next, 0x04);
        wr8(menu_step, 0x00);
    }
}
