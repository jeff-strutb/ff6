/* The list of items as the menu draws it: the whole screen, its rows, names, kinds and counts. */
#include "ff6.h"

enum { TEXT_WHITE = 0x20, TEXT_GREY = 0x28, TEXT_BLUE = 0x2C, WORK_BANK = 0x7E };

/* Items that the menu treats in its own way. */
enum {
    ITEM_NONE = 0xFF,
    ITEM_ALWAYS_GREY = 0xEF,
    ITEM_SAVE_POINT_FIRST = 0xF6,
    ITEM_SAVE_POINT_SECOND = 0xF7,
    ITEM_WAY_OUT = 0xFD
};

/* What $0201 says about the map. */
enum { ON_SAVE_POINT = 0x80, CAN_LEAVE = 0x02 };

/* Columns of the tile map. */
enum { COLUMN_ITEM = 0x0003, COLUMN_COUNT = VER(0x0011, 0x000D) };

enum { TEXT_BLANK = 0xFF, OUTSIDE_PICTURE = 0x40 };

/* The count of the item in one place of the bag, in the row at $E6. */
static void draw_count(u16 place, u16 column)
{
    u8 row;

    MenuItemColour(place);
    (void)MenuNumberByte(rd8(bag_counts + place));
    row = (u8)(rd8(menu_scratch_row) + 1);
    (void)MenuDigitsLastTwoOfThree(MenuMapPlace(row, column));
}

/* Where a name goes: the word before the text at $7E:9E8B. */
static void set_text_place(u8 row, u16 column)
{
    wr16(menu_built_text, MenuMapPlace(row, column));
}

#if !JP
/* Blanks to the work RAM port. */
static void put_blanks(int count)
{
    int i;

    for (i = 0; i < count; i++) {
        wr8(WMDATA, TEXT_BLANK);
    }
}
#endif

/*
 * @routine C3:7DA3 MenuItemScreenDraw
 * WHAT IT DOES: Draws the item screen and sends it to video memory.
 * HOW: Windows on layer 2, the title and the three words on layer 3, the first rows of the list and
 * the description on layer 1.
 * WAITS: for the part of a line outside the picture, in the rows' routines.
 * Entry: first row at $4A. Exit: nothing.
 */
void MenuItemScreenDraw(void)
{
    enum { TITLE = VER(0x8D16, 0x94A0), CHOICES = VER(0x8D10, 0x949A), CHOICE_BYTES = 6 };

    wr8(BG1SC, 0x01);
    (void)MenuWindowHere(VER(0x7E23, 0x85D2));
    (void)MenuWindowHere(VER(0x7E27, 0x85D6));
    (void)MenuWindowHere(VER(0x7E17, 0x85C6));
    (void)MenuWindowHere(VER(0x7E13, 0x85C2));
    (void)MenuWindowHere(VER(0x7E1B, 0x85CA));
    (void)MenuWindowHere(VER(0x7E1F, 0x85CE));
    MenuSendLayer2();
    MenuClearLayer3();
    MenuClearLayer3Second();
    (void)MenuClearLayer3Third();
    MenuClearLayer3Fourth();
    wr8(menu_text_attribute, TEXT_BLUE);
#if JP
    (void)MenuFrameTilesOrText(TITLE, false);  /* the first letter overwrites the carry */
#else
    (void)MenuTextHere(TITLE);
#endif
    wr8(menu_text_attribute, TEXT_WHITE);
#if JP
    (void)MenuTextListTall(CHOICES, CHOICE_BYTES);
#else
    (void)MenuTextList(CHOICES, CHOICE_BYTES);
#endif
    MenuItemDescriptionTiles();
    MenuOwnedLettersSend();
    MenuClearLayer1Second();
    MenuItemRowsAnew();
    (void)MenuItemDescribe();
    MenuSendLayer1();
    MenuSendLayer1Second();
    MenuSendLayer3();
    MenuSendLayer3Third();
}

/*
 * @routine C3:7E0D MenuItemRowsAnew
 * WHAT IT DOES: Clears layer 1's first map screen and draws the rows of the item list.
 * HOW: The two parts one after the other.
 * WAITS: for the part of a line outside the picture.
 * Entry: first row at $4A. Exit: nothing.
 */
void MenuItemRowsAnew(void)
{
    MenuClearLayer1();
    MenuItemRows();
}

/*
 * @routine C3:7F88 MenuItemRows
 * WHAT IT DOES: Draws the ten rows of the item list that the window shows.
 * HOW: $E5 is the place in the bag, $E6 the line of the tile map, two to a row and wrapping
 * after 32. The Japanese version has two items to a row.
 * WAITS: for the part of a line outside the picture, before each multiplication.
 * Entry: first row at $4A, scroll at $49. Exit: nothing.
 */
void MenuItemRows(void)
{
    enum { ROWS = 10, LINES_MASK = 0x1F };
    int row;

    MenuListFirstRow();
    for (row = 0; row < ROWS; row++) {
        MenuItemRow();
        (void)inc8(menu_scratch_entry);
#if JP
        (void)inc8(menu_scratch_entry);
#endif
        wr8(menu_scratch_row, (u8)(rd8(menu_scratch_row) + 2) & LINES_MASK);
    }
}

/*
 * @routine C3:7FA1 MenuItemRow
 * WHAT IT DOES: Draws one row of the item list: name and count, in the US version also the kind
 * of item. The Japanese version draws two items side by side.
 * HOW: The text colour says whether the item can be used here. The name is put together at $7E:9E89,
 * behind the word with its place.
 * WAITS: for the part of a line outside the picture, before the multiplication.
 * Entry: the place in the bag at $E5, the line at $E6. Exit: nothing.
 */
void MenuItemRow(void)
{
    u16 place = rd8(menu_scratch_entry);
    bool c;

    draw_count(place, COLUMN_COUNT);
#if JP
    set_text_place(rd8(menu_scratch_row), COLUMN_ITEM);
    place = rd8(menu_scratch_entry);
    c = MenuItemName(place);
    (void)MenuBuiltText(c);

    place = (u16)(rd8(menu_scratch_entry) + 1);
    draw_count(place, 0x001B);
    set_text_place(rd8(menu_scratch_row), 0x0011);
    place = (u16)(rd8(menu_scratch_entry) + 1);
    c = MenuItemName(place);
    (void)MenuBuiltText(c);
#else
    set_text_place((u8)(rd8(menu_scratch_row) + 1), COLUMN_ITEM);
    place = rd8(menu_scratch_entry);
    c = MenuItemName(place);
    MenuItemKind(MenuBuiltText(c).x);
#endif
}

/*
 * @routine C3:7FD9 MenuBuiltText
 * WHAT IT DOES: Writes the text that was put together at $7E:9E89.
 * HOW: The one tile writer in the US version, the two tile one in the Japanese.
 * WAITS: no.
 * Entry: carry as the caller has it. Exit: as the text's writer; the US one leaves the
 * carry alone, and A's high byte is that of the text's place.
 */
struct r_a16_x16_c MenuBuiltText(bool c)
{
    wr16(menu_scratch_address_1, PTR(menu_built_text));
    wr8(menu_scratch_bank_1, WORK_BANK);
#if JP
    return MenuTextTall(c);
#else
    {
        u16 place = rd16(menu_built_text);     /* the last word the writer takes into all of A */
        u16 written = MenuText();

        return (struct r_a16_x16_c){ place, written, c };
    }
#endif
}

#if !JP
/*
 * @routine C3:7FE6 MenuItemKind
 * WHAT IT DOES: Writes an item's kind behind its name, as "DIRK"; the Japanese version has no
 * room for it.
 * HOW: The first letter of a name is the picture of its kind, from $D8 on; seven letters for
 * each are at D2:6F00. An item without a picture gets seven blanks. The product by seven is made
 * from shifts and sums of eight bits.
 * WAITS: no.
 * Entry: the name's text at $7E:9E89; X is not used. Exit: nothing.
 */
void MenuItemKind(u16 x)
{
    enum { TO_KIND = 0x0024, FIRST_KIND = 0xD8, KIND_LETTERS = 7 };
    u8 picture, at;
    bool c;
    int i;

    (void)x;
    wr16(menu_built_text, (u16)(rd16(menu_built_text) + TO_KIND));
    picture = rd8(menu_built_text + 2);
    if (picture == TEXT_BLANK) {
        wr16(WMADDL, PTR(menu_built_text + 2));
        put_blanks(KIND_LETTERS);
        wr8(WMDATA, 0);
        (void)MenuBuiltText(true);
        return;
    }
    picture = (u8)(picture - FIRST_KIND);
    wr8(menu_scratch_byte_1, picture);
    wr8(menu_scratch_byte_3, (u8)(picture << 2));
    at = (u8)(rd8(menu_scratch_byte_1) << 1);
    c = false;
    at = add8(at, rd8(menu_scratch_byte_3), &c);
    at = add8(at, rd8(menu_scratch_byte_1), &c);
    wr16(WMADDL, PTR(menu_built_text + 2));
    for (i = 0; i < KIND_LETTERS; i++) {
        wr8(WMDATA, rd8(item_kind_names + at + (u32)i));
    }
    wr8(WMDATA, 0);
    (void)MenuBuiltText(c);
}
#endif

/*
 * @routine C3:8045 MenuItemColour
 * WHAT IT DOES: Chooses the text colour for an item in a list.
 * HOW: In menu modes 3 and 7 every item is white, otherwise only what can be used.
 * WAITS: for the part of a line outside the picture.
 * Entry: Y is the place in the bag. Exit: nothing; the colour is at $29.
 */
void MenuItemColour(u16 y)
{
    enum { MODE_SHOP = 3, MODE_COLOSSEUM = 7 };
    u8 mode = rd8(menu_request);

    if (mode == MODE_SHOP || mode == MODE_COLOSSEUM) {
        MenuTextWhite();
    } else {
        MenuItemColourByUse(y);
    }
}

/*
 * @routine C3:8052 MenuItemColourAtHand
 * WHAT IT DOES: Chooses the text colour for the item under the cursor.
 * HOW: Takes its place from $4B and goes on. Nothing calls it.
 * WAITS: for the part of a line outside the picture.
 * Entry: the cursor's number at $4B. Exit: nothing.
 */
void MenuItemColourAtHand(void)
{
    MenuItemColourByUse(rd8(menu_hand_number));
}

/*
 * @routine C3:8056 MenuItemColourByUse
 * WHAT IT DOES: White for an item that can be used from the menu here, grey for any other.
 * HOW: Items $F6, $F7 and $FD depend on where the party is, $EF is always grey, an empty place
 * white. For the rest the item's record at D8:5000 decides: its kind has to be 6 and bit 6 set.
 * WAITS: for the part of a line outside the picture, before the multiplication.
 * Entry: Y is the place in the bag. Exit: nothing; the colour is at $29.
 */
void MenuItemColourByUse(u16 y)
{
    enum { KIND = 0x07, KIND_FOR_USE = 6, USED_IN_MENU = 0x40 };
    u8 item = rd8(bag_items + y);
    u16 record;

    switch (item) {
    case ITEM_ALWAYS_GREY:
        MenuTextGrey();
        return;
    case ITEM_NONE:
        MenuTextWhite();
        return;
    case ITEM_SAVE_POINT_FIRST:
    case ITEM_SAVE_POINT_SECOND:
        MenuItemColourSavePoint();
        return;
    case ITEM_WAY_OUT:
        MenuItemColourWayOut();
        return;
    default:
        break;
    }
    MenuItemRecordOffset(item);
    record = rd16(MPYL);
    if ((rd8(item_data + record) & KIND) != KIND_FOR_USE) {
        MenuTextGrey();
        return;
    }
    if (!(rd8(item_data + record) & USED_IN_MENU)) {
        MenuTextGrey();
        return;
    }
    MenuTextWhite();
}

/*
 * @routine C3:8085 MenuTextWhite
 * WHAT IT DOES: Text from here on is white.
 * HOW: Attribute byte $20 at $29.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuTextWhite(void)
{
    wr8(menu_text_attribute, TEXT_WHITE);
}

/*
 * @routine C3:808A MenuTextGrey
 * WHAT IT DOES: Text from here on is grey.
 * HOW: Attribute byte $28 at $29.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuTextGrey(void)
{
    wr8(menu_text_attribute, TEXT_GREY);
}

/*
 * @routine C3:808F MenuItemColourSavePoint
 * WHAT IT DOES: White for items $F6 and $F7 where the party can rest, grey elsewhere.
 * HOW: Bit 7 of $0201, which the field sets.
 * WAITS: no.
 * Entry: nothing. Exit: nothing; the colour is at $29.
 */
void MenuItemColourSavePoint(void)
{
    if (rd8(menu_operand) & ON_SAVE_POINT) {
        MenuTextWhite();
    } else {
        MenuTextGrey();
    }
}

/*
 * @routine C3:8096 MenuItemColourWayOut
 * WHAT IT DOES: White for item $FD where the party can leave with it, grey elsewhere.
 * HOW: Bit 1 of $0201, which the field takes from the map.
 * WAITS: no.
 * Entry: nothing. Exit: nothing; the colour is at $29.
 */
void MenuItemColourWayOut(void)
{
    if (rd8(menu_operand) & CAN_LEAVE) {
        MenuTextWhite();
    } else {
        MenuTextGrey();
    }
}

/*
 * @routine C3:809F MenuMapPlace
 * WHAT IT DOES: Gives the address of a line and column in layer 1's tile map in work RAM.
 * HOW: 64 bytes to a line, two to a column, from $3849 on. $E7 is used on the way.
 * WAITS: no.
 * Entry: A is the line, X the column. Exit: X is the address.
 */
u16 MenuMapPlace(u8 a, u16 x)
{
    u16 line = W(rd8(zero_word), a);
    u16 place;
    bool c = false;

    wr16(menu_scratch_address_1, (u16)(line << 6));
    place = add16((u16)(x << 1), rd16(menu_scratch_address_1), &c);
    return add16(place, PTR(menu_layer1_map), &c);
}

/*
 * @routine C3:80B9 MenuItemName
 * WHAT IT DOES: Puts the name of the item in one place of the bag together at $7E:9E8B.
 * HOW: By the item's number, or blanks for an empty place.
 * WAITS: for the part of a line outside the picture.
 * Entry: Y is the place in the bag. Exit: carry set if the place is empty.
 */
bool MenuItemName(u16 y)
{
    u8 item;

    wr16(WMADDL, PTR(menu_built_text + 2));
    while (!(rd8(HVBJOY) & OUTSIDE_PICTURE)) {
    }
    item = rd8(bag_items + y);
    if (item == ITEM_NONE) {
        MenuItemNameBlank();
        return true;
    }
    MenuItemNameLetters(item);
    return false;
}

/*
 * @routine C3:80CE MenuItemNameLetters
 * WHAT IT DOES: Writes an item's name with a colon behind it through the work RAM port.
 * HOW: The names have 13 letters each at D2:B300, nine at E6:F700 in the Japanese version. The
 * picture chip multiplies.
 * WAITS: no; the caller has waited for the multiplier to be free.
 * Entry: A is the item, the port stands where the text goes. Exit: nothing.
 */
void MenuItemNameLetters(u8 a)
{
    enum { NAME_LETTERS = VER(13, 9), COLON = VER(0xC1, 0xCF) };
    u16 letter;
    int i;

    wr8(M7A, a);
    wr8(M7A, 0);
    wr8(M7B, NAME_LETTERS);
    wr8(M7B, NAME_LETTERS);
    letter = rd16(MPYL);
    for (i = 0; i < NAME_LETTERS; i++) {
        wr8(WMDATA, rd8(item_names + letter));
        letter++;
    }
    wr8(WMDATA, COLON);
    wr8(WMDATA, 0);
}

/*
 * @routine C3:80F6 MenuItemNameBlank
 * WHAT IT DOES: Writes blanks over the name, colon and count of an item.
 * HOW: Sixteen blanks through the work RAM port, twelve in the Japanese version.
 * WAITS: no.
 * Entry: the port stands where the text goes. Exit: nothing.
 */
void MenuItemNameBlank(void)
{
    enum { BLANKS = VER(16, 12) };
    int i;

    for (i = 0; i < BLANKS; i++) {
        wr8(WMDATA, TEXT_BLANK);
    }
    wr8(WMDATA, 0);
}
