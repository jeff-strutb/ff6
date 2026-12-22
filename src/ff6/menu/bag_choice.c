/* The bag's screen: Use, Arrange and Rare, sorting the bag, and changing two items round. */
#include "ff6.h"

/* Steps of the menu loop. */
enum {
    STEP_FADE_OUT = 0x00,
    STEP_MAIN_OPEN = 0x04,
    STEP_BAG_LIST = 0x08,
    STEP_BAG_OPTIONS = 0x17,
    STEP_RARE_LIST = 0x18
};

enum { BUTTON_A = 0x80, BUTTON_B = 0x80 };

/* Bit 6 of $1D4E: the menu remembers where the hand was. */
enum { CURSOR_MEMORY = 0x40 };

/* Bits of $46: the blinking hand, and the arrow beside a list. */
enum { HAND_CHOSEN = 0x01, LIST_ARROWS = 0xC0 };

enum { BAG_SIZE = 0x0100, NO_ITEM = 0xFF, NAME_LETTERS = VER(13, 9) };

/*
 * @routine C3:25F4 MenuStepBagOptions
 * WHAT IT DOES: Step $17: the player picks Use, Arrange or Rare at the top of the bag's screen.
 * B goes back to the main menu.
 * HOW: Moves the hand; the choice runs through a table. B and A are both looked at, so with both
 * at once the choice's step runs after the way back is set.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuStepBagOptions(void)
{
    clear8(menu_hands_shown, LIST_ARROWS);
    set8(menu_mode_flags, 0x10);
    MenuAskLayer1();
    MenuItemChoiceMove();
    if (rd8(menu_buttons_new + 1) & BUTTON_B) {
        MenuSoundHandAlways();
        wr8(menu_step_next, STEP_MAIN_OPEN);
        wr8(menu_step, STEP_FADE_OUT);
    }
    if (rd8(menu_buttons_new) & BUTTON_A) {
        MenuSoundChosen();
        MenuBagOptionChoose();
    }
}

/*
 * @routine C3:261E MenuBagOptionChoose
 * WHAT IT DOES: Does what the choice under the hand at the top of the bag's screen asks for.
 * HOW: Jump table of three.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuBagOptionChoose(void)
{
    MenuBagOptionTable((u8)(rd8(menu_hand_number) << 1));
}

/*
 * @routine C3:262C MenuBagUse
 * WHAT IT DOES: Use: the hand goes down into the bag's list.
 * HOW: With the cursor setting on memory the hand and the list's first row come back as they
 * were; otherwise the list stays where it is and the hand starts on its first row. Draws the
 * list and the item's description, starts the arrow beside the list, whose step for each row is
 * the word at $354A, and starts the task at C3:A80E.
 * WAITS: one vertical blank, when the new screen is sent.
 * Entry: nothing. Exit: nothing.
 */
void MenuBagUse(void)
{
    enum { ARROW_ROW_STEP = VER(0x0070, 0x00EA), ARROW_TOP = 0x0058 };
    u16 arrow;

    MenuItemListLayout();
    if (rd8(config_display) & CURSOR_MEMORY) {
        MenuHandRecallShared();
    } else {
        u8 first_row;

        wr8(menu_list_first_row, rd8(item_top_kept));
        wr16(menu_hand_list_column, rd16(menu_hand_column));
        first_row = rd8(menu_list_first_row);
        wr8(menu_hand_list_row, (u8)(first_row + rd8(menu_hand_list_row)));
    }
    MenuItemListPlace();
    MenuItemRowsAnew();
    (void)MenuItemDescribe();
    MenuAskLayer3();
    MenuWaitVblank();
    arrow = MenuListArrowStart().x;
    wr16(menu_task_bar_step + arrow, ARROW_ROW_STEP);
    wr16(menu_task_bar_begin + arrow, ARROW_TOP);
    wr8(menu_step, STEP_BAG_LIST);
    (void)MenuTaskStart(0, at_MenuDescriptionTask);
}

/*
 * @routine C3:267C MenuBagArrange
 * WHAT IT DOES: Arrange: sorts the bag by kind of item and shows it anew.
 * HOW: Copies the bag aside, puts the items back kind by kind, draws the list, and puts the
 * hand at the top again.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuBagArrange(void)
{
    MenuClearLayer1();
    MenuBagSetAside();
    MenuBagSort();
    MenuItemRows();
    MenuItemChoiceLayout();
    MenuItemChoicesBegin();
}

/*
 * @routine C3:268E MenuBagRare
 * WHAT IT DOES: Rare: shows the list of rare items and moves the hand into it.
 * HOW: With the cursor setting on memory the hand goes where it last stood ($0232). No arrow
 * beside this list.
 * WAITS: one vertical blank, when the new screen is sent.
 * Entry: nothing. Exit: nothing.
 */
void MenuBagRare(void)
{
    MenuRareItemsLayout();
    if (rd8(config_display) & CURSOR_MEMORY) {
        wr16(menu_hand_column, rd16(menu_rare_hand_place));
    }
    MenuRareListShow(MenuRareItemsPlace());
    (void)MenuDescriptionReady();
    MenuRareItemDescribe();
    MenuAskLayer3();
    MenuWaitVblank();
    clear8(menu_hands_shown, LIST_ARROWS);
    wr8(menu_step, STEP_RARE_LIST);
}

/*
 * @routine C3:26B8 MenuBagSetAside
 * WHAT IT DOES: Copies the bag to work space and empties it.
 * HOW: 256 item numbers from $1869 to $AA8D, 256 counts from $1969 to $AB8D; the bag is left
 * with $FF for every item and 0 for every count.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuBagSetAside(void)
{
    u16 at;

    for (at = 0; at != BAG_SIZE; at++) {
        wr8(menu_work_list + at, rd8(bag_items + at));
        wr8(bag_items + at, NO_ITEM);
    }
    for (at = 0; at != BAG_SIZE; at++) {
        wr8(arrange_counts + at, rd8(bag_counts + at));
        wr8(bag_counts + at, 0);
    }
}

/*
 * @routine C3:26E0 MenuBagSort
 * WHAT IT DOES: Fills the bag again from the copy, one kind of item after the other.
 * HOW: The table at C3:26F5 lists the kinds by the picture that stands before their names, plain
 * items first.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuBagSort(void)
{
    enum { KINDS = 0x11 };
    u16 place = 0;
    u16 kind;

    for (kind = 0; kind != KINDS; kind++) {
        wr8(menu_scratch_byte_1, rd8(arrange_kinds + kind));
        place = MenuBagTakeKind(place);
    }
}

/*
 * @routine C3:2706 MenuBagTakeKind
 * WHAT IT DOES: Puts all items of one kind back into the bag.
 * HOW: Goes through the copy in its old order. An item's kind is the first letter of its name,
 * found with the hardware's multiplication: 13 letters to a name, 9 in the Japanese version.
 * WAITS: no.
 * Entry: the kind at $E0; Y is the next free place in the bag. Exit: Y, moved on.
 */
u16 MenuBagTakeKind(u16 y)
{
    u16 at;

    for (at = 0; at != BAG_SIZE; at++) {
        u8 item = rd8(menu_work_list + at);
        u16 name;
        u8 kind;

        if (item == NO_ITEM) {
            continue;
        }
        wr8(WRMPYA, item);
        wr8(WRMPYB, NAME_LETTERS);
        name = rd16(RDMPYL);
        kind = rd8(item_names + name);
        if (kind != rd8(menu_scratch_byte_1)) {
            continue;
        }
        wr8(bag_items + y, rd8(menu_work_list + at));
        wr8(bag_counts + y, rd8(arrange_counts + at));
        y++;
    }
    return y;
}

/*
 * @routine C3:2741 MenuStepRareList
 * WHAT IT DOES: Step $18: the player looks through the rare items; B goes back up to Use,
 * Arrange and Rare.
 * HOW: Moves the hand and draws the description. Going back notes the hand's place at $0232 and
 * brings the one of the choices back from $0234 when the cursor setting is on memory.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuStepRareList(void)
{
    clear8(menu_mode_flags, 0x10);
    MenuAskLayer1();
    MenuRareItemsMove();
    MenuRareItemDescribe();
    if (rd8(menu_buttons_new + 1) & BUTTON_B) {
        MenuSoundHandAlways();
        wr8(menu_step, STEP_BAG_OPTIONS);
        wr16(menu_rare_hand_place, rd16(menu_hand_column));
        MenuItemChoiceLayout();
        if (rd8(config_display) & CURSOR_MEMORY) {
            wr16(menu_hand_column, rd16(menu_bag_option_place));
        }
        (void)MenuItemChoicePlace();
        MenuItemKindsBlank();
        MenuAskLayer3();
    }
}

/*
 * @routine C3:2779 MenuStepBagSecond
 * WHAT IT DOES: Step $19: an item was picked in the bag; the player picks a second place. The
 * same one again uses the item; another one changes the two round; B takes the choice back.
 * HOW: Item number and count change round, by way of $E0 and $E1, and the list is drawn again.
 * WAITS: no.
 * Entry: A's high byte as the caller has it; the first place at $28. Exit: nothing.
 */
void MenuStepBagSecond(void)
{
    u16 first, second;
    u8 chosen;

    MenuAskLayer1();
    MenuItemListMove();
    (void)MenuItemDescribe();
    if (rd8(menu_buttons_new + 1) & BUTTON_B) {
        MenuSoundHandAlways();
        clear8(menu_hands_shown, HAND_CHOSEN);
        wr8(menu_step, STEP_BAG_LIST);
        return;
    }
    if (!(rd8(menu_buttons_new) & BUTTON_A)) {
        return;
    }
    MenuSoundChosen();
    chosen = rd8(menu_chosen_number);
    if (chosen == rd8(menu_hand_number)) {
        clear8(menu_hands_shown, HAND_CHOSEN);
        MenuItemChosen();
        return;
    }
    set8(menu_mode_flags, 0x10);
    clear8(menu_hands_shown, HAND_CHOSEN);
    wr8(menu_step, STEP_BAG_LIST);
    first = rd8(menu_chosen_number);
    wr8(menu_scratch_byte_1, rd8(bag_items + first));
    wr8(menu_scratch_byte_2, rd8(bag_counts + first));
    second = rd8(menu_hand_number);
    wr8(bag_items + first, rd8(bag_items + second));
    wr8(bag_items + second, rd8(menu_scratch_byte_1));
    wr8(bag_counts + first, rd8(bag_counts + second));
    wr8(bag_counts + second, rd8(menu_scratch_byte_2));
    MenuItemRows();
}
