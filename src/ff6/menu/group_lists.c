/* The lists behind the group screen: who is in no group, who is in which, and who may not be moved. */
#include "ff6.h"

/*
 * $7E:9D89 holds sixteen places for characters in no group, then four for each group. Behind
 * that, from $7E:9DB9 on, lies one list of sixteen bytes for each group as it is gathered: $FF
 * ends it, and eight bytes further on its four members stand again, each in his own place.
 * $7E:9E51 has the group that goes with each place of the first list.
 */
enum { CHARACTERS = 0x10, GROUP_MEMBERS = 4, LIST_BYTES = 0x10, NOBODY = 0xFF };

/* A character's flags at $1850. */
enum { CAN_BE_HAD = 0x40, IN_GROUP = 0x07, PLACE_IN_GROUP = 0x18 };

/* Fills bytes with the mark for nobody. */
static void empty_places(u32 places, u16 count)
{
    u16 at = rd16(zero_word);

    do {
        wr8(places + at, NOBODY);
        at++;
    } while (at != count);
}

/* A group's four members to the work RAM port. */
static void append_group(u32 members)
{
    u16 at = rd16(zero_word);

    do {
        wr8(WMDATA, rd8(members + at));
        at++;
    } while (at != GROUP_MEMBERS);
}

/*
 * @routine C3:7613 MenuGroupsRebuild
 * WHAT IT DOES: After an exchange: makes the lists of the groups and all figures anew.
 * HOW: The places of those in no group are left as they are, so that nobody moves up.
 * WAITS: for the part of a line outside the picture.
 * Entry: the characters' flags at $1850. Exit: nothing.
 */
void MenuGroupsRebuild(void)
{
    empty_places(group_members, 0x90);
    MenuGroupsGather();
    MenuFiguresGroups();
    MenuFiguresUpper();
}

/*
 * @routine C3:762A MenuGroupsBuild
 * WHAT IT DOES: Makes the lists for the group screen from the characters' flags, and the figures.
 * HOW: With bit 7 of $0201 set, everyone is first taken out of his group and place. Then those
 * who can be had and are in no group fill the first list.
 * WAITS: for the part of a line outside the picture.
 * Entry: the characters' flags at $1850. Exit: nothing.
 */
void MenuGroupsBuild(void)
{
    enum { ALL_OUT = 0x80, KEPT = 0xF8 };
    u16 who;

    empty_places(menu_list_entries, 0xA0);
    wr16(WMADDL, PTR(menu_list_entries));
    if (rd8(menu_operand) & ALL_OUT) {
        who = rd16(zero_word);
        do {
            wr8(character_flags + who, rd8(character_flags + who) & KEPT);
            who++;
        } while (who != CHARACTERS);
    }
    who = rd16(zero_word);
    do {
        if ((rd8(character_flags + who) & CAN_BE_HAD) && (rd8(character_flags + who) & IN_GROUP) == 0) {
            wr8(WMDATA, LO(who));
        }
        who++;
    } while (who != CHARACTERS);
    wr8(WMDATA, NOBODY);
    MenuGroupsBuildRest();
}

/*
 * @routine C3:7677 MenuGroupsBuildRest
 * WHAT IT DOES: Makes the groups' lists, all figures, and the list of who may not be moved.
 * HOW: The parts one after the other.
 * WAITS: for the part of a line outside the picture.
 * Entry: the list of those in no group. Exit: nothing.
 */
void MenuGroupsBuildRest(void)
{
    MenuGroupsGather();
    MenuFiguresGroups();
    MenuFiguresUpper();
    MenuGroupsLocked();
}

/*
 * @routine C3:76EA MenuGroupsGather
 * WHAT IT DOES: Gathers who is in each group and builds the groups' part of the lists.
 * HOW: For each group, counted at $E0 with those left at $E6, its characters go to a list of
 * sixteen bytes whose place is at $E7.
 * WAITS: no.
 * Entry: number of groups at $0201, 1 or more. Exit: nothing.
 */
void MenuGroupsGather(void)
{
    wr16(menu_scratch_address_1, PTR(group_gathered));
    wr8(menu_scratch_row, rd8(menu_operand) & 0x07);
    wr8(menu_scratch_byte_1, 1);
    do {
        u16 who;

        wr16(WMADDL, rd16(menu_scratch_address_1));
        who = rd16(zero_word);
        do {
            if (rd8(character_flags + who) & CAN_BE_HAD) {
                u8 group = rd8(character_flags + who) & IN_GROUP;

                if (group == rd8(menu_scratch_byte_1)) {
                    wr8(WMDATA, LO(who));
                }
            }
            who++;
        } while (who != CHARACTERS);
        wr8(WMDATA, NOBODY);
        wr16(menu_scratch_address_1, (u16)(rd16(menu_scratch_address_1) + LIST_BYTES));
        (void)inc8(menu_scratch_byte_1);
    } while (dec8(menu_scratch_row) != 0);
    MenuGroupsArrange();
    MenuGroupsNumberPlaces();
}

/*
 * @routine C3:7738 MenuGroupsArrange
 * WHAT IT DOES: Puts each group's members in the order of their places and appends the groups to the
 * list that the hand moves in.
 * HOW: The table at C3:77E6 has for each group where the ordered members go and which entry the
 * gathered ones begin at. With three groups or more the places of all seven possible ones are
 * copied; those not in use hold nobody.
 * WAITS: no.
 * Entry: the gathered lists. Exit: nothing.
 */
void MenuGroupsArrange(void)
{
    enum { ENTRY_BYTES = 4 };
    u16 entry;
    u8 groups;

    wr8(menu_scratch_row, rd8(menu_operand) & 0x07);
    entry = rd16(zero_word);
    do {
        wr8(menu_scratch_bank_1, 0x7E);
        wr16(menu_scratch_address_1, rd16(group_order_table + entry));
        MenuGroupOrder(rd16(group_order_table + 2 + entry));
        entry = (u16)(entry + ENTRY_BYTES);
    } while (dec8(menu_scratch_row) != 0);

    wr16(WMADDL, PTR(group_members));
    groups = rd8(menu_operand) & 0x7F;
    if (groups == 1) {
        MenuGroupsAppendOne();
        return;
    }
    if (groups == 2) {
        MenuGroupsAppendTwo();
        return;
    }
    MenuGroupsAppendTwo();
    append_group(group_gathered + 40);
    append_group(espers_by_number + 4);
    append_group(shop_party);
    append_group(menu_second_list + 8);
    append_group(menu_second_list + 24);
}

/*
 * @routine C3:77C3 MenuGroupsAppendTwo
 * WHAT IT DOES: Appends the first and the second group to the list.
 * HOW: The first by the next routine, then four bytes from $7E:9DD1.
 * WAITS: no.
 * Entry: the work RAM port stands at the end of the list. Exit: nothing.
 */
void MenuGroupsAppendTwo(void)
{
    MenuGroupsAppendOne();
    append_group(group_gathered + 24);
}

/*
 * @routine C3:77D6 MenuGroupsAppendOne
 * WHAT IT DOES: Appends the first group to the list.
 * HOW: Four bytes from $7E:9DC1.
 * WAITS: no.
 * Entry: the work RAM port stands at the end of the list. Exit: nothing.
 */
void MenuGroupsAppendOne(void)
{
    append_group(group_gathered + 8);
}

/*
 * @routine C3:7802 MenuGroupsNumberPlaces
 * WHAT IT DOES: Writes which group each place of the list belongs to.
 * HOW: Sixteen times 0 for those in no group, then four times each number, through the work RAM
 * port. Three groups or more get all numbers up to 7.
 * WAITS: no.
 * Entry: number of groups at $0201. Exit: nothing.
 */
void MenuGroupsNumberPlaces(void)
{
    u8 groups;
    int i;

    wr16(WMADDL, PTR(group_of_place));
    for (i = 0; i < CHARACTERS; i++) {
        wr8(WMDATA, 0);
    }
    groups = rd8(menu_operand) & 0x07;
    if (groups == 1) {
        MenuGroupsNumberOne();
        return;
    }
    if (groups == 2) {
        MenuGroupsNumberTwo();
        return;
    }
    MenuGroupsNumberTwo();
    MenuGroupsNumberFour(3);
    MenuGroupsNumberFour(4);
    MenuGroupsNumberFour(5);
    MenuGroupsNumberFour(6);
    MenuGroupsNumberFour(7);
}

/*
 * @routine C3:7839 MenuGroupsNumberOne
 * WHAT IT DOES: Writes the number of the first group for its four places.
 * HOW: By the common routine.
 * WAITS: no.
 * Entry: the work RAM port stands where it goes. Exit: nothing.
 */
void MenuGroupsNumberOne(void)
{
    MenuGroupsNumberFour(1);
}

/*
 * @routine C3:783E MenuGroupsNumberTwo
 * WHAT IT DOES: Writes the numbers of the first and the second group for their places.
 * HOW: By the common routine.
 * WAITS: no.
 * Entry: the work RAM port stands where they go. Exit: nothing.
 */
void MenuGroupsNumberTwo(void)
{
    MenuGroupsNumberOne();
    MenuGroupsNumberFour(2);
}

/*
 * @routine C3:7846 MenuGroupsNumberFour
 * WHAT IT DOES: Writes one byte four times through the work RAM port.
 * HOW: Four stores.
 * WAITS: no.
 * Entry: A is the byte. Exit: nothing.
 */
void MenuGroupsNumberFour(u8 a)
{
    wr8(WMDATA, a);
    wr8(WMDATA, a);
    wr8(WMDATA, a);
    wr8(WMDATA, a);
}

/*
 * @routine C3:790C MenuGroupsLocked
 * WHAT IT DOES: Notes for each of the 44 places whether the one who stands there may not be moved.
 * HOW: The word at $0202 has a bit for each character; the table at C3:7C0F gives his bit. $FF
 * for locked, 0 for free or nobody.
 * WAITS: no.
 * Entry: the list at $7E:9D89. Exit: nothing; the marks are at $7E:AC8D.
 */
void MenuGroupsLocked(void)
{
    enum { PLACES = 0x2C, LOCKED = 0xFF, FREE = 0x00 };
    u16 slot;

    wr16(WMADDL, PTR(menu_work_area));
    for (slot = 0; slot != PLACES; slot++) {
        u8 who = rd8(menu_list_entries + slot);
        u8 mark = FREE;

        if (!(who & 0x80)) {
            u16 locked;

            wr16(menu_scratch_address_1, rd16(party_character_bits + (u32)(who << 1)));
            locked = rd16(menu_operand_second);
            locked &= rd16(menu_scratch_address_1);
            if (locked != 0) {
                mark = LOCKED;
            }
        }
        wr8(WMDATA, mark);
    }
}

/*
 * @routine C3:7B25 MenuGroupOrder
 * WHAT IT DOES: Puts the members of one group in the order of their places in it.
 * HOW: Walks a gathered list to its end; bits 3 and 4 of each character's flags say which of the
 * four places behind the pointer at $E7 he goes to. Three entries of the table of menu steps hold
 * this address too, and no step seen here asks for them.
 * WAITS: no.
 * Entry: X is the entry, counted from $7E:9D89, that the list begins at. Exit: nothing.
 */
void MenuGroupOrder(u16 x)
{
    for (;;) {
        u8 who = rd8(menu_list_entries + x);
        u8 place;

        wr8(menu_scratch_byte_2, who);
        if (who & 0x80) {
            return;
        }
        place = (rd8(character_flags + who) & PLACE_IN_GROUP) >> 3;
        who = rd8(menu_scratch_byte_2);
        wr8(rd24(menu_scratch_address_1) + place, who);
        x++;
    }
}
