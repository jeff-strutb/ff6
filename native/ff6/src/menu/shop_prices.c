/* The shop: what things cost here, and to whom. */
#include "data/menu_items_tables.h"
#include "menu/menu_shops.h"

/* The pictures of the characters that the prices know. */
enum { TERRA = 0, EDGAR = 4, CELES = 6, RELM = 8 };

static bool buyer_is_a_woman(void)
{
    u16 buyer = menu_request.operand_second;

    return buyer == CELES || buyer == RELM || buyer == TERRA;
}

/*
 * @routine C3:BA58 ShopPriceHalf
 */
static u16 ShopPriceHalf(u16 price)
{
    return price / 2;
}

/* A price holds at the most there can be. */
static u16 hold_price(u32 price)
{
    enum { MOST = 0xFFFF };

    return price < MOST ? (u16)price : MOST;
}

/*
 * @routine C3:BA4F ShopPriceHalfMore
 */
static u16 ShopPriceHalfMore(u16 price)
{
    return hold_price((u32)price + price / 2);
}

/*
 * @routine C3:BA2C ShopChangePrice
 * @routine C3:BA55 ShopPriceSame
 * @routine C3:BA56 ShopPriceDouble
 * @routine C3:BA5A ShopPriceKindToWomen
 * @routine C3:BA76 ShopPriceKindToMen
 * @routine C3:BA92 ShopPriceForEdgar
 * WHAT IT DOES: Changes a price as this shop does.
 */
static u16 ShopChangePrice(u16 price)
{
    switch (shop.record->price_rule) {
    case PRICE_HALF_MORE:
        return ShopPriceHalfMore(price);
    case PRICE_DOUBLE:
        return hold_price((u32)price * 2);
    case PRICE_HALF:
        return ShopPriceHalf(price);
    case PRICE_KIND_TO_WOMEN:
        return buyer_is_a_woman() ? ShopPriceHalf(price) : ShopPriceHalfMore(price);
    case PRICE_KIND_TO_MEN:
        return buyer_is_a_woman() ? ShopPriceHalfMore(price) : ShopPriceHalf(price);
    case PRICE_FOR_EDGAR:
        return menu_request.operand_second == EDGAR ? ShopPriceHalf(price) : price;
    default:
        return price;
    }
}

/*
 * @routine C3:BA0C ShopFindPrice
 * WHAT IT DOES: Finds what an item costs in this shop.
 */
u16 ShopFindPrice(u16 item)
{
    return ShopChangePrice(item_records[item].price);
}

/*
 * @routine C3:BB53 ShopSumToPay
 * WHAT IT DOES: Finds what the chosen number of the chosen goods costs.
 */
u32 ShopSumToPay(void)
{
    return (u32)shop.prices[menu_hand.number] * shop.number;
}

/*
 * @routine C3:BB65 ShopSumToGet
 * WHAT IT DOES: Finds what the chosen number of a thing from the bag brings: half its price, whatever the shop's own
 * rule.
 */
u32 ShopSumToGet(void)
{
    return (u32)(item_records[ShopChosenInBag()].price / 2) * shop.number;
}

/*
 * @routine C3:BBC0 ShopWriteNumber
 * @routine C3:BBD7 ShopWriteSum
 * WHAT IT DOES: Writes the number being asked for and a sum of money.
 */
static void write_number_and_sum(u32 sum)
{
    ShopHeading(SHOPS_TEXT_GP_OF_SUM);
    MenuNumber(MENU_PLACE(LAYER_3, 17, 7), shop.number, 2, LETTERS_WHITE);
    MenuNumber(MENU_PLACE(LAYER_3, 12, 9), sum, 7, LETTERS_WHITE);
}

/*
 * @routine C3:BBAE ShopShowSumToPay
 * WHAT IT DOES: Shows the number to buy and what it costs.
 */
void ShopShowSumToPay(void)
{
    write_number_and_sum(ShopSumToPay());
}

/*
 * @routine C3:BBB7 ShopShowSumToGet
 * WHAT IT DOES: Shows the number to sell and what it brings.
 */
void ShopShowSumToGet(void)
{
    write_number_and_sum(ShopSumToGet());
}
