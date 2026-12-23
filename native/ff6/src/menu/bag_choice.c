/* The bag's screen: Use, Arrange and Rare, sorting the bag, and changing two items round. */
#include "data/btlgfx_targets_tables.h"
#include "menu/menu_core.h"
#include "menu/menu_items.h"
#include <string.h>

/* The mark beside the bag's list, and how far it goes for each row. */
void MenuBagArrowStart(void)
{
    MenuTask *mark = MenuListArrowStart();

    mark->own.bar.step = VER(0x0070, 0x00EA);
    mark->own.bar.begin = 0x58;
}

/*
 * @routine C3:262C MenuBagUse
 * WHAT IT DOES: Use: the hand goes down into the bag's list.
 * HOW: With the cursor setting on memory the hand and the list's first row come back as they were; otherwise the list
 * stays where it is and the hand begins on its first row. A frame later the rest is done: use_begin.
 */
static void show_use(void)
{
    MenuItemListLayout();
    if (game.settings.cursor_memory) {
        MenuHandRecallShared();
    } else {
        menu_list.first_row = hands_kept.bag_first_row;
        menu_hand.list_column = menu_hand.column;
        menu_hand.list_row = menu_hand.row + menu_list.first_row;
    }
    MenuItemListPlace();
    MenuItemRowsAnew();
    MenuItemDescribe();
}

static void use_begin(void)
{
    MenuBagArrowStart();
    menu_step = STEP_ITEM;
    MenuTaskStart(TASKS_FRONT, MenuDescriptionTask);
}

/*
 * @routine C3:26B8 MenuBagSetAside
 * @routine C3:26E0 MenuBagSort
 * @routine C3:2706 MenuBagTakeKind
 * WHAT IT DOES: Sorts the bag: one kind of thing after the other, those of a kind as they stood.
 * HOW: A thing's kind is the little picture that stands before its name.
 */
static void sort_bag(void)
{
    u16 items[BAG_PLACES];
    u8 counts[BAG_PLACES];
    unsigned to = 0;

    memcpy(items, game.bag_items, sizeof items);
    memcpy(counts, game.bag_counts, sizeof counts);
    for (unsigned place = 0; place < BAG_PLACES; place++) {
        game.bag_items[place] = NOTHING;
    }
    memset(game.bag_counts, 0, sizeof game.bag_counts);
    for (unsigned kind = 0; kind < ARRANGE_KINDS; kind++) {
        for (unsigned from = 0; from < BAG_PLACES; from++) {
            if (items[from] != NOTHING && item_names[items[from]][0] == arrange_kinds[kind]) {
                game.bag_items[to] = items[from];
                game.bag_counts[to] = counts[from];
                to++;
            }
        }
    }
}

/*
 * @routine C3:267C MenuBagArrange
 * WHAT IT DOES: Arrange: sorts the bag by kind of item, shows it anew, and puts the hand at the top again.
 */
static void arrange(void)
{
    MenuClearMap(LAYER_1, SCREEN_FIRST);
    sort_bag();
    MenuItemRows();
    MenuItemChoiceLayout();
    MenuItemChoicesBegin();
}

/*
 * @routine C3:268E MenuBagRare
 * WHAT IT DOES: Rare: shows the list of rare items and moves the hand into it.
 * HOW: With the cursor setting on memory the hand goes where it last stood. This list has no mark beside it. A frame
 * later its step begins.
 */
static void show_rare(void)
{
    MenuRareItemsLayout();
    if (game.settings.cursor_memory) {
        menu_hand.column = hands_kept.rare.column;
        menu_hand.row = hands_kept.rare.row;
    }
    MenuRareItemsPlace();
    MenuRareListShow();
    MenuDescriptionReady();
    MenuRareItemDescribe();
}

/*
 * @routine C3:25F4 MenuStepBagOptions
 * @routine C3:261E MenuBagOptionChoose
 * WHAT IT DOES: The player picks Use, Arrange or Rare at the top of the bag's screen. B goes back to the main menu.
 */
Flow MenuStepBagOptions(void)
{
    enum { CHOOSES, USE_SHOWN, RARE_SHOWN };
    enum { USE, ARRANGE, RARE };
    FlowStep *step = FLOW_ENTER_PLAIN();

    switch (step->at) {
    case CHOOSES:
        menu_hands_shown &= ~ARROWS;
        menu_shows.no_description = true;
        MenuItemChoiceMove();
        if (!(buttons.pressed & BUTTON_A)) {
            if (buttons.pressed & BUTTON_B) {
                MenuSoundHandAlways();
                menu_step_next = STEP_MAIN_OPEN;
                menu_step = STEP_FADE_OUT;
            }
            break;
        }
        MenuSoundChosen();
        switch (menu_hand.number) {
        case USE:
            show_use();
            step->at = USE_SHOWN;
            return flow_wait();
        case ARRANGE:
            arrange();
            break;
        case RARE:
            show_rare();
            step->at = RARE_SHOWN;
            return flow_wait();
        }
        break;
    case USE_SHOWN:
        use_begin();
        break;
    case RARE_SHOWN:
        menu_hands_shown &= ~ARROWS;
        menu_step = STEP_RARE_LIST;
        break;
    }
    return flow_done();
}

/*
 * @routine C3:2741 MenuStepRareList
 * WHAT IT DOES: The player looks through the rare items; B goes back up to Use, Arrange and Rare.
 */
void MenuStepRareList(void)
{
    menu_shows.no_description = false;
    MenuRareItemsMove();
    MenuRareItemDescribe();
    if (buttons.pressed & BUTTON_B) {
        MenuSoundHandAlways();
        menu_step = STEP_BAG_OPTIONS;
        hands_kept.rare = (HandChoice){ menu_hand.column, menu_hand.row };
        MenuItemChoiceLayout();
        if (game.settings.cursor_memory) {
            menu_hand.column = hands_kept.bag_option.column;
            menu_hand.row = hands_kept.bag_option.row;
        }
        MenuItemChoicePlace();
        MenuItemKindsBlank();
    }
}

/*
 * @routine C3:2779 MenuStepBagSecond
 * WHAT IT DOES: An item was picked in the bag; the player picks a second place. The same one again uses the item;
 * another one changes the two round; B takes the choice back.
 */
void MenuStepBagSecond(void)
{
    u8 first = menu_chosen_number, second, count;
    u16 item;

    MenuItemListMove();
    MenuItemDescribe();
    if (buttons.pressed & BUTTON_B) {
        MenuSoundHandAlways();
        menu_hands_shown &= ~HAND_CHOSEN;
        menu_step = STEP_ITEM;
        return;
    }
    if (!(buttons.pressed & BUTTON_A)) {
        return;
    }
    MenuSoundChosen();
    menu_hands_shown &= ~HAND_CHOSEN;
    second = menu_hand.number;
    if (first == second) {
        MenuItemChosen();
        return;
    }
    menu_shows.no_description = true;
    menu_step = STEP_ITEM;
    item = game.bag_items[first];
    count = game.bag_counts[first];
    game.bag_items[first] = game.bag_items[second];
    game.bag_counts[first] = game.bag_counts[second];
    game.bag_items[second] = item;
    game.bag_counts[second] = count;
    MenuItemRows();
}
