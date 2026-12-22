/* Taking an item from the bag: some are used, the others show what they are and who can use them. */
#include "ff6.h"

/* Steps of the menu loop. */
enum {
    STEP_FADE_OUT = 0x00, STEP_ITEMS = 0x08, STEP_DETAILS = 0x5E, STEP_USERS = 0x64,
    STEP_SLIDE = 0x65, STEP_USE_ON_MEMBER = 0x6F, STEP_LEAVE = 0xFF
};

enum { MEGALIXIR = 0xEF, SLEEPING_BAG = 0xF6, TENT = 0xF7, WARP_STONE = 0xFD, NOTHING = 0xFF };

/* What $0205 tells the field when the menu closes. */
enum { ANSWER_TENT = 2, ANSWER_WARP = 3 };

/* Low three bits of a record's first byte: what the item is. Bit 6: it can be used from the menu. */
enum { KIND_BITS = 0x07, KIND_TOOL = 0, KIND_WEAPON = 1, KIND_USED_UP = 6, USED_IN_MENU = 0x40 };

enum { TEXT = 0x20, LABEL = 0x2C };

enum { BUTTON_A = 0x80, BUTTON_B = 0x80, PAD_LEFT = 0x02, PAD_RIGHT = 0x01 };

/* Where the item's name stands over its details. */
enum { NAME_CELL = VER(0x7D8D, 0x7D4F) };

/* Texts by a list of their addresses; in the Japanese version those with voicing marks. */
static void print_marked(u16 list, u16 bytes)
{
#if JP
    (void)MenuTextListTall(list, bytes);
#else
    (void)MenuTextList(list, bytes);
#endif
}

static void go_to_step(u8 now)
{
    wr8(menu_step, now);
}

static void fade_to_step(u8 next)
{
    wr8(menu_step_next, next);
    wr8(menu_step, STEP_FADE_OUT);
}

/* The item is used by the field once the menu is gone: a tent, or a way out of a cave. */
static void use_and_leave(u8 answer)
{
    wr8(menu_answer, answer);
    MenuBagTake(rd8(menu_scratch_row));
    fade_to_step(STEP_LEAVE);
}

/* On to the choice of a member to use the item on; the place in the list is kept. */
static void choose_member(void)
{
    wr16(menu_list_place_kept, rd16(menu_hand_list_column));
    wr8(menu_list_first_row_kept, rd8(menu_list_first_row));
    fade_to_step(STEP_USE_ON_MEMBER);
}

/* Something that is used up. */
static void use_item(u16 record)
{
    u8 item;

    if ((rd8(item_data + record) & USED_IN_MENU) == 0) {
        go_to_step(STEP_ITEMS);
        return;
    }
    item = rd8(bag_items + rd8(menu_chosen_number));
    switch (item) {
    case TENT:
        wr8(menu_scratch_row, item);
        if ((rd8(menu_operand) & 0x80) == 0) {
            go_to_step(STEP_ITEMS);
            return;
        }
        use_and_leave(ANSWER_TENT);
        return;
    case SLEEPING_BAG:
        wr8(menu_scratch_row, item);
        if ((rd8(menu_operand) & 0x80) == 0) {
            go_to_step(STEP_ITEMS);
            return;
        }
        choose_member();
        return;
    case WARP_STONE:
        wr8(menu_scratch_row, item);
        if ((rd8(menu_operand) & 0x02) == 0) {
            go_to_step(STEP_ITEMS);
            return;
        }
        use_and_leave(ANSWER_WARP);
        return;
    default:
        choose_member();
        return;
    }
}

/* Lists at $7E:9D89 the characters who can use the item, $FF at the end. */
static void list_users(u16 record)
{
    enum { CHARACTERS = 14 };
    u16 users, at;

    wr8(menu_scratch_byte_1, 0);
    users = rd16(item_data + 1 + record);
    at = rd16(zero_word);
    do {
        if ((users & 1) != 0) {
            wr8(WMDATA, rd8(menu_scratch_byte_1));
        }
        users >>= 1;
        (void)inc8(menu_scratch_byte_1);
        at++;
    } while (at != CHARACTERS);
    wr8(WMDATA, 0xFF);
}

/*
 * @routine C3:8497 MenuItemChosen
 * WHAT IT DOES: Acts on the item picked twice in the bag. Things that are used up are used: a tent and a
 * warp stone close the menu and leave the rest to the field, others ask for a member. Weapons,
 * armour and relics show their details and who can use them.
 * HOW: The item's record tells the kind. Bit 7 of $0201 allows sleeping here, bit 1 a way out. The
 * Megalixir, tools without details and what cannot be used in the menu lead back to the list.
 * WAITS: for the part of a line outside the picture.
 * Entry: the hand's place in the bag at $4B. Exit: the next step at $26 and $27.
 */
void MenuItemChosen(void)
{
    u8 place = rd8(menu_hand_number);
    u8 item, kind;
    u16 record;

    wr8(menu_chosen_number, place);
    item = rd8(bag_items + place);
    if (item == NOTHING || item == MEGALIXIR) {
        go_to_step(STEP_ITEMS);
        return;
    }
    MenuItemRecordOffset(item);
    record = rd16(MPYL);
    kind = rd8(item_data + record) & KIND_BITS;
    if (kind == KIND_USED_UP) {
        use_item(record);
        return;
    }

    wr16(WMADDL, PTR(menu_list_entries));
    if (kind == KIND_TOOL) {
        go_to_step(STEP_ITEMS);
        return;
    }
    list_users(record);
    wr16(menu_sideways_list_part, 0x00E0);
    wr16(menu_built_text, NAME_CELL);
    clear8(menu_mode_flags, 0x04);
    MenuItemDetailsMarks();
    MenuItemDetailsTaskStart();
    (void)MenuItemName(rd8(menu_hand_number));
    MenuItemNameThenUsers();
    wr8(menu_text_attribute, LABEL);
    (void)MenuBuiltText(true);
    wr8(menu_text_attribute, TEXT);
    MenuItemUsersDraw();
    MenuItemDetailsDraw();
    MenuAskLayer3Both();
    MenuAskAlsoReset();
    go_to_step(STEP_USERS);
}

/*
 * @routine C3:858C MenuItemDetailsMarks
 * WHAT IT DOES: Takes the list's arrows off the screen for the item's details.
 * HOW: Bits 6 and 7 of $46, the two arrows, go off; bit 4 of $45 goes on.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuItemDetailsMarks(void)
{
    clear8(menu_hands_shown, 0xC0);
    set8(menu_mode_flags, 0x10);
}

/*
 * @routine C3:8595 MenuItemDetailsTaskStart
 * WHAT IT DOES: Starts the task that belongs to the window with the item's details.
 * HOW: A task in group 1, its sprite 128 lines down; $99 is 1 while it is wanted.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuItemDetailsTaskStart(void)
{
    u16 task;

    wr8(menu_screen_value_1, 1);
    task = MenuTaskStart(1, at_MenuPageMarkTask).x;
    wr8(menu_task_down + task, 0x80);
    wr8(menu_task_down + 1 + task, 0);
}

/*
 * @routine C3:85AD MenuItemNameThenUsers
 * WHAT IT DOES: Adds the words "can be used by" to the item's name.
 * HOW: The name stands at $7E:9E8B with its kind's sign first; the words go in at the first blank, or
 * behind the longest name, and bring their own 0 for the end.
 * WAITS: no.
 * Entry: the name at $7E:9E8B. Exit: nothing.
 */
void MenuItemNameThenUsers(void)
{
    enum { NAME_LETTERS = VER(0x000D, 0x0009), WORDS_BYTES = VER(0x0011, 0x000F), BLANK = 0xFF };
    u16 at = 1;
    u16 letter;

    while (rd8(menu_built_text + 2 + at) != BLANK) {
        at++;
        if (at == NAME_LETTERS) {
            break;
        }
    }
    letter = rd16(zero_word);
    do {
        wr8(menu_built_text + 2 + at, rd8(menu_text_can_be_used_by + letter));
        at++;
        letter++;
    } while (letter != WORDS_BYTES);
}

/* Finds a character among the 16 records and, if the party has him, lists his record's number. */
static void list_if_here(u16 listed)
{
    enum { RECORDS = 16, RECORD_BYTES = 0x25 };
    u16 record = rd16(zero_word);

    wr16(menu_scratch_address_1, record);
    do {
        wr16(menu_scratch_word_2, listed);
        u8 character = rd8(menu_scratch_entry);

        if (character == rd8(character_number + record)) {
            u16 entry = (u16)(rd16(menu_scratch_address_1) << 1);
            u16 here = rd16(event_roster_first);

            if ((here & rd16(character_bits + entry)) != 0) {
                wr8(WMDATA, rd8(menu_scratch_address_1));
            }
            return;
        }
        record = (u16)(record + RECORD_BYTES);
        (void)inc8(menu_scratch_address_1);
    } while (rd8(menu_scratch_address_1) != RECORDS);
}

/*
 * @routine C3:85D5 MenuItemUsersDraw
 * WHAT IT DOES: Writes the names of the characters who can use the item, those who are there.
 * HOW: Each number in the list at $7E:9D89 is looked for among the character records; the numbers of
 * the records found, if their bit at $1EDC says the character is there, go to $7E:9E09. Then each
 * name goes to its place on the screen. The Japanese version clears A only before the
 * first name, so A's high byte goes on from one name to the next.
 * WAITS: no.
 * Entry: the characters at $7E:9D89, $FF at the end. Exit: nothing.
 */
void MenuItemUsersDraw(void)
{
    enum { MOST_LISTED = 16, MOST_NAMES = 14 };
    u16 listed, name, a;

    wr16(WMADDL, PTR(menu_second_list));
    listed = rd16(zero_word);
    do {
        u8 character = rd8(menu_list_entries + listed);

        if ((character & 0x80) != 0) {
            break;
        }
        wr8(menu_scratch_entry, character);
        list_if_here(listed);
        listed = (u16)(rd16(menu_scratch_word_2) + 1);
    } while (listed != MOST_LISTED);
    wr8(WMDATA, 0xFF);

#if JP
    name = 0;
#else
    name = rd16(zero_word);
#endif
    a = 0;
    do {
#if !JP
        a = 0;
#endif
        a = W(HI(a), rd8(menu_second_list + name));
        if ((a & 0x80) != 0) {
            return;
        }
        wr16(menu_member_record, rd16(character_record_addresses + (u16)(a << 1)));
        a = MenuNameDraw(rd16(menu_item_user_cells + (u16)(name << 1)), false).a;
        name++;
    } while (name != MOST_NAMES);
}

/* What the item adds to one of the four figures; `twice` is the nibble of the record times two. */
static void draw_added(u16 cell, u8 twice)
{
    wr16(menu_built_text, cell);
    MenuItemAddedWrite(twice);
}

/* One more ability of a weapon, if its bit is set. */
static void draw_ability(u8 bit, u16 text)
{
    u16 record = rd16(MPYL);

    if ((rd8(item_data + 19 + record) & bit) != 0) {
        wr16(menu_scratch_address_1, text);
        MenuItemAbilityWrite();
    }
}

/*
 * @routine C3:8671 MenuItemDetailsDraw
 * WHAT IT DOES: Draws the window with all the item does: what it adds to vigor, speed, stamina and magic
 * power, its power or its two defences, the two evasions, the elements, for a weapon its special
 * abilities and for the rest the spell it teaches.
 * HOW: The item's record is read again and again through the multiplier's result, which stays until
 * the next product. What is added is a nibble for each figure: 0 to 7 up, 8 to 15 down.
 * WAITS: for the part of a line outside the picture.
 * Entry: the item's place in the bag at $4B. Exit: nothing.
 */
void MenuItemDetailsDraw(void)
{
    u16 record;
    u8 added;
    bool c;

    MenuClearLayer3Second();
    wr8(menu_text_attribute, LABEL);
    (void)MenuTextList(VER(0x8D45, 0x94CC), 0x001C);
    wr8(menu_text_attribute, LABEL);
    print_marked(VER(0x8D61, 0x94E8), 0x0008);
    wr8(menu_text_attribute, TEXT);
    MenuItemRecordOffset(rd8(bag_items + rd8(menu_hand_number)));

    record = rd16(MPYL);
    wr8(menu_built_text + 4, 0);
    wr8(menu_built_text + 5, 0);
    wr16(menu_built_text, 0x8445);
    added = rd8(item_data + 16 + record);
    MenuItemAddedWrite((u8)((added & 0x0F) << 1));
    draw_added(0x84C5, (added & 0xF0) >> 3);
    wr16(menu_built_text, 0x8545);
    record = rd16(MPYL);
    added = rd8(item_data + 17 + record);
    MenuItemAddedWrite((u8)((added & 0x0F) << 1));
    draw_added(0x85C5, (added & 0xF0) >> 3);

    record = rd16(MPYL);
    if ((rd8(item_data + record) & KIND_BITS) != KIND_WEAPON) {
        (void)MenuNumberByte(rd8(item_data + 20 + record));
        (void)MenuDigitsThree(0x86C3);
        record = rd16(MPYL);
        (void)MenuNumberByte(rd8(item_data + 21 + record));
        (void)MenuDigitsThree(0x87C3);
        c = MenuItemEvasions();
        c = MenuItemElements(c);
        MenuItemElementsOther(c);
        wr8(menu_text_attribute, LABEL);
        print_marked(VER(0x8D69, 0x94F0), 0x0008);
        MenuItemSpellTaught();
        return;
    }

    MenuItemWeaponPower(record);
    c = MenuItemEvasions();
    wr8(menu_text_attribute, LABEL);
#if JP
    c = MenuFrameTilesOrText(0x958A, c).c;
#else
    (void)MenuTextHere(0x8E1D);
#endif
    (void)MenuItemElements(c);
    wr8(menu_text_attribute, TEXT);
    draw_ability(0x80, VER(0x8E30, 0x959D));
    draw_ability(0x40, VER(0x8E38, 0x95A9));
    draw_ability(0x02, VER(0x8E26, 0x9591));
}

/*
 * @routine C3:8795 MenuItemAbilityWrite
 * WHAT IT DOES: Writes the text whose address in this bank is at $E7.
 * HOW: Sets the pointer's bank.
 * WAITS: no.
 * Entry: the address at $E7. Exit: nothing.
 */
void MenuItemAbilityWrite(void)
{
    wr8(menu_scratch_bank_1, 0xC3);
    (void)MenuText();
}

/*
 * @routine C3:879C MenuItemWeaponPower
 * WHAT IT DOES: Writes a weapon's battle power, or question marks for four weapons whose power is not a
 * plain number.
 * HOW: Those four are the Atma Weapon, the Soul Sabre, the Dice and the Fixed Dice, by number.
 * WAITS: no.
 * Entry: X is the offset of the item's record; its place in the bag at $4B. Exit: nothing.
 */
void MenuItemWeaponPower(u16 x)
{
    enum { SOUL_SABRE = 0x16, ATMA_WEAPON = 0x1C, DICE = 0x51, FIXED_DICE = 0x52 };
    u16 record = x;

    switch (rd8(bag_items + rd8(menu_hand_number))) {
    case ATMA_WEAPON:
    case SOUL_SABRE:
    case DICE:
    case FIXED_DICE:
        (void)MenuTextHere(VER(0x8D71, 0x94F8));
        return;
    default:
        (void)MenuNumberByte(rd8(item_data + 20 + record));
        (void)MenuDigitsThree(0x8643);
        return;
    }
}

/*
 * @routine C3:87C7 MenuItemSpellTaught
 * WHAT IT DOES: Writes the spell that the item teaches and how fast, if it teaches one.
 * HOW: Rate and spell from the record go to $E0 and $E1, for the routine that also serves the espers.
 * WAITS: as that routine does.
 * Entry: the item's record in MPYL. Exit: nothing.
 */
void MenuItemSpellTaught(void)
{
    u16 record;
    u8 rate;

    wr8(menu_text_attribute, TEXT);
    record = rd16(MPYL);
    rate = rd8(item_data + 3 + record);
    if (rate == 0) {
        return;
    }
    wr8(menu_scratch_byte_1, rate);
    wr8(menu_scratch_byte_2, rd8(item_data + 4 + record));
    wr16(menu_built_text, VER(0x832F, 0x82EF));
    MenuEsperSpellText();
}

/*
 * @routine C3:87EB MenuItemEvasions
 * WHAT IT DOES: Writes what the item adds to evasion and to magic block.
 * HOW: Two nibbles of the record, the low one for evasion; each picks one of eleven texts of four bytes.
 * WAITS: no.
 * Entry: the item's record in MPYL. Exit: carry clear, from the last shift.
 */
bool MenuItemEvasions(void)
{
    u16 record;
    u8 added;

    wr16(menu_built_text, 0x8743);
    record = rd16(MPYL);
    added = rd8(item_data + 26 + record);
    MenuItemEvasionWrite((u8)((added & 0x0F) << 2));
    wr16(menu_built_text, 0x8843);
    (void)rd16(MPYL);
    MenuItemEvasionWrite((added & 0xF0) >> 2);
    return false;
}

/*
 * @routine C3:881A MenuItemEvasionWrite
 * WHAT IT DOES: Writes one change in evasion: a sign and two digits, or 0.
 * HOW: Three letters from the table at C3:8854 go behind the place word at $7E:9E89.
 * WAITS: no.
 * Entry: A is the offset in the table; the place in the tile map at $7E:9E89. Exit: nothing.
 */
void MenuItemEvasionWrite(u16 a)
{
    u16 entry = a;

    wr8(menu_built_text + 2, rd8(menu_evasion_texts + entry));
    wr8(menu_built_text + 3, rd8(menu_evasion_texts + 1 + entry));
    wr8(menu_built_text + 4, rd8(menu_evasion_texts + 2 + entry));
    MenuBuiltTextWrite();
}

/*
 * @routine C3:8836 MenuItemAddedWrite
 * WHAT IT DOES: Writes one change of a figure: a sign and a digit, or 0.
 * HOW: Two letters from the table at C3:8880 go behind the place word at $7E:9E89.
 * WAITS: no.
 * Entry: A is the offset in the table; the place in the tile map at $7E:9E89. Exit: nothing.
 */
void MenuItemAddedWrite(u16 a)
{
    u16 entry = a;

    wr8(menu_built_text + 2, rd8(menu_added_texts + entry));
    wr8(menu_built_text + 3, rd8(menu_added_texts + 1 + entry));
    MenuBuiltTextWrite();
}

/*
 * @routine C3:8847 MenuBuiltTextWrite
 * WHAT IT DOES: Writes the text put together at $7E:9E89.
 * HOW: Points the text writer at it.
 * WAITS: no.
 * Entry: the text, its place in the tile map first. Exit: nothing.
 */
void MenuBuiltTextWrite(void)
{
    wr16(menu_scratch_address_1, PTR(menu_built_text));
    wr8(menu_scratch_bank_1, 0x7E);
    (void)MenuText();
}

/*
 * @routine C3:88A0 MenuItemElements
 * WHAT IT DOES: Draws a weapon's elements, or those that armour halves, as small pictures.
 * HOW: Byte 15 of the record holds a bit for each element.
 * WAITS: no.
 * Entry: the item's record in MPYL; carry. Exit: carry as the drawing leaves it.
 */
bool MenuItemElements(bool c)
{
    u16 record = rd16(MPYL);

    c = MenuElementsList(rd8(item_data + 15 + record), c);
    return MenuElementsUpperLeft(c);
}

/*
 * @routine C3:88AE MenuElementsList
 * WHAT IT DOES: Turns a byte of elements into a list of their numbers.
 * HOW: The highest bit is number 0. The list goes to $7E:AA8D, $FF at its end.
 * WAITS: no.
 * Entry: A holds the bits; the carry only takes up the room of the first one shifted out. Exit: carry
 * is the lowest bit.
 */
bool MenuElementsList(u8 a, bool c)
{
    u8 elements = a;
    u8 bit;

    (void)c;
    wr16(WMADDL, PTR(menu_work_list));
    wr8(menu_scratch_byte_1, 0);
    for (bit = 0x80; bit != 0; bit >>= 1) {
        if ((elements & bit) != 0) {
            wr8(WMDATA, rd8(menu_scratch_byte_1));
        }
        (void)inc8(menu_scratch_byte_1);
    }
    wr8(WMDATA, 0xFF);
    return (elements & 1) != 0;
}

/* Where a row of element pictures begins, as a 24-bit pointer at $EB. */
static void elements_at(u16 cell)
{
    wr16(menu_scratch_address_2, cell);
    wr8(menu_scratch_bank_2, 0x7E);
}

/*
 * @routine C3:88CE MenuElementsUpperLeft
 * WHAT IT DOES: Draws the listed elements at the upper left: a weapon's own, or those halved.
 * HOW: Sets the place and goes on.
 * WAITS: no.
 * Entry: the list at $7E:AA8D; carry. Exit: carry as the drawing leaves it.
 */
bool MenuElementsUpperLeft(bool c)
{
    elements_at(0x7BCD);
    return MenuElementsDraw(c);
}

/*
 * @routine C3:88DA MenuElementsUpperRight
 * WHAT IT DOES: Draws the listed elements at the upper right: those absorbed.
 * HOW: Sets the place and goes on.
 * WAITS: no.
 * Entry: the list at $7E:AA8D; carry. Exit: carry as the drawing leaves it.
 */
bool MenuElementsUpperRight(bool c)
{
    elements_at(0x7BE9);
    return MenuElementsDraw(c);
}

/*
 * @routine C3:88E6 MenuElementsLowerLeft
 * WHAT IT DOES: Draws the listed elements at the lower left: those without effect.
 * HOW: Sets the place and goes on.
 * WAITS: no.
 * Entry: the list at $7E:AA8D; carry. Exit: carry as the drawing leaves it.
 */
bool MenuElementsLowerLeft(bool c)
{
    elements_at(0x7CCD);
    return MenuElementsDraw(c);
}

/*
 * @routine C3:88F2 MenuElementsLowerRight
 * WHAT IT DOES: Draws the listed elements at the lower right: those one is weak against.
 * HOW: Sets the place and goes on. The original jumps to the very next instruction.
 * WAITS: no.
 * Entry: the list at $7E:AA8D. Exit: nothing.
 */
void MenuElementsLowerRight(void)
{
    elements_at(0x7CE9);
    (void)MenuElementsDraw(false);
}

/*
 * @routine C3:88FE MenuElementsDraw
 * WHAT IT DOES: Draws the listed elements side by side.
 * HOW: Each is two by two tiles with consecutive numbers, the first from a table. Six fit in a row; a
 * seventh or eighth would be left out.
 * WAITS: no.
 * Entry: the list at $7E:AA8D, the place at $EB; carry. Exit: carry set after six, clear after fewer,
 * as it was if there are none.
 */
bool MenuElementsDraw(bool c)
{
    enum { MOST = 6 };
    u16 shown = 0;

    do {
        u8 element = rd8(menu_work_list + shown);

        if ((element & 0x80) != 0) {
            return c;
        }
        wr16(menu_scratch_byte_1, rd16(menu_element_tiles + (u16)(element << 1)));
        MenuElementPicture();
        wr16(menu_scratch_address_2, (u16)(rd16(menu_scratch_address_2) + 4));
        shown++;
        c = shown >= MOST;
    } while (shown != MOST);
    return c;
}

/* Puts the tile at $E0 into the tile map, that many bytes behind the place at $EB. */
static void put_tile(u16 offset)
{
    u16 tile = rd16(menu_scratch_byte_1);

    wr16(rd24(menu_scratch_address_2) + offset, tile);
}

/*
 * @routine C3:8937 MenuElementPicture
 * WHAT IT DOES: Draws one element's picture of two by two tiles.
 * HOW: The tiles are numbered down the left side, then down the right.
 * WAITS: no.
 * Entry: the first tile at $E0, the place at $EB; A is 16 bits wide. Exit: the last tile at $E0.
 */
void MenuElementPicture(void)
{
    put_tile(0x0000);
    (void)inc16(menu_scratch_byte_1);
    put_tile(0x0040);
    (void)inc16(menu_scratch_byte_1);
    put_tile(0x0002);
    (void)inc16(menu_scratch_byte_1);
    put_tile(0x0042);
}

/*
 * @routine C3:8959 MenuItemElementsOther
 * WHAT IT DOES: Draws the elements that armour absorbs, those that do nothing to its wearer and those it
 * makes him weak against.
 * HOW: Bytes 22, 23 and 24 of the record, each in a corner of its own.
 * WAITS: no.
 * Entry: the item's record in MPYL; carry. Exit: nothing.
 */
void MenuItemElementsOther(bool c)
{
    u16 record = rd16(MPYL);

    c = MenuElementsList(rd8(item_data + 22 + record), c);
    c = MenuElementsUpperRight(c);
    record = rd16(MPYL);
    c = MenuElementsList(rd8(item_data + 23 + record), c);
    c = MenuElementsLowerLeft(c);
    record = rd16(MPYL);
    (void)MenuElementsList(rd8(item_data + 24 + record), c);
    MenuElementsLowerRight();
}

/*
 * @routine C3:8983 MenuStepItemUsers
 * WHAT IT DOES: Step $64: the names of those who can use the item are on the screen. A or left slides
 * the details in, B goes back to the bag.
 * HOW: The way back wipes the picture's tile map from $7E:7B49 and has it sent before the list's marks
 * come on again.
 * WAITS: for a vertical blank when B is pressed.
 * Entry: buttons at $08 and $09. Exit: the next step at $26.
 */
void MenuStepItemUsers(void)
{
    enum { SLIDE_FRAMES = 0x0A, SLIDE_SPEED = 0xFFF4, NAMES_MAP = 0x7B49, NAMES_WORDS = 0x0280 };
    u16 left;

    if ((rd8(menu_buttons_new) & BUTTON_A) != 0 || (rd8(menu_buttons_new + 1) & PAD_LEFT) != 0) {
        MenuSoundChosen();
        wr8(menu_screen_value_1, 0xFF);
        wr8(menu_wait_frames, SLIDE_FRAMES);
        wr16(menu_slide_speed, SLIDE_SPEED);
        wr8(menu_step_next, STEP_DETAILS);
        go_to_step(STEP_SLIDE);
        return;
    }
    if ((rd8(menu_buttons_new + 1) & BUTTON_B) == 0) {
        return;
    }
    MenuSoundHandAlways();
    wr8(menu_screen_value_1, 0xFF);
    wr16(WMADDL, NAMES_MAP);
    for (left = NAMES_WORDS; left != 0; left--) {
        wr8(WMDATA, 0);
        wr8(WMDATA, 0);
    }
    set8(menu_mode_flags, 0x04);
    MenuItemListMarksBack();
    MenuAskLayer3();
    MenuWaitVblank();
    wr8(menu_sideways_list_part, 0);
    go_to_step(STEP_ITEMS);
}

/*
 * @routine C3:89DE MenuItemListMarksBack
 * WHAT IT DOES: Puts the arrow beside the bag's list back.
 * HOW: Starts its task and takes bit 4 of $45 off again.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuItemListMarksBack(void)
{
    (void)MenuListArrowStart();
    clear8(menu_mode_flags, 0x10);
}

/*
 * @routine C3:89E6 MenuStepItemDetails
 * WHAT IT DOES: Step $5E: the item's details are on the screen. B or right slides back to the names of
 * those who can use it.
 * HOW: Ten frames of sliding the other way, and the task of the first window is started again.
 * WAITS: no.
 * Entry: buttons at $09. Exit: the next step at $26 and $27.
 */
void MenuStepItemDetails(void)
{
    if ((rd8(menu_buttons_new + 1) & BUTTON_B) == 0 && (rd8(menu_buttons_new + 1) & PAD_RIGHT) == 0) {
        return;
    }
    MenuSoundHandAlways();
    wr8(menu_wait_frames, 0x0A);
    wr16(menu_slide_speed, 0x000C);
    clear8(menu_hands_shown, 0x05);
    wr8(menu_step_next, STEP_USERS);
    go_to_step(STEP_SLIDE);
    MenuItemDetailsTaskStart();
}
