/* The shop: the list of goods, what is known of one of them, and how many the party has. */
#include "ff6.h"

enum { GOODS = 8, NOTHING = 0xFF, BAG_PLACES = 0x100 };

/* Kinds of item: the low three bits of its record's first byte. */
enum { KIND_BITS = 0x07, KIND_TOOL = 0, KIND_WEAPON = 1, KIND_USED_UP = 6 };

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

/*
 * @routine C3:B986 ShopDrawGoods
 * WHAT IT DOES: Writes the list of goods with their prices.
 * HOW: For each of eight: the place in the map comes from a list in this bank, the item from the
 * shop's record. An item goes to $7E:9D89 on, its price to $7E:9F09 on. $FF is an empty place. The
 * number of goods becomes the number of rows for the hand. Then what the party has of them is counted
 * and that of the chosen one shown.
 * WAITS: for the parts of lines outside the picture.
 * Entry: nothing. Exit: nothing.
 */
void ShopDrawGoods(void)
{
    enum { PRICE_FROM_NAME = VER(0x001A, 0x0056) };
    u16 n, place, shop;
    u8 item, rows;

    ShopDrawHeading();
    write_text(VER(0xC385, 0xD2D8));        /* "Help yourself!" */
    ShopWriteOwnedHeadings();
    n = rd16(zero_word);
    wr16(menu_scratch_word_1, n);
    wr8(menu_scratch_row, 0);
    do {
        n = rd16(menu_scratch_word_1);
        place = rd16(shop_goods_lines + (u16)(n << 1));
        wr16(menu_built_text, place);
        n = rd16(menu_scratch_word_1);
        shop = rd16(menu_member_record);
        item = rd8(shop_data + (u16)(n + shop + 1));
        n = rd16(menu_scratch_word_1);
        wr8(menu_list_entries + n, item);
        if (item != NOTHING) {
            ShopCopyItemName(item);
            (void)MenuBuiltText(false);
            n = rd16(menu_scratch_word_1);
            MenuItemRecordOffset(rd8(menu_list_entries + n));
            ShopFindPrice();
            (void)MenuNumberWord();
            place = rd16(menu_built_text);
            MenuDigitsFive((u16)(place + PRICE_FROM_NAME));
            (void)inc8(menu_scratch_row);
        }
        n = (u16)(rd16(menu_scratch_word_1) + 1);
        wr16(menu_scratch_word_1, n);
    } while (n != GOODS);
    rows = rd8(menu_scratch_row);
    wr8(menu_hand_rows, rows);
    ShopCountGoodsInBag();
    ShopShowInBag();
    ShopShowWornToBuy();
}

/*
 * @routine C3:BABA ShopShowItemToBuy
 * WHAT IT DOES: Fills the page that asks how many to buy.
 * HOW: The item's strength, how many are in the bag and how many worn, its name, and a number that
 * begins at 1 with what it costs.
 * WAITS: for the parts of lines outside the picture.
 * Entry: the choice at $4B; the place of the name begun at $7E:9E89. Exit: nothing.
 */
void ShopShowItemToBuy(void)
{
    ShopStrengthToBuy();
    ShopShowInBag();
    ShopShowWornToBuy();
    ShopCopyItemName(LO(ShopChosenGoods().a));
    (void)MenuBuiltText(true);
    wr8(menu_chosen_number, 1);
    (void)ShopShowSumToPay();
}

/*
 * @routine C3:BAD3 ShopShowItemToSell
 * WHAT IT DOES: Fills the page that asks how many to sell.
 * HOW: As the page for buying, but the item and its number come from the bag, and the money
 * is what the item brings.
 * WAITS: for the parts of lines outside the picture.
 * Entry: the bag's place at $4B; the place of the name begun at $7E:9E89. Exit: nothing.
 */
void ShopShowItemToSell(void)
{
    ShopShowBagNumber();
    ShopShowWornToSell();
    ShopStrengthToSell();
    ShopCopyItemName(ShopChosenInBag().a);
    (void)MenuBuiltText(false);
    wr8(menu_chosen_number, 1);
    (void)ShopShowSumToGet();
}

/*
 * @routine C3:BAEC ShopStrengthToBuy
 * WHAT IT DOES: Shows the strength of the chosen one of the goods.
 * HOW: Finds the item and goes on.
 * WAITS: for the part of a line outside the picture.
 * Entry: the choice at $4B. Exit: nothing.
 */
void ShopStrengthToBuy(void)
{
    ShopWriteStrength(LO(ShopChosenGoods().a));
}

/*
 * @routine C3:BAF2 ShopStrengthToSell
 * WHAT IT DOES: Shows the strength of the chosen thing in the bag.
 * HOW: Finds the item and goes on.
 * WAITS: for the part of a line outside the picture.
 * Entry: the bag's place at $4B. Exit: nothing.
 */
void ShopStrengthToSell(void)
{
    ShopWriteStrength(ShopChosenInBag().a);
}

/* The number in plain letters, what it is in those of headings. */
static void write_strength(u16 record, u16 heading)
{
    ShopPlainColour();
    (void)MenuNumberByte(rd8(item_data + 20 + record));
    (void)MenuDigitsThree(0x7BA9);
    ShopHeadingColour();
    write_text(heading);
}

/*
 * @routine C3:BAF8 ShopWriteStrength
 * WHAT IT DOES: Shows how strong a weapon is or how well a piece of armour guards.
 * HOW: Byte $14 of the item's record, three digits. Tools and things that are used up have
 * none. The Japanese version writes no further mark for a weapon.
 * WAITS: for the part of a line outside the picture.
 * Entry: A is the item. Exit: nothing.
 */
void ShopWriteStrength(u8 a)
{
    u16 record;
    u8 kind;

    MenuItemRecordOffset(a);
    record = rd16(MPYL);
    kind = rd8(item_data + record) & KIND_BITS;
    if (kind == KIND_TOOL || kind == KIND_USED_UP) {
        return;
    }
    if (kind == KIND_WEAPON) {
        write_strength(record, VER(0xC357, 0xD2AB));    /* "Bat Pwr" */
#if !JP
        (void)MenuTextHere(0xC36B);
#endif
    } else {
        write_strength(record, VER(0xC361, 0xD2B7));    /* "Defense" */
        (void)MenuTextHere(VER(0xC36B, 0xD2BE));
    }
    ShopPlainColour();
}

/*
 * @routine C3:BC57 ShopCountGoodsInBag
 * WHAT IT DOES: Finds how many of each of the goods are in the bag.
 * HOW: Looks for each through all 256 places and puts the number, or 0, at $7E:9DC9 on. For
 * an empty place among the goods it finds the bag's first empty place and that one's number.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void ShopCountGoodsInBag(void)
{
    u16 n, place;
    u8 item, count;

    wr16(WMADDL, PTR(shop_goods_in_bag));
    for (n = 0; n != GOODS; n++) {
        place = rd16(zero_word);
        item = rd8(menu_list_entries + n);
        count = 0;
        do {
            if (rd8(bag_items + place) == item) {
                count = rd8(bag_counts + place);
                break;
            }
            place++;
        } while (place != BAG_PLACES);
        wr8(WMDATA, count);
    }
}

/*
 * @routine C3:BC84 ShopShowInBag
 * WHAT IT DOES: Shows how many of the chosen one of the goods are in the bag.
 * HOW: Finds the number and goes on.
 * WAITS: no.
 * Entry: the choice at $4B. Exit: nothing.
 */
void ShopShowInBag(void)
{
    (void)ShopGoodsInBag();
    ShopWriteInBag();
}

/*
 * @routine C3:BC87 ShopWriteInBag
 * WHAT IT DOES: Writes the number of an item that is in the bag.
 * HOW: Two digits.
 * WAITS: no.
 * Entry: the number at $64. Exit: nothing.
 */
void ShopWriteInBag(void)
{
    (void)MenuNumberByte(rd8(menu_number_kept));
    (void)MenuDigitsLastTwoOfThree(0x7B3F);
}

/*
 * @routine C3:BC92 ShopGoodsInBag
 * WHAT IT DOES: Takes the number in the bag of the chosen one of the goods.
 * HOW: From the numbers counted at $7E:9DC9; it goes to $64.
 * WAITS: no.
 * Entry: the choice at $4B. Exit: the number at $64.
 */
void ShopGoodsInBag(void)
{
    u16 choice = rd8(menu_hand_number);

    wr8(menu_number_kept, rd8(shop_goods_in_bag + choice));
}

/*
 * @routine C3:BC9D ShopShowBagNumber
 * WHAT IT DOES: Shows how many there are of the chosen thing in the bag.
 * HOW: The number goes to $64 and is written.
 * WAITS: no.
 * Entry: the bag's place at $4B. Exit: nothing.
 */
void ShopShowBagNumber(void)
{
    u16 place = rd8(menu_hand_number);
    u8 count = rd8(bag_counts + place);

    wr8(menu_number_kept, count);
    ShopWriteInBag();
}

/*
 * @routine C3:BCA8 ShopShowWornToBuy
 * WHAT IT DOES: Shows how many of the chosen one of the goods the characters wear.
 * HOW: Finds the item and goes on.
 * WAITS: no.
 * Entry: the choice at $4B. Exit: nothing.
 */
void ShopShowWornToBuy(void)
{
    ShopWriteWorn(LO(ShopChosenGoods().a));
}

/*
 * @routine C3:BF66 ShopShowWornToSell
 * WHAT IT DOES: Shows how many of the chosen thing in the bag the characters wear as well.
 * HOW: Finds the item and goes on.
 * WAITS: no.
 * Entry: the bag's place at $4B. Exit: nothing.
 */
void ShopShowWornToSell(void)
{
    ShopWriteWorn(ShopChosenInBag().a);
}

/*
 * @routine C3:BF69 ShopWriteWorn
 * WHAT IT DOES: Counts how many of an item the characters wear and writes the number.
 * HOW: Goes through sixteen records of 37 bytes. One counts if the roster at $1EDC has him and his
 * number is below 14; each of his six places for gear is compared. The sum is at $65.
 * WAITS: no.
 * Entry: A is the item. Exit: nothing.
 */
void ShopWriteWorn(u8 a)
{
    enum { RECORDS = 16, RECORD_BYTES = 0x25, GEAR_PLACES = 6, CHARACTERS = 14 };
    u16 n, gear, at, roster, bit, record;
    u8 worn, item;

    wr8(menu_scratch_byte_1, a);
    wr8(shop_worn, 0);
    wr16(menu_scratch_address_1, PTR(character_gear));
    wr8(menu_scratch_bank_1, 0);
    n = rd16(zero_word);
    do {
        at = (u16)(n << 1);
        roster = rd16(event_roster_first);
        bit = rd16(character_bits + at);
        if (roster & bit) {
            record = rd16(character_record_addresses + at);
            if (rd8(zero_word + record) < CHARACTERS) {
                gear = rd16(zero_word);
                do {
                    worn = rd8(rd24(menu_scratch_address_1) + gear);
                    item = rd8(menu_scratch_byte_1);
                    if (worn == item) {
                        (void)inc8(shop_worn);
                    }
                    gear++;
                } while (gear != GEAR_PLACES);
            }
        }
        wr16(menu_scratch_address_1, (u16)(rd16(menu_scratch_address_1) + RECORD_BYTES));
        n++;
    } while (n != RECORDS);
    (void)MenuNumberByte(rd8(shop_worn));
    (void)MenuDigitsLastTwoOfThree(0x7C3F);
}

/*
 * @routine C3:BFC2 ShopChosenGoods
 * WHAT IT DOES: Tells which item is under the hand in the list of goods.
 * HOW: The hand's number at $4B is the place in $7E:9D89 on.
 * WAITS: no.
 * Entry: nothing. Exit: A is the item, its high byte 0; X is the choice.
 */
struct r_a16_x16 ShopChosenGoods(void)
{
    u16 choice = rd8(menu_hand_number);
    u8 item = rd8(menu_list_entries + choice);

    return (struct r_a16_x16){ item, choice };
}

/*
 * @routine C3:BFCB ShopChosenInBag
 * WHAT IT DOES: Tells which item is under the hand in the bag's list.
 * HOW: The hand's number at $4B is the place in the bag.
 * WAITS: no.
 * Entry: nothing. Exit: A is the item, Y the place.
 */
struct r_a8_y16 ShopChosenInBag(void)
{
    u16 place = rd8(menu_hand_number);
    u8 item = rd8(bag_items + place);

    return (struct r_a8_y16){ item, place };
}

/*
 * @routine C3:C068 ShopCopyItemName
 * WHAT IT DOES: Copies an item's name behind the place word of the text at $7E:9E89.
 * HOW: The names are thirteen letters each, nine in the Japanese version, and are found with
 * the screen's multiplier; a 0 ends the text.
 * WAITS: for the part of a line outside the picture.
 * Entry: A is the item. Exit: nothing.
 */
void ShopCopyItemName(u8 a)
{
    enum { OUTSIDE_PICTURE = 0x40, NAME_LETTERS = VER(13, 9), AFTER_PLACE = 2 };
    u16 letter, left;

    wr16(WMADDL, PTR(menu_built_text + AFTER_PLACE));
    while (!(rd8(HVBJOY) & OUTSIDE_PICTURE)) {
    }
    wr8(M7A, a);
    wr8(M7A, 0);
    wr8(M7B, NAME_LETTERS);
    wr8(M7B, NAME_LETTERS);
    letter = rd16(MPYL);
    for (left = NAME_LETTERS; left != 0; left--) {
        wr8(WMDATA, rd8(item_names + letter));
        letter++;
    }
    wr8(WMDATA, 0);
}
