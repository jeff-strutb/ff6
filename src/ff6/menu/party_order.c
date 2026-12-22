/* Order in the main menu: two party members change places, or one changes his row. */
#include "ff6.h"

/* Steps of the menu loop. */
enum {
    STEP_MAIN_BACK = 0x03,
    STEP_ORDER_FIRST = 0x0F,
    STEP_ORDER_SECOND = 0x10,
    STEP_ORDER_SWAP = 0x11,
    STEP_ORDER_ROW = 0x12,
    STEP_SCROLL_SIDEWAYS = 0x65
};

enum { BUTTON_A = 0x80, BUTTON_B = 0x80, BUTTON_RIGHT = 0x01 };

/* Bits of $46: which hands are drawn, and if the one beside the members may move. */
enum { HAND_CHOSEN = 0x01, HAND_MEMBER = 0x04, HAND_MEMBER_MOVES = 0x10 };

enum { PARTY_SLOTS = 4, BACK_ROW = 0x20 };

/*
 * @routine C3:240C MenuStepOrderFirst
 * WHAT IT DOES: Step $0F: the player picks the party member whose place or row is to change. B
 * or right goes back to the main menu's list.
 * HOW: Draws the clock and writes the order back to the character table every frame. Going back
 * scrolls the screen for six frames of 12 dots (step $65) and then runs step 3. A keeps the
 * member at $28 and the hand's row at $5E, and leaves a blinking hand there.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuStepOrderFirst(void)
{
    enum { SCROLL_STEP = 0x000C, SCROLL_FRAMES = 6 };

    MenuClockFrame();
    MenuKeepPartyOrder();
    if ((rd8(menu_buttons_new + 1) & BUTTON_B) || (rd8(menu_buttons_new + 1) & BUTTON_RIGHT)) {
        MenuSoundHandAlways();
        wr8(menu_wait_frames, SCROLL_FRAMES);
        wr16(menu_slide_speed, SCROLL_STEP);
        clear8(menu_hands_shown, HAND_CHOSEN | HAND_MEMBER);
        wr8(menu_step_next, STEP_MAIN_BACK);
        wr8(menu_step, STEP_SCROLL_SIDEWAYS);
        return;
    }
    if (rd8(menu_buttons_new) & BUTTON_A) {
        MenuSoundChosen();
        wr8(menu_chosen_number, rd8(menu_hand_number));
        wr8(menu_step, STEP_ORDER_SECOND);
        (void)MenuChosenHandStartAbove();
        MenuMemberPlacesCopy();
        wr8(menu_member_row_kept, rd8(menu_hand_row));
    }
}

/*
 * @routine C3:2453 MenuStepOrderSecond
 * WHAT IT DOES: Step $10: the player picks the second member. The same one again changes that
 * member's row; another one changes places with him; B takes the first choice back.
 * HOW: The row change starts the portrait's slide and waits 12 frames in step $12. The change of
 * places holds the hand, starts two tasks at the members' places and takes 24 frames in step $11.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuStepOrderSecond(void)
{
    enum { SWAP_FRAMES = 0x18, ROW_FRAMES = 0x000C, HANDS_SHOWN = 0x0C };
    u8 first;

    MenuClockFrame();
    if (rd8(menu_buttons_new + 1) & BUTTON_B) {
        MenuSoundHandAlways();
        clear8(menu_hands_shown, HAND_CHOSEN);
        wr8(menu_step, STEP_ORDER_FIRST);
        MenuMemberPlaces();
        wr8(menu_hand_row, rd8(menu_member_row_kept));
        return;
    }
    if (!(rd8(menu_buttons_new) & BUTTON_A)) {
        return;
    }
    MenuSoundChosen();
    first = rd8(menu_chosen_number);
    if (first == rd8(menu_hand_number)) {
        clear8(menu_hands_shown, HAND_CHOSEN);
        wr8(menu_step, STEP_ORDER_ROW);
        MenuOrderChangeRow();
        wr16(menu_wait_frames, ROW_FRAMES);
        MenuMemberPlaces();
        return;
    }
    clear8(menu_hands_shown, HAND_MEMBER_MOVES);
    clear8(menu_mode_flags, HANDS_SHOWN);
    MenuPartySwapStart();
    wr8(menu_swap_wait, SWAP_FRAMES);
    clear8(menu_hands_shown, HAND_CHOSEN);
    wr8(menu_step, STEP_ORDER_SWAP);
}

/*
 * @routine C3:24A9 MenuStepOrderSwap
 * WHAT IT DOES: Step $11: changes the two members round and draws the party anew; at the end the
 * hand may move again.
 * HOW: $22 counts down from 24. At 12 the members, their controllers and what the menu
 * remembers of them are changed round and all four panels are drawn. At 0 step $0F is next.
 * WAITS: one vertical blank at the middle, when the new screen is sent.
 * Entry: nothing. Exit: nothing.
 */
void MenuStepOrderSwap(void)
{
    enum { MIDDLE = 0x0C, MAPS_ON = 0x08, HAND_ON = 0x04 };
    u8 left;

    MenuClockFrame();
    left = rd8(menu_swap_wait);
    if (left == 0) {
        wr8(menu_step, STEP_ORDER_FIRST);
        set8(menu_hands_shown, HAND_MEMBER_MOVES);
        set8(menu_mode_flags, HAND_ON);
    } else if (left == MIDDLE) {
        MenuOrderSwapControllers();
        MenuOrderSwapMembers();
        MenuPortraitsEnd();
        MenuClearLayer1();
        MenuPanelFirst();
        MenuPanelSecond();
        MenuPanelThird();
        MenuPanelFourth();
        MenuHandSwapMembers();
        MenuAskLayer1();
        MenuMemberPlaces();
        (void)MenuTasksRun();
        MenuWaitVblank();
        set8(menu_mode_flags, MAPS_ON);
    }
}

/*
 * @routine C3:24EE MenuPortraitsEnd
 * WHAT IT DOES: Takes the four portraits off the screen, so that new ones can be started.
 * HOW: Asks their tasks to go, clears bit 0 of $47 and runs all tasks once.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuPortraitsEnd(void)
{
    MenuPortraitsAskEnd();
    clear8(ending_names_end, 0x01);
    (void)MenuTasksRun();
}

/* Twice the sum and one more bit. A top bit that is shifted out comes back in at the bottom,
   which only happens with bytes that are not the 0 or 1 they should be. */
static u8 shift_and_add(u8 sum, u8 bit)
{
    bool c = sum & 0x80;

    return add8((u8)(sum << 1), bit, &c);
}

/*
 * @routine C3:24F8 MenuOrderSwapControllers
 * WHAT IT DOES: When two members change places, the setting of who plays them goes with them.
 * HOW: The four low bits at $1D4F, one for each place in the party, are spread over four bytes
 * at $E0, the two that belong to the members at $28 and $4B are changed round, and the bits are
 * put together again.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuOrderSwapControllers(void)
{
    u8 bits, from_new, from_old, sum;
    u16 slot;

    wr16(menu_scratch_byte_1, 0);
    wr16(menu_scratch_byte_3, 0);
    bits = rd8(second_pad_members);
    for (slot = 0; slot != PARTY_SLOTS; slot++) {
        if (bits & 1) {
            (void)inc8(DP(menu_scratch_byte_1, slot));
        }
        bits >>= 1;
    }
    wr8(menu_scratch_entry, rd8(DP(menu_scratch_byte_1, rd8(menu_hand_number))));
    slot = rd8(menu_chosen_number);
    wr8(menu_scratch_row, rd8(DP(menu_scratch_byte_1, slot)));
    from_new = rd8(menu_scratch_entry);
    wr8(DP(menu_scratch_byte_1, slot), from_new);
    slot = rd8(menu_hand_number);
    from_old = rd8(menu_scratch_row);
    wr8(DP(menu_scratch_byte_1, slot), from_old);
    sum = rd8(menu_scratch_byte_4);
    sum = shift_and_add(sum, rd8(menu_scratch_byte_3));
    sum = shift_and_add(sum, rd8(menu_scratch_byte_2));
    sum = shift_and_add(sum, rd8(menu_scratch_byte_1));
    wr8(second_pad_members, sum);
}

/*
 * @routine C3:2537 MenuStepOrderRow
 * WHAT IT DOES: Step $12: waits until the portrait has moved to its new row, then the first
 * member can be picked again.
 * HOW: The frames left are at $20, which the interrupt counts down.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuStepOrderRow(void)
{
    if (rd16(menu_wait_frames) == 0) {
        wr8(menu_step, STEP_ORDER_FIRST);
    }
}

/* Two bytes in work RAM change places, by way of $E0. */
static void swap_bytes(u32 one, u32 other)
{
    wr8(menu_scratch_byte_1, rd8(one));
    wr8(one, rd8(other));
    wr8(other, rd8(menu_scratch_byte_1));
}

/*
 * @routine C3:2DD1 MenuOrderSwapMembers
 * WHAT IT DOES: Two party members change places in the menu's lists.
 * HOW: The members at $28 and $4B change round in the byte lists at $75 (row and flags) and $69
 * (character number) and the word list at $6D (address of the record).
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuOrderSwapMembers(void)
{
    u16 first = rd8(menu_chosen_number);
    u16 second = rd8(menu_hand_number);

    swap_bytes(DP(menu_party_flags, first), menu_party_flags + second);
    swap_bytes(DP(menu_party_members, first), menu_party_members + second);
    first = (u8)(rd8(menu_chosen_number) << 1);
    second = (u8)(rd8(menu_hand_number) << 1);
    wr16(menu_scratch_address_1, rd16(DP(menu_member_records, first)));
    wr16(DP(menu_member_records, first), rd16(menu_member_records + second));
    wr16(menu_member_records + second, rd16(menu_scratch_address_1));
}

/*
 * @routine C3:2E10 MenuOrderChangeRow
 * WHAT IT DOES: A party member goes from the front row to the back row, or the other way.
 * HOW: Bit 5 of the member's byte at $75 is the back row. The portrait's task, whose slot is at
 * $60, gets state 3 (slide to the front) or 2 (slide to the back).
 * WAITS: no.
 * Entry: the member at $28. Exit: nothing.
 */
void MenuOrderChangeRow(void)
{
    enum { SLIDE_BACK = 2, SLIDE_FRONT = 3 };
    u16 member = rd8(menu_chosen_number);
    u16 task;
    u8 slide;

    wr8(menu_scratch_byte_1, rd8(DP(menu_party_flags, member)));
    task = rd8(DP(menu_portrait_slots, member));
    if (rd8(menu_scratch_byte_1) & BACK_ROW) {
        clear8(menu_scratch_byte_1, BACK_ROW);
        slide = SLIDE_FRONT;
    } else {
        set8(menu_scratch_byte_1, BACK_ROW);
        slide = SLIDE_BACK;
    }
    wr8(menu_task_state + task, slide);
    member = rd8(menu_chosen_number);
    wr8(DP(menu_party_flags, member), rd8(menu_scratch_byte_1));
}

/* Asks the task of one portrait to go. */
static void end_portrait(u16 task)
{
    wr8(menu_task_own + task, 0xFF);
}

/*
 * @routine C3:2E3C MenuPortraitsAskEnd
 * WHAT IT DOES: Asks the four portraits to go.
 * HOW: Writes $FF at $35C9 for each of their tasks, whose slots are at $60 to $63.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuPortraitsAskEnd(void)
{
    end_portrait(rd8(menu_portrait_slots));
    end_portrait(rd8(menu_portrait_slots + 1));
    end_portrait(rd8(menu_portrait_slots + 2));
    end_portrait(rd8(menu_portrait_slots + 3));
}
