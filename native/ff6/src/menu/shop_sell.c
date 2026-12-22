/* The shop: selling, from the bag's list to the money got. */
#include "menu/ending_scenes.h"
#include "menu/menu_items.h"
#include "menu/menu_party.h"
#include "menu/menu_shops.h"

enum { TEN = 10, NUMBER_HAND_X = 0x08, NUMBER_HAND_Y = 0x34 };

/*
 * @routine C3:B616 ShopStepSellChoose
 * WHAT IT DOES: The step in which the player chooses in the bag what to sell. Turning a page comes first and ends it.
 */
Flow ShopStepSellChoose(void)
{
    enum { CHOOSING, GOING_BACK, ASKING };
    FlowStep *step = FLOW_ENTER_PLAIN();

    switch (step->at) {
    case CHOOSING:
        menu_shows.no_description = true;
        menu_list.kind = LIST_ITEMS;
        if (MenuListTurnPage()) {
            return flow_done();
        }
        MenuItemListMove();
        if (buttons.pressed & BUTTON_B) {
            MenuSoundHandAlways();
            step->at = GOING_BACK;
            break;
        }
        if (!(buttons.pressed & BUTTON_A)) {
            return flow_done();
        }
        if (ShopChosenInBag() == NOTHING) {
            MenuSoundWrong();
            MenuFlickerStart();
            return flow_done();
        }
        MenuSoundChosen();
        menu_hands_shown &= (u8)~ARROWS;
        MenuClearMap(LAYER_1, SCREEN_FIRST);
        step->at = ASKING;
        return flow_wait();

    case ASKING:
        menu_step = STEP_SHOP_SELL_NUMBER;
        menu_hand.x = NUMBER_HAND_X;
        menu_hand.y = NUMBER_HAND_Y;
        ShopBeginNumberPage();
        ShopShowItemToSell();
        ShopText(SHOPS_TEXT_HOW_MANY_TO_SELL);
        ShopTurnToNumber();
        return flow_done();
    }
    if (ShopBackToChoice() == FLOW_WAITS) {
        return FLOW_WAITS;
    }
    return flow_done();
}

/* The directions change the number to sell: across by one, up and down by ten, from 1 to what there is. */
static void change_number(void)
{
    if (buttons.repeating & BUTTON_RIGHT) {
        MenuSoundHand();
        if (shop.number != shop.in_bag) {
            shop.number++;
        }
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
        shop.number = shop.number + TEN < shop.in_bag ? (u8)(shop.number + TEN) : shop.in_bag;
    } else if (buttons.repeating & BUTTON_DOWN) {
        MenuSoundHand();
        shop.number = shop.number > TEN ? (u8)(shop.number - TEN) : 1;
    }
}

/*
 * @routine C3:B708 ShopSellDo
 * WHAT IT DOES: Gives the money for what is sold and takes it out of the bag.
 */
static void ShopSellDo(void)
{
    u8 place = menu_hand.number;

    game.money += ShopSumToGet();
    if (shop.number != shop.in_bag) {
        game.bag_counts[place] -= shop.number;
    } else {
        game.bag_items[place] = NOTHING;
        game.bag_counts[place] = 0;
    }
    MenuMoneyLimit();
    ShopText(SHOPS_TEXT_BYE);
    menu_step = STEP_SHOP_SOLD;
    menu_wait_frames = SHOP_MESSAGE_FRAMES;
}

/*
 * @routine C3:B676 ShopStepSellNumber
 * WHAT IT DOES: The step in which the player sets how many to sell. What is shown is the number that A sells.
 */
void ShopStepSellNumber(void)
{
    MenuShopFlagsAmount();
    MenuShopTextOfOwned();
    change_number();
    ShopShowSumToGet();
    if (buttons.pressed & BUTTON_B) {
        MenuSoundHandAlways();
        ShopShowFirstPage();
        ShopShowBagAgain();
    } else if (buttons.pressed & BUTTON_A) {
        MenuEffectBF();
        ShopSellDo();
    }
}

/*
 * @routine C3:B752 ShopStepSold
 * WHAT IT DOES: The step that leaves the shopkeeper's line on the screen for a while, then shows the bag again.
 */
void ShopStepSold(void)
{
    if (menu_wait_frames != 0) {
        return;
    }
    ShopShowFirstPage();
    ShopShowBagAgain();
}
