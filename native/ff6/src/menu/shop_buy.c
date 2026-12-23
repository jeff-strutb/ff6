/* The shop: buying, from the list of goods to the money paid. */
#include "menu/menu_party.h"
#include "menu/menu_shops.h"
#include "data/menu_items_tables.h"

/* The hand on the pages that ask for a number. */
enum { NUMBER_HAND_X = 0x08, NUMBER_HAND_Y = 0x34 };

/*
 * @routine C3:B87D ShopLetLineStand
 * WHAT IT DOES: Leaves the shopkeeper's line on the screen for a while; then the goods come again.
 */
static void ShopLetLineStand(void)
{
    menu_step = STEP_SHOP_BOUGHT;
    menu_wait_frames = SHOP_MESSAGE_FRAMES;
}

/* The wrong sound, a line from the shopkeeper, and a wait. */
static void refuse(ShopsText text)
{
    MenuSoundWrong();
    ShopText(text);
    ShopLetLineStand();
}

/* The place of an item in the bag, or BAG_PLACES. */
static unsigned bag_place_of(u16 item)
{
    unsigned place = 0;

    while (place < BAG_PLACES && game.bag_items[place] != item) {
        place++;
    }
    return place;
}

/*
 * @routine C3:B5B7 ShopBuyDo
 * WHAT IT DOES: Puts what was bought into the bag, takes the money and says goodbye. That there is a place for it was
 * seen to before.
 */
void ShopBuyDo(void)
{
    u16 item = ShopChosenGoods();
    unsigned place = bag_place_of(item);

    if (place < BAG_PLACES) {
        game.bag_counts[place] += shop.number;
    } else {
        place = bag_place_of(NOTHING);
        if (place == BAG_PLACES) {
            refuse(SHOPS_TEXT_TOO_MANY);
            return;
        }
        game.bag_items[place] = item;
        game.bag_counts[place] = shop.number;
    }
    game.money -= ShopSumToPay();
    MenuMoneyLimit();
    ShopText(SHOPS_TEXT_BYE);
    ShopLetLineStand();
}

/*
 * @routine C3:B60E ShopStepBought
 * WHAT IT DOES: The step that leaves the shopkeeper's line on the screen for a while, then goes back to the goods.
 */
void ShopStepBought(void)
{
    if (menu_wait_frames == 0) {
        ShopShowGoods();
    }
}

/*
 * @routine C3:B7A3 ShopOpenBuying
 * WHAT IT DOES: "Buy" was chosen: starts the figures of the characters and the signs beside them, and shows the
 * goods.
 */
void ShopOpenBuying(void)
{
    ShopGoodsHandLayout();
    ShopGoodsHandPlace();
    ShopStartFigures();
    ShopStartSigns();
    ShopShowGoods();
}

/*
 * @routine C3:B7B3 ShopShowGoods
 * WHAT IT DOES: Shows the list of goods and lets the player choose.
 */
void ShopShowGoods(void)
{
    ShopShowGoodsPage();
    ShopDrawGoods();
    ShopCompareGoods();
    menu_step = STEP_SHOP_BUY_LIST;
}

/*
 * @routine C3:B83E ShopAskNumberToBuy
 * WHAT IT DOES: Asks how many are to be bought, unless the party has 99 or the bag has no place for it.
 */
static void ShopAskNumberToBuy(void)
{
    if (shop.owned >= MOST_OF_ONE
        || (bag_place_of(ShopChosenGoods()) == BAG_PLACES && bag_place_of(NOTHING) == BAG_PLACES)) {
        refuse(SHOPS_TEXT_TOO_MANY);
        return;
    }
    MenuSoundChosen();
    menu_hand.x = NUMBER_HAND_X;
    menu_hand.y = NUMBER_HAND_Y;
    menu_step = STEP_SHOP_BUY_AMOUNT;
    ShopBeginNumberPage();
    ShopShowItemToBuy();
    ShopText(SHOPS_TEXT_HOW_MANY_TO_BUY);
    ShopTurnToNumber();
}

/*
 * @routine C3:B7E6 ShopTryToBuy
 * WHAT IT DOES: A thing was chosen: asks how many, unless it cannot be bought. A tool is refused if there is one in
 * the bag already.
 */
void ShopTryToBuy(void)
{
    if (item_records[ShopChosenGoods()].kind == ITEM_TOOL && shop.in_bag != 0) {
        refuse(SHOPS_TEXT_ONE_IS_PLENTY);
        return;
    }
    if (shop.prices[menu_hand.number] > game.money) {
        refuse(SHOPS_TEXT_NEED_MONEY);
        return;
    }
    ShopAskNumberToBuy();
}

/*
 * @routine C3:B82F ShopCountRoom
 * WHAT IT DOES: Finds how many more of the chosen thing the party may have.
 */
void ShopCountRoom(void)
{
    shop.owned = (u8)(shop.in_bag + shop.worn);
    shop.room = (u8)(MOST_OF_ONE - shop.owned);
}
