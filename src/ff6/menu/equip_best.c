/* Choosing the best equipment for a member, and taking everything off. */
#include "ff6.h"

enum { NOTHING_WORN = 0xFF, SLOTS = 4 };
enum { SLOT_FIRST_HAND, SLOT_SECOND_HAND, SLOT_HEAD, SLOT_BODY };
/* What the relics allow, at $11D8. */
enum { ONE_WEAPON_BOTH_HANDS = 0x08, TWO_WEAPONS = 0x10 };
/* Which list the bag gives for a slot. */
enum { LIST_AS_SLOT, LIST_WEAPONS, LIST_SHIELDS };

/* The slots in a character's record: first hand, second hand, head, body. */
static const u32 slot_place[SLOTS] = { menu_send_second_from + 2, menu_wait_frames, menu_wait_frames + 1, menu_swap_wait };

/*
 * @routine C3:96A8 MenuEquipTakeAllOff
 * WHAT IT DOES: Takes off everything the member wears and puts it in the bag.
 * HOW: The four slots at $1F of the record go to the bag one after another, then all are marked
 * empty. An empty slot is given to the bag like an item, which does harm if the bag's first place
 * is empty: see MenuBagAdd.
 * WAITS: no.
 * Entry: the member's place in the party at $28. Exit: nothing.
 */
void MenuEquipTakeAllOff(void)
{
    u16 record = MenuTakeUpChosenMember().y;
    int slot;

    for (slot = 0; slot < SLOTS; slot++) {
        MenuBagAdd(rd8(slot_place[slot] + record));
    }
    for (slot = 0; slot < SLOTS; slot++) {
        wr8(slot_place[slot] + record, NOTHING_WORN);
    }
}

/*
 * @routine C3:96D2 MenuEquipBestFor
 * WHAT IT DOES: Gives a character of the party the best equipment there is, with no screen; the
 * door for the field code's events.
 * HOW: Takes the party in, looks for the character among its four places, and equips that place.
 * WAITS: for the part of a line outside the picture, where the multiplier may be used. If the
 * character is not in the party the original stops there for good in a loop.
 * Entry: the character's number at $0201. Exit: nothing.
 */
void MenuEquipBestFor(void)
{
    u8 wanted;
    u16 place;

    MenuListParty();
    wanted = rd8(menu_operand);
    for (place = 0; place != 4; place++) {
        if (rd8(DP(menu_party_members, place)) == wanted) {
            wr8(menu_chosen_number, (u8)place);
            MenuGearSumsUp();
            MenuEquipBest();
            return;
        }
    }
    for (;;) {
    }
}

/* Lists what the bag has for a slot, strongest first. The hand's number stands for the slot. */
static void list_for_slot(u8 slot, int which)
{
    wr8(menu_hand_number, slot);
    MenuListForSlot();
    if (which == LIST_WEAPONS) {
        MenuListWeapons();
    } else if (which == LIST_SHIELDS) {
        MenuListShields();
    }
    MenuListSort();
}

/* Puts an item in a slot of a member's record and takes it out of the bag. */
static void wear(u16 record, u8 slot, u8 item)
{
    wr8(slot_place[slot] + record, item);
    MenuBagTake(item);
}

/*
 * @routine C3:96F0 MenuEquipBest
 * WHAT IT DOES: Gives a member the best equipment there is in the bag and on him.
 * HOW: Has the figures worked out, takes everything off, then fills slot by slot with the
 * strongest item that fits. With the relic that lets a weapon be held in both hands ($11D8 bit 3)
 * the first hand gets the strongest weapon fit for that and the second hand stays empty. Else the
 * second hand gets a shield, or another weapon with the relic for two (bit 4). Then head and body.
 * WAITS: for the part of a line outside the picture, where the multiplier may be used.
 * Entry: the member's place in the party at $28. Exit: nothing; $4B is left at 3.
 */
void MenuEquipBest(void)
{
    bool one_weapon;
    u16 record;
    u8 slot;

    MenuGearSumsUp();
    MenuEquipTakeAllOff();
    wr16(menu_scratch_word_2, MenuTakeUpChosenMember().y);
    one_weapon = (rd8(relic_effects_equipment) & ONE_WEAPON_BOTH_HANDS) != 0;
    list_for_slot(SLOT_FIRST_HAND, LIST_WEAPONS);
    if (one_weapon) {
        u8 item = MenuEquipStrongestBothHands();

        wear(rd16(menu_scratch_word_2), SLOT_FIRST_HAND, item);
    } else {
        record = rd16(menu_scratch_word_2);
        wear(record, SLOT_FIRST_HAND, MenuEquipStrongest());
        list_for_slot(SLOT_SECOND_HAND, (rd8(relic_effects_equipment) & TWO_WEAPONS) ? LIST_WEAPONS : LIST_SHIELDS);
        record = rd16(menu_scratch_word_2);
        wear(record, SLOT_SECOND_HAND, MenuEquipStrongest());
    }
    for (slot = SLOT_HEAD; slot <= SLOT_BODY; slot++) {
        list_for_slot(slot, LIST_AS_SLOT);
        record = rd16(menu_scratch_word_2);
        wear(record, slot, MenuEquipStrongest());
    }
}

/* Looks an item of the list up and tells whether it is one of the ten the choice passes over. */
static bool passed_over(u16 number, u8 *item)
{
    enum { PASSED_OVER = 10 };
    u16 i;

    for (i = 0; i != PASSED_OVER; i++) {
        u8 place = rd8(menu_counted_list + number);

        *item = rd8(bag_items + place);
        if (*item == rd8(items_not_chosen + i)) {
            return true;
        }
    }
    return false;
}

/*
 * @routine C3:9819 MenuEquipStrongest
 * WHAT IT DOES: Picks the strongest item of the list that the automatic choice may use.
 * HOW: The list is sorted, so the first one will do that is not among the ten at ED:82E4, things
 * with a drawback such as the Cursed Shield. Nothing bounds the search: after the list come the
 * marks $FF, and with fewer than nine items those give what the bag has in its last place, mostly
 * nothing, $FF.
 * WAITS: no.
 * Entry: the list at $9D8A, places in the bag. Exit: the item.
 */
u8 MenuEquipStrongest(void)
{
    u16 number = 0;
    u8 item;

    while (passed_over(number, &item)) {
        number++;
    }
    return item;
}

/*
 * @routine C3:983F MenuEquipStrongestBothHands
 * WHAT IT DOES: Picks the strongest weapon of the list that can be held in both hands.
 * HOW: Bit 6 of byte $13 of the item's record says so; the ten passed over are left out here
 * too. If the list has none, the strongest of any kind is taken.
 * WAITS: for the part of a line outside the picture, where the multiplier may be used.
 * Entry: the list at $9D8A, its length at $9D89. Exit: the item, $FF for an empty list.
 */
u8 MenuEquipStrongestBothHands(void)
{
    enum { BOTH_HANDS = 0x40 };
    u8 count = rd8(menu_list_entries);
    u16 number = 0;

    if (count == 0) {
        return NOTHING_WORN;
    }
    wr8(ending_ground_cosine, count);
    wr8(ending_ground_cosine + 1, 0);
    do {
        u8 item;

        if (!passed_over(number, &item)) {
            u16 record;

            wr8(ending_ground_sine, item);
            MenuItemRecordOffset(item);
            record = rd16(MPYL);
            if (rd8(item_data + 19 + record) & BOTH_HANDS) {
                return rd8(ending_ground_sine);
            }
        }
        number++;
    } while (number != rd16(ending_ground_cosine));
    return MenuEquipStrongest();
}
