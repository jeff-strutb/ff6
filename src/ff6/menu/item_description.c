/* The description of the item under the hand, and the count of different items beside it. */
#include "ff6.h"

enum { NOTHING = 0xFF, TEXT = 0x20 };

/* Where the count of different items stands in the tile map. */
enum { COUNT_CELL = 0x7ABF };

/*
 * @routine C3:82F1 MenuItemDescribe
 * WHAT IT DOES: Gets the description of the item under the hand ready and writes how many different
 * items the bag holds.
 * HOW: The description's letters go to work RAM, from where a task draws them.
 * WAITS: no.
 * Entry: the hand's place in the bag at $4B. Exit: carry as the digits leave it.
 */
bool MenuItemDescribe(void)
{
    u8 place;

    MenuItemDescriptionTables();
    place = rd8(menu_hand_number);
    MenuExplain(rd8(bag_items + place));
    MenuItemKindsCount();
    wr8(menu_text_attribute, TEXT);
    return MenuItemKindsWrite();
}

/*
 * @routine C3:8308 MenuItemDescriptionTables
 * WHAT IT DOES: Points at the descriptions of items and at the place in work RAM they are built in.
 * HOW: The list of offsets at $E7, the texts at $EB, the work RAM port at $7E:9EC9.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuItemDescriptionTables(void)
{
    enum { OFFSETS = VER(0xED7AA0, 0xD86E00), TEXTS = 0xED6400, BUILT_AT = 0x9EC9 };

    wr16(menu_scratch_address_1, PTR(OFFSETS));
    wr16(menu_scratch_address_2, PTR(TEXTS));
    wr8(menu_scratch_bank_1, BANK(OFFSETS));
    wr8(menu_scratch_bank_2, BANK(TEXTS));
    wr16(WMADDL, BUILT_AT);
}

/*
 * @routine C3:8321 MenuItemRecordOffset
 * WHAT IT DOES: Finds an item's record among the item data.
 * HOW: The picture chip multiplies the number by 30, the size of a record; callers read the product
 * from its result register, some of them several times.
 * WAITS: for the part of a line outside the picture.
 * Entry: A is the item. Exit: the offset in MPYL.
 */
void MenuItemRecordOffset(u8 a)
{
    enum { RECORD_BYTES = 0x1E };

    while ((rd8(HVBJOY) & 0x40) == 0) {
    }
    wr8(M7A, a);
    wr8(M7A, 0);
    wr8(M7B, RECORD_BYTES);
    wr8(M7B, RECORD_BYTES);
}

/*
 * @routine C3:8339 MenuRareItemDescribe
 * WHAT IT DOES: Gets the description of the rare item under the hand ready and writes how many rare
 * items the party has.
 * HOW: As for the bag, with the rare items' own tables in bank $CE.
 * WAITS: no.
 * Entry: the hand's place at $4B, the list of rare items at $7E:9D89. Exit: nothing.
 */
void MenuRareItemDescribe(void)
{
    enum { OFFSETS = 0xCEFB60, TEXTS = VER(0xCEFCB0, 0xCEFC90) };

    wr16(menu_scratch_address_1, PTR(OFFSETS));
    wr16(menu_scratch_address_2, PTR(TEXTS));
    wr8(menu_scratch_bank_1, BANK(OFFSETS));
    wr8(menu_scratch_bank_2, BANK(TEXTS));
    MenuExplainListed();
    MenuRareItemsCount();
    wr8(menu_text_attribute, TEXT);
    (void)MenuItemKindsWrite();
}

/*
 * @routine C3:8356 MenuItemKindsCount
 * WHAT IT DOES: Counts the places of the bag that are taken.
 * HOW: Goes through all 256; a full bag would count as 0.
 * WAITS: no.
 * Entry: nothing. Exit: the count at $64.
 */
void MenuItemKindsCount(void)
{
    enum { BAG_PLACES = 0x100 };
    u8 taken = 0;
    u16 place;

    for (place = 0; place != BAG_PLACES; place++) {
        if (rd8(bag_items + place) != NOTHING) {
            taken++;
        }
    }
    wr8(menu_number_kept, taken);
}

/*
 * @routine C3:836B MenuRareItemsCount
 * WHAT IT DOES: Counts the rare items in the list at $7E:9D89.
 * HOW: Up to the first entry with its top bit set.
 * WAITS: no.
 * Entry: nothing. Exit: the count at $64.
 */
void MenuRareItemsCount(void)
{
    u16 count = 0;

    while ((rd8(menu_list_entries + count) & 0x80) == 0) {
        count++;
    }
    wr8(menu_number_kept, LO(count));
}

/*
 * @routine C3:837A MenuItemKindsWrite
 * WHAT IT DOES: Writes the count of different items.
 * HOW: Three digits, blanks for leading zeros.
 * WAITS: no.
 * Entry: the count at $64, the colour at $29. Exit: carry as the digits leave it.
 */
bool MenuItemKindsWrite(void)
{
    (void)MenuNumberByte(rd8(menu_number_kept));
    return MenuDigitsThree(COUNT_CELL);
}

/*
 * @routine C3:8385 MenuItemKindsBlank
 * WHAT IT DOES: Wipes the count of different items off the screen.
 * HOW: Writes a text of blanks over it.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuItemKindsBlank(void)
{
    (void)MenuTextHere(VER(0x8E4A, 0x95BF));
}
