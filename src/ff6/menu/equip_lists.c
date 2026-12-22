/* The list of things in the bag that a member can put in a slot, and its order by strength. */
#include "ff6.h"

/* Kinds of item, the low three bits of an item's first byte. */
enum { KIND_WEAPON = 1, KIND_BODY = 2, KIND_SHIELD = 3, KIND_HEAD = 4, KIND_RELIC = 5 };
enum { EMPTY = 0xFF };

/*
 * Goes through the bag up to a place and writes the places of all items of one of two kinds that
 * the member can wear to the list, through the work RAM port. $E0 counts them and becomes the
 * list's length.
 */
static void list_from_bag(u8 kind, u8 other_kind, u16 end)
{
    u16 place = rd16(zero_word);

    do {
        u8 item = rd8(bag_items + place);

        if (item != EMPTY) {
            u16 record;
            u8 its_kind;

            MenuItemRecordOffset(item);
            record = rd16(MPYL);
            its_kind = rd8(item_data + record) & 0x07;
            if (its_kind == kind || its_kind == other_kind) {
                u16 wearers = rd16(item_data + 1 + record);

                if (wearers & rd16(menu_scratch_address_1)) {
                    wr8(WMDATA, (u8)place);
                    (void)inc8(menu_scratch_byte_1);
                }
            }
        }
        place++;
    } while (place != end);
    wr8(menu_list_entries, rd8(menu_scratch_byte_1));
}

/*
 * @routine C3:9795 MenuListWeapons
 * WHAT IT DOES: Lists the weapons in the bag that the member can hold.
 * HOW: Goes through the item records. The bag's last place, 255, is never looked at.
 * WAITS: for the part of a line outside the picture, where the multiplier may be used.
 * Entry: the member's place in the party at $28. Exit: the list at $9D8A, its length at $9D89.
 */
void MenuListWeapons(void)
{
    MenuListBegin();
    MenuWearerBitOfMember();
    list_from_bag(KIND_WEAPON, KIND_WEAPON, 0xFF);
}

/*
 * @routine C3:97D7 MenuListShields
 * WHAT IT DOES: Lists the shields in the bag that the member can hold.
 * HOW: As with the weapons.
 * WAITS: for the part of a line outside the picture, where the multiplier may be used.
 * Entry: the member's place in the party at $28. Exit: the list at $9D8A, its length at $9D89.
 */
void MenuListShields(void)
{
    MenuListBegin();
    MenuWearerBitOfMember();
    list_from_bag(KIND_SHIELD, KIND_SHIELD, 0xFF);
}

/*
 * @routine C3:9B59 MenuListForSlot
 * WHAT IT DOES: Lists the things in the bag that the member can put in the slot under the hand.
 * HOW: Slots 0 and 1, the hands: weapons and shields. 2: things for the head. 3: for the body.
 * The bag's last place, 255, is never looked at.
 * WAITS: for the part of a line outside the picture, where the multiplier may be used.
 * Entry: the slot at $4B, the member's place in the party at $28. Exit: the list at $9D8A, its
 * length at $9D89.
 */
void MenuListForSlot(void)
{
    u8 slot;

    MenuListBegin();
    MenuWearerBitOfMember();
    wr8(menu_text_attribute, 0x20);
    slot = rd8(menu_hand_number);
    if (slot == 2) {
        list_from_bag(KIND_HEAD, KIND_HEAD, 0xFF);
    } else if (slot == 3) {
        list_from_bag(KIND_BODY, KIND_BODY, 0xFF);
    } else {
        list_from_bag(KIND_WEAPON, KIND_SHIELD, 0xFF);
    }
}

/*
 * @routine C3:A051 MenuListRelics
 * WHAT IT DOES: Lists the relics in the bag that the member can wear.
 * HOW: As with the weapons. The US version looks at all 256 places of the bag, the Japanese one
 * leaves the last out.
 * WAITS: for the part of a line outside the picture, where the multiplier may be used.
 * Entry: the member's place in the party at $28. Exit: the list at $9D8A, its length at $9D89.
 */
void MenuListRelics(void)
{
    MenuListBegin();
    MenuWearerBitOfMember();
    wr8(menu_text_attribute, 0x20);
    list_from_bag(KIND_RELIC, KIND_RELIC, VER(0x100, 0xFF));
}

/*
 * @routine C3:9C2A MenuListBegin
 * WHAT IT DOES: Empties the list of things to wear.
 * HOW: Marks its first nine places $FF, points the work RAM port at it, and sets the count at
 * $E0 to 0.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuListBegin(void)
{
    enum { ROWS_SHOWN = 9 };
    u16 i = rd16(zero_word);

    do {
        wr8(menu_counted_list + i, EMPTY);
        i++;
    } while (i != ROWS_SHOWN);
    wr16(WMADDL, PTR(menu_counted_list));
    wr8(menu_scratch_byte_1, 0);
}

/*
 * @routine C3:9C41 MenuWearerBitOfMember
 * WHAT IT DOES: Finds the bit that stands for the shown member in the items' list of wearers.
 * HOW: Takes the character's number from the record and goes on with the common part.
 * WAITS: no.
 * Entry: the member's place in the party at $28. Exit: the bits at $E7.
 */
void MenuWearerBitOfMember(void)
{
    u16 record = MenuTakeUpChosenMember().y;

    MenuWearerBit(rd8(zero_word + record));
}

/*
 * @routine C3:9C48 MenuWearerBit
 * WHAT IT DOES: Finds the bit that stands for a character in the items' list of wearers.
 * HOW: One word for each character at C3:9C67. With the relic that allows heavy things
 * ($11D8 bit 5) bit 15 is set too.
 * WAITS: no.
 * Entry: A's low byte is the character's number, its high byte 0. Exit: the bits at $E7.
 */
void MenuWearerBit(u16 a)
{
    enum { HEAVY_ALLOWED = 0x20, HEAVY_BIT = 0x8000 };
    u16 entry = W(HI(a), LO(a) << 1);

    wr16(menu_scratch_address_1, rd16(character_bits + entry));
    if (rd8(relic_effects_equipment) & HEAVY_ALLOWED) {
        set16(menu_scratch_address_1, HEAVY_BIT);
    }
}

/*
 * @routine C3:A150 MenuListSort
 * WHAT IT DOES: Puts the list of things to wear in order, the strongest first.
 * HOW: Writes each item's strength, byte $14 of its record, to $AC8D and has both lists sorted.
 * A list of none or one is left as it is.
 * WAITS: for the part of a line outside the picture, where the multiplier may be used.
 * Entry: the list at $9D8A, its length at $9D89. Exit: the list in order.
 */
void MenuListSort(void)
{
    u8 count;
    u16 number = 0;

    wr16(WMADDL, PTR(menu_work_area));
    count = rd8(menu_list_entries);
    if (count == 0 || count == 1) {
        return;
    }
    wr8(menu_scratch_address_1, count);
    wr8(menu_scratch_address_1 + 1, 0);
    do {
        u8 place = rd8(menu_counted_list + number);
        u16 record;

        MenuItemRecordOffset(rd8(bag_items + place));
        record = rd16(MPYL);
        wr8(WMDATA, rd8(item_data + 20 + record));
        number++;
    } while (number != rd16(menu_scratch_address_1));
    MenuListSortPasses();
}

/*
 * @routine C3:A187 MenuListSortPasses
 * WHAT IT DOES: Sorts the strengths and the list along with them, greatest first.
 * HOW: Bubble sort: as many passes as there are pairs, each over the whole list.
 * WAITS: no.
 * Entry: the strengths at $AC8D, the list at $9D8A, the length at $E7, 2 or more. Exit: $E7 is one
 * less.
 */
void MenuListSortPasses(void)
{
    u16 pass = 0;

    (void)dec8(menu_scratch_address_1);
    do {
        u16 i = 0;

        do {
            u8 strength = rd8(menu_work_area + i);

            if (strength < rd8(menu_work_area + 1 + i)) {
                wr8(menu_scratch_byte_1, strength);
                wr8(menu_scratch_byte_2, rd8(menu_counted_list + i));
                wr8(menu_work_area + i, rd8(menu_work_area + 1 + i));
                wr8(menu_counted_list + i, rd8(menu_counted_list + 1 + i));
                wr8(menu_work_area + 1 + i, rd8(menu_scratch_byte_1));
                wr8(menu_counted_list + 1 + i, rd8(menu_scratch_byte_2));
            }
            i++;
        } while (i != rd16(menu_scratch_address_1));
        pass++;
    } while (pass != rd16(menu_scratch_address_1));
}
