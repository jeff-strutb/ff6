/* The shop: opening it, choosing between buying, selling and leaving, and the buying steps. */
#include "menu/ending_scenes.h"
#include "menu/menu_items.h"
#include "menu/menu_party.h"
#include "menu/menu_shops.h"

enum { TEN = 10 };

/*
 * @routine C3:B466 MenuStepShopOpen
 * @routine C3:B469 MenuShopOpen
 * WHAT IT DOES: Opens the shop, with the hand on the choice between buying, selling and leaving.
 */
void MenuStepShopOpen(void)
{
    MenuScreenOff();
    MenuClearScroll();
    if (!JP) {
        MenuWindowMaskStop();
    }
    shop.record = &shop_records[menu_request.operand];
    menu_hands_shown = HAND_MAIN;
    menu_list.first_row = 0;
    ShopChoiceHandLayout();
    ShopChoiceHandPlace();
    MenuHandTaskStart();
    ShopDrawScreen();
    MenuItemListEffects();
    ShopLineSpacing();
    menu_step_next = STEP_SHOP_CHOICE;
    menu_step = STEP_FADE_IN;
    MenuScreenOn();
}

/*
 * @routine C3:B49B MenuStepShopChoice
 * WHAT IT DOES: The step in which buying, selling or leaving is chosen.
 */
void MenuStepShopChoice(void)
{
    ShopChoiceHandMove();
    if (buttons.pressed & BUTTON_A) {
        MenuSoundChosen();
        ShopChoiceTaken();
    } else if (buttons.pressed & BUTTON_B) {
        MenuSoundHandAlways();
        MenuShopLeave();
    }
}

/*
 * @routine C3:B4B3 MenuShopLeave
 * WHAT IT DOES: Leaves the shop.
 */
void MenuShopLeave(void)
{
    menu_request.answer = 0;
    menu_step_next = STEP_LEAVE;
    menu_step = STEP_FADE_OUT;
}

/*
 * @routine C3:B4BD MenuStepShopBuyList
 * WHAT IT DOES: The step in which the thing to buy is chosen. How many of the one under the hand the party has is
 * shown.
 */
Flow MenuStepShopBuyList(void)
{
    enum { CHOOSING, GOING_BACK };
    FlowStep *step = FLOW_ENTER_PLAIN();

    if (step->at == CHOOSING) {
        menu_shows.no_description = true;
        ShopGoodsHandMove();
        ShopShowInBag();
        ShopShowWornToBuy();
        if (!(buttons.pressed & BUTTON_B)) {
            if (buttons.pressed & BUTTON_A) {
                ShopCountRoom();
                ShopTryToBuy();
            }
            return flow_done();
        }
        MenuSoundHandAlways();
        step->at = GOING_BACK;
    }
    if (ShopBackToChoice() == FLOW_WAITS) {
        return FLOW_WAITS;
    }
    return flow_done();
}

/*
 * @routine C3:B4E6 MenuShopFlagsAmount
 * WHAT IT DOES: On the pages that ask for a number the description is shown, and it goes on from frame to frame.
 */
void MenuShopFlagsAmount(void)
{
    menu_shows.no_description = false;
    menu_shows.description_goes_on = true;
}

/*
 * @routine C3:B4EF MenuShopTextOfWare
 * WHAT IT DOES: Has the text about the chosen one of the goods written.
 */
static void MenuShopTextOfWare(void)
{
    MenuExplain(&item_texts, ShopChosenGoods());
}

/*
 * @routine C3:B4F8 MenuShopTextOfOwned
 * WHAT IT DOES: Has the text about the chosen thing in the bag written.
 */
void MenuShopTextOfOwned(void)
{
    MenuExplain(&item_texts, ShopChosenInBag());
}

/* So many more, if they fit into the bag and the money is enough. */
static void raise_number(u8 by)
{
    if (shop.number + by <= shop.room) {
        shop.number += by;
        if (ShopSumToPay() > game.money) {
            shop.number -= by;
        }
    }
}

/* The directions change the number to buy: across by one, up and down by ten. */
static void change_number(void)
{
    if (buttons.repeating & BUTTON_RIGHT) {
        MenuSoundHand();
        raise_number(1);
        return;
    }
    if (buttons.repeating & BUTTON_LEFT) {
        MenuSoundHand();
        if (shop.number == 1) {
            return;
        }
        shop.number--;
    }
    if (buttons.repeating & BUTTON_UP) {
        MenuSoundHand();
        raise_number(TEN);
    } else if (buttons.repeating & BUTTON_DOWN) {
        MenuSoundHand();
        shop.number = shop.number > TEN ? (u8)(shop.number - TEN) : 1;
    }
}

/*
 * @routine C3:B505 MenuStepShopBuyAmount
 * WHAT IT DOES: The step in which how many to buy is chosen: from 1 to what fits into the bag and the money pays for.
 * HOW: What is shown is the number that A buys. The original showed the one before the buttons, and did not look at A
 * and B in most frames in which it changed.
 */
void MenuStepShopBuyAmount(void)
{
    MenuShopFlagsAmount();
    MenuShopTextOfWare();
    change_number();
    ShopShowSumToPay();
    if (buttons.pressed & BUTTON_B) {
        MenuSoundHandAlways();
        ShopShowGoods();
    } else if (buttons.pressed & BUTTON_A) {
        MenuEffectBF();
        ShopBuyDo();
    }
}
