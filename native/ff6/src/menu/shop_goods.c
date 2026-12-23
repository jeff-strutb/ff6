/* The shop: the list of goods, what is known of one of them, and how many the party has. */
#include <string.h>

#include "data/btlgfx_targets_tables.h"
#include "data/menu_items_tables.h"
#include "menu/menu_items.h"
#include "menu/menu_shops.h"

/* Rows of layer 3: the names stand a row higher in Japanese, where the letters are two tiles high. */
#define GOODS_ROW VER(7, 6)
#define GOODS_COLUMN VER(2, 3)
#define PRICE_COLUMN VER(15, 14)
#define PRICE_BELOW VER(0, 1)

/*
 * @routine C3:C068 ShopCopyItemName
 * @routine C3:B263 MenuColosseumItemName
 * WHAT IT DOES: Writes an item's name.
 */
void ShopDrawItemName(MenuPlace place, u16 item)
{
    u8 letters[sizeof item_names[0] + 1];

    memcpy(letters, item_names[item], ITEM_NAME_LETTERS);
    letters[ITEM_NAME_LETTERS] = 0;
    MenuBuiltText(place, letters, LETTERS_WHITE);
}

/*
 * @routine C3:BC57 ShopCountGoodsInBag
 * WHAT IT DOES: Finds how many of each of the goods are in the bag.
 */
static void ShopCountGoodsInBag(void)
{
    unsigned n, place;

    for (n = 0; n < SHOP_GOODS; n++) {
        shop.goods_in_bag[n] = 0;
        for (place = 0; place < BAG_PLACES && shop.record->goods[n] != NOTHING; place++) {
            if (game.bag_items[place] == shop.record->goods[n]) {
                shop.goods_in_bag[n] = game.bag_counts[place];
                break;
            }
        }
    }
}

/*
 * @routine C3:B986 ShopDrawGoods
 * WHAT IT DOES: Writes the list of goods with their prices, and for the chosen one how many the party has.
 */
void ShopDrawGoods(void)
{
    u8 n;

    ShopDrawHeading();
    ShopText(SHOPS_TEXT_HELP_YOURSELF);
    ShopWriteOwnedHeadings();
    menu_hand.rows = 0;
    for (n = 0; n < SHOP_GOODS; n++) {
        u16 item = shop.record->goods[n];
        u8 row = (u8)(GOODS_ROW + 2 * n);

        if (item != NOTHING) {
            ShopDrawItemName(MENU_PLACE(LAYER_3, GOODS_COLUMN, row), item);
            shop.prices[n] = ShopFindPrice(item);
            MenuNumber(MENU_PLACE(LAYER_3, PRICE_COLUMN, (u8)(row + PRICE_BELOW)), shop.prices[n], 5, LETTERS_WHITE);
            menu_hand.rows++;
        }
    }
    ShopCountGoodsInBag();
    ShopShowInBag();
    ShopShowWornToBuy();
}

/*
 * @routine C3:BC87 ShopWriteInBag
 * WHAT IT DOES: Writes how many of an item are in the bag.
 */
static void ShopWriteInBag(void)
{
    MenuNumber(MENU_PLACE(LAYER_3, 27, 11), shop.in_bag, 2, LETTERS_WHITE);
}

/*
 * @routine C3:BC84 ShopShowInBag
 * @routine C3:BC92 ShopGoodsInBag
 * WHAT IT DOES: Shows how many of the chosen one of the goods are in the bag.
 */
void ShopShowInBag(void)
{
    shop.in_bag = shop.goods_in_bag[menu_hand.number];
    ShopWriteInBag();
}

/*
 * @routine C3:BC9D ShopShowBagNumber
 * WHAT IT DOES: Shows how many there are of the chosen thing in the bag.
 */
static void ShopShowBagNumber(void)
{
    shop.in_bag = game.bag_counts[menu_hand.number];
    ShopWriteInBag();
}

/*
 * @routine C3:BF69 ShopWriteWorn
 * WHAT IT DOES: Counts how many of an item the characters of the roster wear, guests left out, and writes the number.
 */
static void ShopWriteWorn(u16 item)
{
    unsigned n, place;

    shop.worn = 0;
    for (n = 0; n < CHARACTERS; n++) {
        const Character *who = &game.characters[n];

        if (ShopInLine(n)) {
            for (place = 0; place < GEAR_PLACES; place++) {
                shop.worn += who->gear[place] == item;
            }
        }
    }
    MenuNumber(MENU_PLACE(LAYER_3, 27, 15), shop.worn, 2, LETTERS_WHITE);
}

/*
 * @routine C3:BCA8 ShopShowWornToBuy
 * WHAT IT DOES: Shows how many of the chosen one of the goods the characters wear.
 */
void ShopShowWornToBuy(void)
{
    ShopWriteWorn(ShopChosenGoods());
}

/*
 * @routine C3:BF66 ShopShowWornToSell
 * WHAT IT DOES: Shows how many of the chosen thing in the bag the characters wear as well.
 */
static void ShopShowWornToSell(void)
{
    ShopWriteWorn(ShopChosenInBag());
}

/*
 * @routine C3:BAF8 ShopWriteStrength
 * @routine C3:BAEC ShopStrengthToBuy
 * @routine C3:BAF2 ShopStrengthToSell
 * WHAT IT DOES: Shows how strong a weapon is or how well a piece of armour guards. Tools and things that are used up
 * have neither. The Japanese version writes no further mark for a weapon.
 */
static void ShopWriteStrength(u16 item)
{
    const ItemRecord *record = &item_records[item];
    bool weapon = record->kind == ITEM_WEAPON;

    if (record->kind == ITEM_TOOL || record->kind == ITEM_FOR_USE) {
        return;
    }
    MenuNumber(MENU_PLACE(LAYER_3, 16, 13), record->power, 3, LETTERS_WHITE);
    ShopHeading(weapon ? SHOPS_TEXT_ATTACK : SHOPS_TEXT_DEFENCE);
    if (!JP || !weapon) {
        ShopHeading(SHOPS_TEXT_STRENGTH_MARK);
    }
}

/* Where the item's name goes on the page that asks for a number. */
static void write_name(u16 item)
{
    ShopDrawItemName(MENU_PLACE(LAYER_3, 3, VER(7, 6)), item);
}

/*
 * @routine C3:BABA ShopShowItemToBuy
 * WHAT IT DOES: Fills the page that asks how many to buy.
 */
void ShopShowItemToBuy(void)
{
    ShopWriteStrength(ShopChosenGoods());
    ShopShowInBag();
    ShopShowWornToBuy();
    write_name(ShopChosenGoods());
    shop.number = 1;
    ShopShowSumToPay();
}

/*
 * @routine C3:BAD3 ShopShowItemToSell
 * WHAT IT DOES: Fills the page that asks how many to sell.
 */
void ShopShowItemToSell(void)
{
    ShopShowBagNumber();
    ShopShowWornToSell();
    ShopWriteStrength(ShopChosenInBag());
    write_name(ShopChosenInBag());
    shop.number = 1;
    ShopShowSumToGet();
}

/*
 * @routine C3:BFC2 ShopChosenGoods
 * WHAT IT DOES: Tells which item is under the hand in the list of goods.
 */
u8 ShopChosenGoods(void)
{
    return shop.record->goods[menu_hand.number];
}

/*
 * @routine C3:BFCB ShopChosenInBag
 * WHAT IT DOES: Tells which item is under the hand in the bag's list.
 */
u16 ShopChosenInBag(void)
{
    return game.bag_items[menu_hand.number];
}
