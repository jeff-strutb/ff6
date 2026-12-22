/* The colosseum's first screen: which item is bet. */
#include "menu/ending_scenes.h"
#include "menu/menu_items.h"
#include "menu/menu_party.h"
#include "menu/menu_shops.h"

/*
 * @routine C3:AD6E MenuBetTitle
 * @routine C3:AD80 MenuBetQuestion
 * WHAT IT DOES: Writes the colosseum's name at the top and the request to choose an item.
 */
static void MenuBetTexts(void)
{
    MenuClearMap(LAYER_3, SCREEN_FIRST);
    MenuTextHere(&shops_texts, SHOPS_TEXT_COLOSSEUM, LETTERS_3_BLUE);
    MenuItemDescriptionTiles();
    MenuTextHere(&shops_texts, SHOPS_TEXT_CHOOSE_BET, LETTERS_WHITE);
}

/*
 * @routine C3:AD27 MenuBetDraw
 * WHAT IT DOES: Draws the screen of the item to bet: four windows, the title, the question, the list and the text
 * about the item.
 */
static void MenuBetDraw(void)
{
    static const MenuBox windows[] = {
        { VER(12, 8), 1, VER(17, 21), 2 }, { 1, 1, VER(9, 5), 2 }, { 1, 5, 28, 3 }, { 1, 10, 28, 15 }
    };
    unsigned i;

    for (i = 0; i < COUNT(windows); i++) {
        MenuWindow(&windows[i]);
    }
    MenuClearMap(LAYER_3, SCREEN_RIGHT);
    MenuClearMap(LAYER_3, SCREEN_BELOW);
    MenuClearMap(LAYER_3, SCREEN_BELOW_RIGHT);
    MenuBetTexts();
    MenuOwnedLettersSend();
    MenuClearMap(LAYER_1, SCREEN_RIGHT);
    MenuItemRowsAnew();
    MenuItemDescribe();
}

/*
 * @routine C3:ACAA MenuStepBetOpen
 * WHAT IT DOES: The step that opens the colosseum's list of items to bet. The item bet before goes back into the bag.
 */
Flow MenuStepBetOpen(void)
{
    enum { DRAW, SHOW };
    FlowStep *step = FLOW_ENTER_PLAIN();

    if (step->at == DRAW) {
        menu_request.operand = 0;
        MenuBagAdd(colosseum.bet);
        MenuItemListReady();
        MenuItemListPlace();
        MenuBetDraw();
        MenuWindowShading(SHADING_WHOLE);
        MenuItemListTasks();
        MenuLetterColourSet();
        step->at = SHOW;
        return flow_wait();
    }
    menu_step_next = STEP_BET;
    menu_hands_shown = HAND_MAIN;
    MenuScreenOn();
    return flow_done();
}

/* The menu is left, or goes on to the fighter, behind a fade. */
static void leave_for(MenuStep next)
{
    menu_step_next = next;
    menu_step = STEP_FADE_OUT;
}

/*
 * @routine C3:ACDC MenuStepBet
 * WHAT IT DOES: The step in which the item to bet is chosen. Nothing more is done in a frame in which the list turns
 * a page.
 */
void MenuStepBet(void)
{
    menu_shows.no_description = false;
    menu_list.kind = LIST_ITEMS;
    if (MenuListTurnPage()) {
        return;
    }
    MenuItemListMove();
    MenuItemDescribe();
    if (buttons.pressed & BUTTON_A) {
        u8 item = game.bag_items[menu_hand.number];

        if (item != NOTHING) {
            colosseum.bet = item;
            MenuSoundChosen();
            leave_for(STEP_FIGHTER_OPEN);
            return;
        }
        MenuSoundWrong();
        MenuFlickerStart();
    }
    if (buttons.pressed & BUTTON_B) {
        MenuSoundHandAlways();
        colosseum.bet = NOTHING;
        leave_for(STEP_LEAVE);
    }
}
