/* The screen where the characters are divided into groups: the menu steps that run it. */
#include "ff6.h"

/*
 * Every place a character can stand in has a number: 0 to 15 are those in no group, shown in two
 * rows of eight; from 16 on come the groups, four places to each. A byte at $7E:9D89 says who
 * is there, bit 7 set for nobody, one at $7E:9E51 which group it is, one at $7E:AC8D whether its
 * character may not be moved.
 *
 * The place under the hand is the sum of $4B, the hand's number, $4A, 0 in the upper part or 16
 * in the groups, and $5A, four times the group shown first. $28, $49 and $5B keep the same
 * three for the place chosen first.
 *
 * $0201 says how many groups there are to be; its top bit asks for everyone to start outside them.
 */
enum { FIRST_GROUP_SLOT = 0x10, GROUP_MEMBERS = 4, NOBODY = 0x80 };

/* Buttons at $08, $09 and $0B. */
enum { PAD_A = 0x80, PAD_B = 0x80, PAD_START = 0x10, PAD_DOWN = 0x04, PAD_UP = 0x08 };

/* Steps of the menu loop. */
enum {
    STEP_FIRST_CHOICE = 0x2D,
    STEP_SECOND_CHOICE = 0x2E,
    STEP_STATUS_OPEN = 0x42,
    STEP_GROUPS_FADE_IN = 0x66,
    STEP_GROUPS_FADE_OUT = 0x67,
    STEP_GROUPS_FADE_WAIT = 0x68,
    STEP_MESSAGE_WAIT = 0x69,
    STEP_GROUPS_REOPEN = 0x7D,
    STEP_LEAVE = 0xFF
};

/* Bits of $47: which of the pictures are to go on. */
enum { SHOW_GROUP_FIGURES = 0x06, SHOW_ALL_FIGURES = 0x07 };

enum { FADE_FRAMES = 8, MESSAGE_FRAMES = 0x20 };

static u8 hand_slot(void)
{
    bool c = false;
    u8 slot = rd8(menu_hand_number);

    slot = add8(slot, rd8(menu_list_first_row), &c);
    return add8(slot, rd8(menu_list_page_rows), &c);
}

static u8 chosen_slot(void)
{
    bool c = false;
    u8 slot = rd8(menu_chosen_number);

    slot = add8(slot, rd8(menu_list_map_row), &c);
    return add8(slot, rd8(menu_list_columns), &c);
}

/* The two tile text writer of the Japanese version takes a carry, which its first letter
   overwrites. */
static void print(u16 text)
{
#if JP
    (void)MenuFrameTilesOrText(text, false);
#else
    (void)MenuTextHere(text);
#endif
}

/* The sound of a mistake, and the task that goes with it. */
static void refuse(void)
{
    MenuSoundWrong();
    MenuFlickerStart();
}

/*
 * @routine C3:70E7 MenuStepGroupsOpen
 * WHAT IT DOES: Menu step $2C: opens the screen where characters are divided into groups.
 * HOW: Hand in the upper part, group 0 shown first, the lists built from the characters' flags.
 * WAITS: for a vertical blank, at the end.
 * Entry: number of groups at $0201. Exit: nothing.
 */
void MenuStepGroupsOpen(void)
{
    MenuGroupsReady();
    wr8(menu_list_first_row, 0);
    wr8(menu_list_page_rows, 0);
    wr8(menu_screen_value_1, 0);
    MenuGroupsBuild();
    MenuGroupsLayoutUpper();
    (void)MenuGroupsPlaceUpper();
    MenuGroupsShow();
}

/*
 * @routine C3:70FC MenuGroupsReady
 * WHAT IT DOES: Begins the group screen: screen off, scrolling at 0, tasks cleared.
 * HOW: Layer 1's map is made four screens large, two table channels are let go, and $46 and $47
 * say that the hand and the figures are shown.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuGroupsReady(void)
{
    enum { FOUR_SCREENS = 0x03, CHANNELS_6_7 = 0xC0, SHOW_HAND = 0x02 };

    MenuScreenOff();
    MenuClearScroll();
    wr8(BG1SC, FOUR_SCREENS);
    clear8(menu_table_channels, CHANNELS_6_7);
    wr8(menu_hands_shown, SHOW_HAND);
    set8(ending_names_end, SHOW_GROUP_FIGURES);
}

/*
 * @routine C3:7114 MenuGroupsShow
 * WHAT IT DOES: Draws the group screen and lets it fade in.
 * HOW: Starts the hand, the scroll table, windows and texts, the portrait and the vitals of the
 * character under the hand; the first choice follows the fade.
 * WAITS: for a vertical blank, at the end.
 * Entry: nothing. Exit: nothing.
 */
void MenuGroupsShow(void)
{
    (void)MenuHandTaskStart();
    MenuGroupsScrollTable();
    MenuGroupsDraw();
    MenuGroupsPortrait();
    (void)MenuGroupsVitals();
    MenuAskLayer1();
    wr8(menu_step_next, STEP_FIRST_CHOICE);
    wr8(menu_step, STEP_GROUPS_FADE_IN);
    MenuScreenOn();
}

/*
 * @routine C3:7131 MenuStepGroupsReopen
 * WHAT IT DOES: Menu step $7D: opens the group screen again after a look at a character's
 * status, with the hand where it was.
 * HOW: The part was kept at $90, the group shown first at $5D and $8D, column and row at $8E,
 * the layout's flags and size at $79 and $7A. The lists are built from the flags without the
 * first list being emptied, as they are still there.
 * WAITS: for a vertical blank, at the end.
 * Entry: the places kept. Exit: nothing.
 */
void MenuStepGroupsReopen(void)
{
    MenuGroupsReady();
    wr8(menu_screen_value_1, rd8(menu_place_kept));
    MenuGroupsBuildRest();
    if (rd8(menu_list_first_row_kept) == 0) {
        MenuGroupsLayoutUpper();
        wr16(menu_hand_column, rd16(menu_list_place_kept));
        (void)MenuGroupsPlaceUpper();
    } else {
        wr8(menu_list_first_row, rd8(menu_list_first_row_kept));
        wr8(menu_list_page_rows, rd8(menu_letter_pen));
        (void)MenuGroupsHandDown();
        wr16(menu_hand_column, rd16(menu_list_place_kept));
        wr8(menu_hand_stops, rd8(skill_kind_attributes));
        wr16(menu_hand_columns, rd16(skill_kind_attributes + 1));
        (void)MenuGroupsHandMove();
    }
    MenuGroupsShow();
}

/*
 * @routine C3:7168 MenuStepGroupsFirst
 * WHAT IT DOES: Menu step $2D: the first of the two places is chosen. Start or B ends the
 * screen if every group has someone in it.
 * HOW: A character who may not be moved is refused. The place is kept at $28, $49 and $5B and a
 * blinking hand stays there; among the groups its task begins in state 2.
 * WAITS: no.
 * Entry: buttons at $08 to $0B. Exit: nothing.
 */
void MenuStepGroupsFirst(void)
{
    enum { HAND_BEGINS_OTHER = 2 };
    struct r_a16_c moved = MenuGroupsMove();

    if (!moved.c) {
        return;
    }
    if (rd8(menu_buttons_new) & PAD_A) {
        u16 slot = W(HI(moved.a), hand_slot());
        u16 task;

        if (rd8(menu_work_area + slot) & 0x80) {
            refuse();
            return;
        }
        MenuSoundChosen();
        wr8(menu_chosen_number, rd8(menu_hand_number));
        wr8(menu_list_map_row, rd8(menu_list_first_row));
        wr8(menu_list_columns, rd8(menu_list_page_rows));
        wr8(menu_step, STEP_SECOND_CHOICE);
        task = MenuChosenHandStartAbove();
        if (rd8(menu_list_first_row) != 0) {
            wr8(menu_task_state + task, HAND_BEGINS_OTHER);
        }
        return;
    }
    if ((rd8(menu_buttons_new + 1) & PAD_START) || (rd8(menu_buttons_new + 1) & PAD_B)) {
        MenuGroupsTryLeave();
    }
}

/*
 * @routine C3:71B9 MenuGroupsMove
 * WHAT IT DOES: Shows who is under the hand and moves the hand, also between the characters in
 * no group and the groups.
 * HOW: Down from the second row goes to the groups, up from the first row of a group goes back;
 * the column is translated by a table. Any other direction is the ordinary move.
 * WAITS: for the part of a line outside the picture, in the hand's routines.
 * Entry: buttons at $0B. Exit: carry clear if the hand has changed parts, and then the step
 * ends there; A's high byte as the hand's routines leave it.
 */
struct r_a16_c MenuGroupsMove(void)
{
    enum { LAST_ROW = 1 };
    u16 a;

    MenuGroupsShowMember();
    if ((rd8(menu_buttons_repeating + 1) & PAD_DOWN) && rd8(menu_hand_row) == LAST_ROW && rd8(menu_list_first_row) == 0) {
        wr8(menu_list_first_row, FIRST_GROUP_SLOT);
        wr8(menu_list_page_rows, (u8)(rd8(menu_screen_value_1) << 2));
        a = MenuGroupsHandDown();
        MenuSoundHand();
        return (struct r_a16_c){ a, false };
    }
    if ((rd8(menu_buttons_repeating + 1) & PAD_UP) && rd8(menu_hand_row) == 0 && rd8(menu_list_first_row) != 0) {
        wr8(menu_member_row_kept, rd8(menu_hand_column));
        wr8(menu_list_first_row, 0);
        wr8(menu_list_page_rows, 0);
        MenuGroupsLayoutUpper();
        wr8(menu_hand_row, LAST_ROW);
        MenuGroupsColumnUp();
        a = MenuGroupsPlaceUpper();
        MenuSoundHand();
        return (struct r_a16_c){ a, false };
    }
    a = MenuGroupsHandMove();
    return (struct r_a16_c){ a, true };
}

/*
 * @routine C3:720B MenuGroupsNothing
 * WHAT IT DOES: Nothing.
 * HOW: The return that the next routine branches back to.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuGroupsNothing(void)
{
}

/*
 * @routine C3:720C MenuStepGroupsSecond
 * WHAT IT DOES: Menu step $2E: the second place is chosen and the two are exchanged. The same
 * place twice shows that character's status; B gives the first choice up.
 * HOW: To exchange, the figures' tasks are told to end by the bits of $47, the tasks run once so
 * that they do, and lists and figures are made anew. Before the status screen all that the hand
 * needs is kept for MenuStepGroupsReopen. After the same empty place was refused, B is
 * still looked at.
 * WAITS: for the part of a line outside the picture.
 * Entry: buttons at $08 and $09, the first place at $28, $49 and $5B. Exit: nothing.
 */
void MenuStepGroupsSecond(void)
{
    enum { CHOSEN_AND_HANDS = 0x05 };
    struct r_a16_c moved = MenuGroupsMove();

    if (!moved.c) {
        MenuGroupsNothing();
        return;
    }
    if (rd8(menu_buttons_new) & PAD_A) {
        u8 slot = hand_slot();
        u8 first;

        wr8(menu_scratch_byte_1, slot);
        if (rd8(menu_work_area + slot) & 0x80) {
            refuse();
            return;
        }
        first = chosen_slot();
        if (first != rd8(menu_scratch_byte_1)) {
            MenuSoundChosen();
            clear8(ending_names_end, SHOW_ALL_FIGURES);
            MenuGroupsExchange();
            (void)MenuTasksRun();
            MenuGroupsRebuild();
            wr8(menu_step, STEP_FIRST_CHOICE);
            clear8(menu_hands_shown, CHOSEN_AND_HANDS);
            return;
        }
        if (!(rd8(menu_list_entries + rd8(menu_scratch_byte_1)) & NOBODY)) {
            MenuSoundChosen();
            wr8(skill_kind_attributes, rd8(menu_hand_stops));
            wr16(skill_kind_attributes + 1, rd16(menu_hand_columns));
            wr16(menu_list_place_kept, rd16(menu_hand_column));
            wr8(menu_list_first_row_kept, rd8(menu_list_first_row));
            wr8(menu_letter_pen, rd8(menu_list_page_rows));
            wr8(menu_place_kept, rd8(menu_screen_value_1));
            wr8(menu_step_next, STEP_STATUS_OPEN);
            wr8(menu_step, STEP_GROUPS_FADE_OUT);
            wr8(menu_step_after_status, STEP_GROUPS_REOPEN);
            return;
        }
        refuse();
    }
    if (rd8(menu_buttons_new + 1) & PAD_B) {
        MenuSoundHandAlways();
        wr8(menu_step, STEP_FIRST_CHOICE);
        clear8(menu_hands_shown, CHOSEN_AND_HANDS);
    }
}

/*
 * @routine C3:7296 MenuGroupsTryLeave
 * WHAT IT DOES: Leaves the group screen if every group has at least one member; if not, says
 * how many groups are needed, or that there is no one there.
 * HOW: Counts at $E0 the places taken in each group, up to the number of places at $F3. The
 * message stays while $20 counts down in step $69. With one group to form the text has no
 * number in it.
 * WAITS: no.
 * Entry: number of groups at $0201. Exit: nothing; $0205 is 0 when the screen is left.
 */
void MenuGroupsTryLeave(void)
{
    enum { NUMBER_PLACE = 0x392F, TEXT_LOOK = 0x20 };
    enum { GROUPS_NEEDED = VER(0x7AB7, 0x8244), NO_ONE_THERE = VER(0x7ACE, 0x8258) };
    u16 slot = 0;

    wr8(menu_scratch_word_2, (u8)((rd8(menu_operand) & 0x7F) << 2));
    wr8(menu_scratch_word_2 + 1, 0);
    do {
        int i;

        wr8(menu_scratch_byte_1, 0);
        for (i = 0; i < GROUP_MEMBERS; i++) {
            if (!(rd8(group_members + slot) & NOBODY)) {
                (void)inc8(menu_scratch_byte_1);
            }
            slot++;
        }
        if (rd8(menu_scratch_byte_1) == 0) {
            MenuSoundWrong();
            wr8(menu_text_attribute, TEXT_LOOK);
            if ((rd8(menu_operand) & 0x07) == 1) {
                print(NO_ONE_THERE);
            } else {
                print(GROUPS_NEEDED);
                (void)MenuGroupsNumber(NUMBER_PLACE);
            }
            wr8(menu_wait_frames, MESSAGE_FRAMES);
            wr8(menu_step, STEP_MESSAGE_WAIT);
            return;
        }
    } while (slot != rd16(menu_scratch_word_2));
    MenuSoundHandAlways();
    wr8(menu_answer, 0);
    wr8(menu_step_next, STEP_LEAVE);
    wr8(menu_step, STEP_GROUPS_FADE_OUT);
}

/* What a character's flags become in a place: who stands there now goes to `who_at`, the flags
   that belong to the place to `place_at`, the row he fights in to `row_at`. */
static void look_at_slot(u8 slot, u32 who_at, u32 place_at, u32 row_at)
{
    enum { BACK_ROW = 0x20 };
    u8 who = rd8(menu_list_entries + slot);

    wr8(who_at, who);
    if (who & NOBODY) {
        u8 group = rd8(group_of_place + slot);

        wr8(place_at, group | rd8(group_place_flags + slot));
        wr8(row_at, 0);
    } else {
        wr8(place_at, (u8)(rd8(character_flags + who) & ~BACK_ROW));
        wr8(row_at, rd8(character_flags + who) & BACK_ROW);
    }
}

/* Gives whoever stands in a place the flags of the other place and his own row. */
static void give_flags(u8 slot, u32 place_at, u32 row_at)
{
    u8 who = rd8(menu_list_entries + slot);

    if (!(who & NOBODY)) {
        u8 flags = rd8(place_at);

        flags |= rd8(row_at);
        wr8(character_flags + who, flags);
    }
}

/*
 * @routine C3:72F8 MenuGroupsExchange
 * WHAT IT DOES: Exchanges the characters of the two chosen places, or moves one to an empty place.
 * HOW: Bits 0 to 2 of a character's flags at $1850 are his group, bits 3 and 4 his place in it,
 * bit 6 says that he can be had: these go with the place, and for an empty one they are
 * made from $7E:9E51 and C3:73AF. Bit 5, the row, stays with the character. $E0, $E1 and $E5 are for
 * the first place, $E2, $E3 and $E6 for the second. Last the list itself is exchanged.
 * WAITS: no.
 * Entry: the two places. Exit: nothing.
 */
void MenuGroupsExchange(void)
{
    enum { CAN_BE_HAD = 0x40 };
    u8 slot;

    look_at_slot(chosen_slot(), menu_scratch_entry, menu_scratch_byte_1, menu_scratch_byte_2);
    look_at_slot(hand_slot(), menu_scratch_row, menu_scratch_byte_3, menu_scratch_byte_4);
    if (rd8(menu_scratch_byte_1) & CAN_BE_HAD) {
        give_flags(chosen_slot(), menu_scratch_byte_3, menu_scratch_byte_2);
    }
    if (rd8(menu_scratch_byte_3) & CAN_BE_HAD) {
        give_flags(hand_slot(), menu_scratch_byte_1, menu_scratch_byte_4);
    }
    slot = hand_slot();
    wr8(menu_list_entries + slot, rd8(menu_scratch_entry));
    slot = chosen_slot();
    wr8(menu_list_entries + slot, rd8(menu_scratch_row));
}

/*
 * @routine C3:79F0 MenuStepGroupsFadeOut
 * WHAT IT DOES: Menu step $67: starts the group screen's fade out.
 * HOW: Starts the task that darkens the screen, sets eight frames to wait and goes on to the
 * waiting step.
 * WAITS: no.
 * Entry: the step to follow at $27. Exit: nothing.
 */
void MenuStepGroupsFadeOut(void)
{
    MenuFadeOutStart();
    wr16(menu_wait_frames, FADE_FRAMES);
    wr8(menu_step, STEP_GROUPS_FADE_WAIT);
    MenuGroupsShowMember();
}

/*
 * @routine C3:79FF MenuStepGroupsFadeIn
 * WHAT IT DOES: Menu step $66: starts the group screen's fade in.
 * HOW: As the fade out, with the task that brightens the screen.
 * WAITS: no.
 * Entry: the step to follow at $27. Exit: nothing.
 */
void MenuStepGroupsFadeIn(void)
{
    MenuFadeInStart();
    wr16(menu_wait_frames, FADE_FRAMES);
    wr8(menu_step, STEP_GROUPS_FADE_WAIT);
    MenuGroupsShowMember();
}

/*
 * @routine C3:7A0E MenuStepGroupsFadeWait
 * WHAT IT DOES: Menu step $68: waits for the group screen's fade to end, then goes to the next step.
 * HOW: The frames left are at $20.
 * WAITS: no.
 * Entry: the step to follow at $27. Exit: nothing.
 */
void MenuStepGroupsFadeWait(void)
{
    if (rd16(menu_wait_frames) == 0) {
        wr8(menu_step, rd8(menu_step_next));
    }
    MenuGroupsShowMember();
}

/*
 * @routine C3:7A87 MenuStepGroupsMessage
 * WHAT IT DOES: Menu step $69: leaves a message standing for a while, then puts the title back
 * and goes on with the first choice.
 * HOW: The frames left are at $20.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuStepGroupsMessage(void)
{
    if (rd8(menu_wait_frames) == 0) {
        wr8(menu_step, STEP_FIRST_CHOICE);
        (void)MenuGroupsTitle();
    }
    MenuGroupsShowMember();
}
