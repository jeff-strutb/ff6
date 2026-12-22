/* The screen that shows what every member of the party wears, all four at once. */
#include "ff6.h"

enum { TEXT = 0x20, NOTHING = 0xFF, GEAR_PLACES = 6 };

/* Bytes of an item's name, its kind's sign included. */
enum { NAME_LETTERS = VER(0x0D, 0x09) };

/*
 * @routine C3:8EED MenuGearOfAllDraw
 * WHAT IT DOES: Draws the screen with the gear of all members.
 * HOW: One window over the whole screen, then the members one by one, then the maps are sent.
 * WAITS: for the part of a line outside the picture; the screen is off.
 * Entry: nothing. Exit: carry as the last member leaves it.
 */
bool MenuGearOfAllDraw(void)
{
    bool c;

    wr8(BG1SC, 0x02);
    (void)MenuClearLayer2();
    c = MenuWindowHere(VER(0x902E, 0x97D7)).c;
    MenuSendLayer2();
    MenuClearLayer1();
    MenuClearLayer1Second();
    c = MenuGearOfFirst(c);
    c = MenuGearOfSecond(c);
    c = MenuGearOfThird(c);
    c = MenuGearOfFourth(c);
    MenuSendLayer1();
    MenuSendLayer1Second();
    MenuClearLayer3();
    MenuSendLayer3();
    return c;
}

/* A member's name and gear. The Japanese version first writes a line of labels. */
static bool draw_member(bool c, u16 labels, u32 record_at, u16 name_cell, u8 place, u8 first_row)
{
#if JP
    wr8(menu_text_attribute, 0x24);
    c = MenuTextListTall(labels, 0x000C);
#else
    (void)labels;
#endif
    wr16(menu_member_record, rd16(record_at));
    wr8(menu_text_attribute, TEXT);
    (void)MenuNameDraw(name_cell, c);
    wr8(menu_chosen_number, place);
    return MenuGearOfMember(first_row);
}

/*
 * @routine C3:8F1C MenuGearOfFirst
 * WHAT IT DOES: Writes the first member's name and what he wears, if there is one.
 * HOW: The top bit of his number at $69 says that the place is empty.
 * WAITS: for the part of a line outside the picture.
 * Entry: carry. Exit: carry set, or as it was if the place is empty.
 */
bool MenuGearOfFirst(bool c)
{
    if ((rd8(menu_party_members) & 0x80) != 0) {
        return c;
    }
    return draw_member(c, 0xA9F8, menu_member_records, VER(0x390D, 0x38CD), 0, 0x04);
}

/*
 * @routine C3:8F36 MenuGearOfSecond
 * WHAT IT DOES: Writes the second member's name and what he wears, if there is one.
 * HOW: As for the first, eight lines lower.
 * WAITS: for the part of a line outside the picture.
 * Entry: carry. Exit: carry set, or as it was if the place is empty.
 */
bool MenuGearOfSecond(bool c)
{
    if ((rd8(menu_party_members + 1) & 0x80) != 0) {
        return c;
    }
    return draw_member(c, 0xAA04, menu_member_records + 2, VER(0x3B0D, 0x3ACD), 1, 0x0C);
}

/*
 * @routine C3:8F52 MenuGearOfThird
 * WHAT IT DOES: Writes the third member's name and what he wears, if there is one.
 * HOW: As for the first, sixteen lines lower.
 * WAITS: for the part of a line outside the picture.
 * Entry: carry. Exit: carry set, or as it was if the place is empty.
 */
bool MenuGearOfThird(bool c)
{
    if ((rd8(menu_party_members + 2) & 0x80) != 0) {
        return c;
    }
    return draw_member(c, 0xAA10, menu_member_records + 4, VER(0x3D0D, 0x3CCD), 2, 0x14);
}

/*
 * @routine C3:8F6E MenuGearOfFourth
 * WHAT IT DOES: Writes the fourth member's name and what he wears, if there is one.
 * HOW: As for the first, 24 lines lower.
 * WAITS: for the part of a line outside the picture.
 * Entry: carry. Exit: carry set, or as it was if the place is empty.
 */
bool MenuGearOfFourth(bool c)
{
    if ((rd8(menu_party_members + 3) & 0x80) != 0) {
        return c;
    }
    return draw_member(c, 0xAA1C, menu_member_records + 6, VER(0x3F0D, 0x3ECD), 3, 0x1C);
}

/*
 * @routine C3:8F8A MenuGearOfMember
 * WHAT IT DOES: Writes the names of the six things a member wears, in two columns.
 * HOW: Columns and lines come from two tables. An empty hand is left blank unless both are empty, when
 * each gets the name of number 255.
 * WAITS: for the part of a line outside the picture.
 * Entry: A is the line of his name; his record at $67, his place in the party at $28. Exit: carry set,
 * from the count of the last one.
 */
bool MenuGearOfMember(u8 a)
{
    enum { HANDS = 2 };
    u16 worn_at, slot;

    wr8(menu_scratch_byte_3, a);
    wr8(menu_scratch_byte_1, 0);
    worn_at = rd16(menu_member_record);
    slot = 0;
    do {
        u8 row;
        bool c;

        wr8(menu_scratch_entry, 0);
        wr8(menu_scratch_byte_5, rd8(menu_worn_columns + slot));
        row = rd8(menu_worn_lines + slot);
        row = (u8)(row + rd8(menu_scratch_byte_3));
        wr16(menu_built_text, MenuMapPlace(row, rd16(menu_scratch_byte_5)));
        if (slot < HANDS) {
            MenuGearHandsEmpty();
        } else {
            wr8(menu_scratch_byte_1, 0);
        }
        c = MenuBuildGearName(rd8(menu_send_second_from + 2 + worn_at), true);
        (void)MenuBuiltText(c);
        worn_at++;
        slot++;
    } while (slot != GEAR_PLACES);
    return true;
}

/*
 * @routine C3:8FE1 MenuBuildGearName
 * WHAT IT DOES: Puts the name of something worn, or blanks, together as text to be written.
 * HOW: Goes behind the place word at $7E:9E89, with a 0 at the end. If $E0 is not 0 even number 255,
 * nothing at all, gets its name from the table.
 * WAITS: for the part of a line outside the picture.
 * Entry: A is the item, $E0 whether both hands are empty; carry. Exit: carry as it was if $E0 is not 0,
 * else set for nothing worn and clear for an item.
 */
bool MenuBuildGearName(u8 a, bool c)
{
    u16 letter, left;

    wr16(WMADDL, PTR(menu_built_text + 2));
    while ((rd8(HVBJOY) & 0x40) == 0) {
    }
    if (rd8(menu_scratch_byte_1) == 0) {
        c = a == NOTHING;
        if (c) {
            for (left = NAME_LETTERS; left != 0; left--) {
                wr8(WMDATA, 0xFF);
            }
            wr8(WMDATA, 0);
            return c;
        }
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
    return c;
}
