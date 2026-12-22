/* The hand on the group screen: its layouts for the upper part and for one, two or more groups. */
#include "ff6.h"

/*
 * A layout says how many columns and rows of choices there are; a list of places says where the
 * hand is drawn for each. The upper part has eight columns, a group two; both have two rows.
 */
enum { LAYOUT_NO_GROUP = VER(0x74BE, 0x7C52), PLACES_NO_GROUP = VER(0x74C3, 0x7C57) };
enum { LAYOUT_ONE_GROUP = VER(0x74E3, 0x7C77), PLACES_ONE_GROUP = VER(0x74E8, 0x7C7C) };
enum { LAYOUT_TWO_GROUPS = VER(0x74F0, 0x7C84), PLACES_TWO_GROUPS = VER(0x74F5, 0x7C89) };
enum { LAYOUT_THREE_GROUPS = VER(0x7505, 0x7C99), PLACES_THREE_GROUPS = VER(0x750A, 0x7C9E) };

/* The column kept at $5E brought down to the last one there is. */
static void set_column(u8 last)
{
    u8 column = rd8(menu_member_row_kept);

    if (column >= last) {
        column = last;
    }
    wr8(menu_hand_column, column);
}

/* Looks the column kept at $5E up in a table of pairs. One that is not there changes nothing. */
static void translate_column(u32 table, u16 bytes)
{
    u8 column = rd8(menu_member_row_kept);
    u16 at = rd16(zero_word);

    do {
        if (column == rd8(table + at)) {
            wr8(menu_hand_column, rd8(table + at + 1));
            return;
        }
        at = (u16)(at + 2);
    } while (at != bytes);
}

/*
 * @routine C3:73DB MenuGroupsHandDown
 * WHAT IT DOES: Puts the hand on the groups when it comes down from the upper part.
 * HOW: Loads the layout for the number of groups, then the column: no further than the last one
 * for one or two groups, by a table for three.
 * WAITS: for the part of a line outside the picture.
 * Entry: the old column at $4D. Exit: A's high byte as the hand's routine leaves it.
 */
u16 MenuGroupsHandDown(void)
{
    u8 groups;

    wr8(menu_member_row_kept, rd8(menu_hand_column));
    groups = rd8(menu_operand) & 0x7F;
    if (groups == 1) {
        MenuGroupsLayoutOne();
        set_column(1);
        return MenuGroupsPlaceOne();
    }
    if (groups == 2) {
        MenuGroupsLayoutTwo();
        set_column(3);
        return MenuGroupsPlaceTwo();
    }
    MenuGroupsLayoutThree();
    MenuGroupsColumnDown();
    return MenuGroupsPlaceThree();
}

/*
 * @routine C3:7415 MenuGroupsHandMove
 * WHAT IT DOES: Moves the hand inside the part it is in.
 * HOW: $4A is 0 in the upper part; among the groups the number of them picks the places.
 * WAITS: for the part of a line outside the picture.
 * Entry: buttons at $0B. Exit: A's high byte as the hand's routine leaves it.
 */
u16 MenuGroupsHandMove(void)
{
    u8 groups;

    if (rd8(menu_list_first_row) == 0) {
        return MenuGroupsMoveUpper();
    }
    groups = rd8(menu_operand) & 0x7F;
    if (groups == 1) {
        return MenuGroupsMoveOne();
    }
    if (groups == 2) {
        return MenuGroupsMoveTwo();
    }
    return MenuGroupsMoveThree();
}

/*
 * @routine C3:7432 MenuGroupsColumnDown
 * WHAT IT DOES: Finds the column among three groups that lies under a column of the upper part.
 * HOW: Eight pairs at C3:7466.
 * WAITS: no.
 * Entry: the column at $5E. Exit: nothing; the new one is at $4D.
 */
void MenuGroupsColumnDown(void)
{
    enum { TABLE_BYTES = 0x10 };

    translate_column(group_columns_down, TABLE_BYTES);
}

/*
 * @routine C3:744C MenuGroupsColumnUp
 * WHAT IT DOES: Finds the column of the upper part that lies over a column of the groups.
 * HOW: Six pairs at C3:7476.
 * WAITS: no.
 * Entry: the column at $5E. Exit: nothing; the new one is at $4D.
 */
void MenuGroupsColumnUp(void)
{
    enum { TABLE_BYTES = 0x0C };

    translate_column(group_columns_up, TABLE_BYTES);
}

/*
 * @routine C3:7482 MenuGroupsLayoutUpper
 * WHAT IT DOES: Loads the hand's layout for the characters in no group: eight columns, two rows.
 * HOW: Layout in this bank.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuGroupsLayoutUpper(void)
{
    MenuHandLayoutHere(LAYOUT_NO_GROUP);
}

/*
 * @routine C3:7488 MenuGroupsMoveUpper
 * WHAT IT DOES: Moves the hand among the characters in no group.
 * HOW: Moves, then finds the place.
 * WAITS: for the part of a line outside the picture.
 * Entry: buttons at $0B. Exit: as MenuGroupsPlaceUpper.
 */
u16 MenuGroupsMoveUpper(void)
{
    MenuHandMove();
    return MenuGroupsPlaceUpper();
}

/*
 * @routine C3:748B MenuGroupsPlaceUpper
 * WHAT IT DOES: Finds where the hand is drawn among the characters in no group.
 * HOW: The places are counted along the rows.
 * WAITS: for the part of a line outside the picture.
 * Entry: nothing. Exit: A's high byte as the hand's routine leaves it.
 */
u16 MenuGroupsPlaceUpper(void)
{
    return MenuHandPlaceAcrossFirst(PLACES_NO_GROUP).a;
}

/*
 * @routine C3:7491 MenuGroupsLayoutOne
 * WHAT IT DOES: Loads the hand's layout for one group: two columns, two rows.
 * HOW: Layout in this bank.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuGroupsLayoutOne(void)
{
    MenuHandLayoutHere(LAYOUT_ONE_GROUP);
}

/*
 * @routine C3:7497 MenuGroupsMoveOne
 * WHAT IT DOES: Moves the hand in one group.
 * HOW: Moves, then finds the place.
 * WAITS: for the part of a line outside the picture.
 * Entry: buttons at $0B. Exit: as MenuGroupsPlaceOne.
 */
u16 MenuGroupsMoveOne(void)
{
    MenuHandMove();
    return MenuGroupsPlaceOne();
}

/*
 * @routine C3:749A MenuGroupsPlaceOne
 * WHAT IT DOES: Finds where the hand is drawn in one group.
 * HOW: The places are counted down the columns, so that each group has four in a row.
 * WAITS: for the part of a line outside the picture.
 * Entry: nothing. Exit: A's high byte as the hand's routine leaves it.
 */
u16 MenuGroupsPlaceOne(void)
{
    return MenuHandPlaceDownFirst(PLACES_ONE_GROUP);
}

/*
 * @routine C3:74A0 MenuGroupsLayoutTwo
 * WHAT IT DOES: Loads the hand's layout for two groups: four columns, two rows.
 * HOW: Layout in this bank.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuGroupsLayoutTwo(void)
{
    MenuHandLayoutHere(LAYOUT_TWO_GROUPS);
}

/*
 * @routine C3:74A6 MenuGroupsMoveTwo
 * WHAT IT DOES: Moves the hand in two groups.
 * HOW: Moves, then finds the place.
 * WAITS: for the part of a line outside the picture.
 * Entry: buttons at $0B. Exit: as MenuGroupsPlaceTwo.
 */
u16 MenuGroupsMoveTwo(void)
{
    MenuHandMove();
    return MenuGroupsPlaceTwo();
}

/*
 * @routine C3:74A9 MenuGroupsPlaceTwo
 * WHAT IT DOES: Finds where the hand is drawn in two groups.
 * HOW: The places are counted down the columns.
 * WAITS: for the part of a line outside the picture.
 * Entry: nothing. Exit: A's high byte as the hand's routine leaves it.
 */
u16 MenuGroupsPlaceTwo(void)
{
    return MenuHandPlaceDownFirst(PLACES_TWO_GROUPS);
}

/*
 * @routine C3:74AF MenuGroupsLayoutThree
 * WHAT IT DOES: Loads the hand's layout for three groups: six columns, two rows.
 * HOW: Layout in this bank.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuGroupsLayoutThree(void)
{
    MenuHandLayoutHere(LAYOUT_THREE_GROUPS);
}

/*
 * @routine C3:74B5 MenuGroupsMoveThree
 * WHAT IT DOES: Moves the hand in three groups.
 * HOW: Moves, then finds the place.
 * WAITS: for the part of a line outside the picture.
 * Entry: buttons at $0B. Exit: as MenuGroupsPlaceThree.
 */
u16 MenuGroupsMoveThree(void)
{
    MenuHandMove();
    return MenuGroupsPlaceThree();
}

/*
 * @routine C3:74B8 MenuGroupsPlaceThree
 * WHAT IT DOES: Finds where the hand is drawn in three groups.
 * HOW: The places are counted down the columns.
 * WAITS: for the part of a line outside the picture.
 * Entry: nothing. Exit: A's high byte as the hand's routine leaves it.
 */
u16 MenuGroupsPlaceThree(void)
{
    return MenuHandPlaceDownFirst(PLACES_THREE_GROUPS);
}
