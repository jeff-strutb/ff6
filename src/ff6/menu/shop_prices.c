/* The shop: what things cost here, and to whom. */
#include "ff6.h"

enum { ITEM_PRICE = 0x001C };

/* Characters the prices know. The buyer's number is at $0202. */
enum { TERRA = 0, EDGAR = 4, CELES = 6, RELM = 8 };

/* Writes a text of this bank. The Japanese writer hands its carry on only if a text is empty,
   and none of these is. */
static void write_text(u16 text)
{
#if JP
    (void)MenuFrameTilesOrText(text, false);
#else
    (void)MenuTextHere(text);
#endif
}

static bool buyer_is_a_woman(void)
{
    u8 buyer = rd8(menu_operand_second);

    return buyer == CELES || buyer == RELM || buyer == TERRA;
}

/*
 * @routine C3:BA0C ShopFindPrice
 * WHAT IT DOES: Finds what an item costs in this shop.
 * HOW: The price in the item's record, changed as the shop does; it goes to $F3 for writing and to
 * the list at $7E:9F09.
 * WAITS: no.
 * Entry: the item's record in the multiplier's result, the place in the list at $F1. Exit: nothing.
 */
void ShopFindPrice(void)
{
    u16 record = rd16(MPYL);
    u16 price = ShopChangePrice(rd16(item_data + (u16)(record + ITEM_PRICE)));
    u16 n;

    wr16(menu_scratch_word_2, price);
    n = rd16(menu_scratch_word_1);
    price = rd16(menu_scratch_word_2);
    wr16(shop_prices + (u16)(n << 1), price);
}

/*
 * @routine C3:BA2C ShopChangePrice
 * WHAT IT DOES: Changes a price as this shop does.
 * HOW: Bits 3 to 5 of the shop's first byte choose from a jump table of seven rules.
 * WAITS: no.
 * Entry: A is the price. Exit: A is the changed price.
 */
u16 ShopChangePrice(u16 a)
{
    enum { PRICE_RULE = 0x38 };
    u16 shop = rd16(menu_member_record);
    u8 rule = rd8(shop_data + shop) & PRICE_RULE;

    return ShopPriceTable(rule >> 2, a);
}

/*
 * @routine C3:BA4F ShopPriceHalfMore
 * WHAT IT DOES: Price rule 1: half as much again.
 * HOW: The price and its half are added, 16 bits.
 * WAITS: no.
 * Entry: A is the price. Exit: A is the changed price.
 */
u16 ShopPriceHalfMore(u16 a)
{
    wr16(menu_scratch_address_1, a);
    a = (u16)((a >> 1) + rd16(menu_scratch_address_1));
    ShopPriceSame();
    return a;
}

/*
 * @routine C3:BA55 ShopPriceSame
 * WHAT IT DOES: Price rule 0: the price stays.
 * HOW: Returns at once; the price stays in A.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void ShopPriceSame(void)
{
}

/*
 * @routine C3:BA56 ShopPriceDouble
 * WHAT IT DOES: Price rule 2: twice as much.
 * HOW: 16 bits.
 * WAITS: no.
 * Entry: A is the price. Exit: A is the changed price.
 */
u16 ShopPriceDouble(u16 a)
{
    return (u16)(a << 1);
}

/*
 * @routine C3:BA58 ShopPriceHalf
 * WHAT IT DOES: Price rule 3: half.
 * HOW: Rounded down.
 * WAITS: no.
 * Entry: A is the price. Exit: A is the changed price.
 */
u16 ShopPriceHalf(u16 a)
{
    return a >> 1;
}

/*
 * @routine C3:BA5A ShopPriceKindToWomen
 * WHAT IT DOES: Price rule 4: half for a woman, half as much again for a man.
 * HOW: Characters 0, 6 and 8 at the head of the party pay half.
 * WAITS: no.
 * Entry: A is the price, the buyer at $0202. Exit: A is the changed price.
 */
u16 ShopPriceKindToWomen(u16 a)
{
    if (buyer_is_a_woman()) {
        return ShopPriceHalf(a);
    }
    return ShopPriceHalfMore(a);
}

/*
 * @routine C3:BA76 ShopPriceKindToMen
 * WHAT IT DOES: Price rule 5: half for a man, half as much again for a woman.
 * HOW: The other way round from rule 4.
 * WAITS: no.
 * Entry: A is the price, the buyer at $0202. Exit: A is the changed price.
 */
u16 ShopPriceKindToMen(u16 a)
{
    if (buyer_is_a_woman()) {
        return ShopPriceHalfMore(a);
    }
    return ShopPriceHalf(a);
}

/*
 * @routine C3:BA92 ShopPriceForEdgar
 * WHAT IT DOES: Price rule 6: half for character 4, the full price for all others.
 * HOW: Compares the buyer's number.
 * WAITS: no.
 * Entry: A is the price, the buyer at $0202. Exit: A is the changed price.
 */
u16 ShopPriceForEdgar(u16 a)
{
    if (rd8(menu_operand_second) == EDGAR) {
        return ShopPriceHalf(a);
    }
    return a;
}

/*
 * @routine C3:BB53 ShopSumToPay
 * WHAT IT DOES: Finds what the chosen number of the chosen goods costs.
 * HOW: Takes the price of one from the list at $7E:9F09 and goes on with the multiplication.
 * WAITS: no.
 * Entry: the choice at $4B, the number at $28. Exit: the sum at $F1, 24 bits.
 */
void ShopSumToPay(void)
{
    u8 choice = rd8(menu_hand_number);
    u16 price = rd16(shop_prices + (u8)(choice << 1));

    wr16(menu_scratch_word_1, price);
    ShopMultiply();
}

/*
 * @routine C3:BB65 ShopSumToGet
 * WHAT IT DOES: Finds what the chosen number of a thing from the bag brings.
 * HOW: Half the price in the item's record, whatever the shop's own rule, times the number.
 * WAITS: for the part of a line outside the picture.
 * Entry: the bag's place at $4B, the number at $28. Exit: the sum at $F1, 24 bits.
 */
void ShopSumToGet(void)
{
    u16 record, price;

    MenuItemRecordOffset(ShopChosenInBag().a);
    record = rd16(MPYL);
    price = rd16(item_data + (u16)(record + ITEM_PRICE));
    wr16(menu_scratch_word_1, price >> 1);
    ShopMultiply();
}

/*
 * @routine C3:BB81 ShopMultiply
 * WHAT IT DOES: Multiplies a price by a number.
 * HOW: Two 8 by 8 multiplications: the first product goes to $ED with a 0 above it, and the second
 * is added from its second byte on.
 * WAITS: no.
 * Entry: the price at $F1, 16 bits; the number at $28. Exit: the product at $F1, 24 bits.
 */
void ShopMultiply(void)
{
    u8 factor, low;
    u16 product, upper;

    factor = rd8(menu_scratch_word_1);
    wr8(WRMPYA, factor);
    factor = rd8(menu_chosen_number);
    wr8(WRMPYB, factor);
    wr8(menu_scratch_address_3, 0);
    product = rd16(RDMPYL);
    wr16(menu_scratch_bank_2, product);
    factor = rd8(menu_scratch_word_1 + 1);
    wr8(WRMPYA, factor);
    factor = rd8(menu_chosen_number);
    wr8(WRMPYB, factor);
    upper = rd16(menu_scratch_bank_2 + 1);
    product = rd16(RDMPYL);
    wr16(menu_scratch_word_1 + 1, (u16)(upper + product));
    low = rd8(menu_scratch_bank_2);
    wr8(menu_scratch_word_1, low);
}

/*
 * @routine C3:BBAE ShopShowSumToPay
 * WHAT IT DOES: Shows the number to buy and what it costs.
 * HOW: The number, then the sum.
 * WAITS: no.
 * Entry: the choice at $4B, the number at $28. Exit: nothing.
 */
void ShopShowSumToPay(void)
{
    ShopWriteNumber();
    ShopSumToPay();
    ShopWriteSum();
}

/*
 * @routine C3:BBB7 ShopShowSumToGet
 * WHAT IT DOES: Shows the number to sell and what it brings.
 * HOW: The number, then the sum.
 * WAITS: for the part of a line outside the picture.
 * Entry: the bag's place at $4B, the number at $28. Exit: nothing.
 */
void ShopShowSumToGet(void)
{
    ShopWriteNumber();
    ShopSumToGet();
    ShopWriteSum();
}

/*
 * @routine C3:BBC0 ShopWriteNumber
 * WHAT IT DOES: Writes the number being asked for, and the letters for money beside the sum.
 * HOW: Two digits.
 * WAITS: no.
 * Entry: the number at $28. Exit: nothing.
 */
void ShopWriteNumber(void)
{
    ShopHeadingColour();
    write_text(VER(0xC33D, 0xD290));        /* "GP" */
    ShopPlainColour();
    (void)MenuNumberByte(rd8(menu_chosen_number));
    (void)MenuDigitsLastTwoOfThree(0x7A2B);
}

/*
 * @routine C3:BBD7 ShopWriteSum
 * WHAT IT DOES: Writes a sum of money.
 * HOW: Seven digits.
 * WAITS: no.
 * Entry: the sum at $F1, used up. Exit: nothing.
 */
void ShopWriteSum(void)
{
    MenuNumberLong();
    MenuDigitsLastSevenOfEight(0x7AA1);
}
