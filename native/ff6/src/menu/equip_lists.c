/* equip_lists.c: the list of things in the bag that a member can put in a slot, and its order by strength. */
#include "menu/menu_gear.h"
#include "menu/menu_items.h"

GearList menu_gear_list;

/*
 * @routine C3:9C2A MenuListBegin
 * WHAT IT DOES: Empties the list of things to wear.
 */
static void MenuListBegin(void)
{
    menu_gear_list.count = 0;
}

/*
 * @routine C3:9C48 MenuWearerBit
 * WHAT IT DOES: Finds the bit that stands for a character in the items' list of wearers. With the relic that allows
 * heavy things their bit is set too.
 */
u16 MenuWearerBit(u8 character)
{
    u16 bit = (u16)(1u << character);

    if (worn.effects_equipment & WORN_HEAVY) {
        bit |= WEARERS_HEAVY;
    }
    return bit;
}

/*
 * @routine C3:9C41 MenuWearerBitOfMember
 * WHAT IT DOES: Finds the bit that stands for the shown member.
 */
static u16 MenuWearerBitOfMember(void)
{
    return MenuWearerBit(MenuTakeUpChosenMember()->number);
}

/* Lists the places of the bag that hold something of one of two kinds that the member can wear. */
static void list_from_bag(u8 kind, u8 other_kind)
{
    u16 wearer = MenuWearerBitOfMember();

    MenuListBegin();
    for (unsigned place = 0; place < BAG_PLACES; place++) {
        u16 item = game.bag_items[place];

        if (item != NOTHING && (item_records[item].kind == kind || item_records[item].kind == other_kind) &&
            (item_records[item].wearers & wearer)) {
            menu_gear_list.places[menu_gear_list.count] = (u8)place;
            menu_gear_list.count++;
        }
    }
}

/*
 * @routine C3:9795 MenuListWeapons
 * WHAT IT DOES: Lists the weapons in the bag that the member can hold.
 */
void MenuListWeapons(void)
{
    list_from_bag(ITEM_WEAPON, ITEM_WEAPON);
}

/*
 * @routine C3:97D7 MenuListShields
 * WHAT IT DOES: Lists the shields in the bag that the member can hold.
 */
void MenuListShields(void)
{
    list_from_bag(ITEM_SHIELD, ITEM_SHIELD);
}

/*
 * @routine C3:9B59 MenuListForSlot
 * WHAT IT DOES: Lists the things in the bag that the member can put in a slot. For a hand these are weapons and
 * shields.
 */
void MenuListForSlot(u8 slot)
{
    if (slot == GEAR_HEAD) {
        list_from_bag(ITEM_HELMET, ITEM_HELMET);
    } else if (slot == GEAR_BODY) {
        list_from_bag(ITEM_BODY_ARMOUR, ITEM_BODY_ARMOUR);
    } else {
        list_from_bag(ITEM_WEAPON, ITEM_SHIELD);
    }
}

/*
 * @routine C3:A051 MenuListRelics
 * WHAT IT DOES: Lists the relics in the bag that the member can wear.
 */
void MenuListRelics(void)
{
    list_from_bag(ITEM_RELIC, ITEM_RELIC);
}

/*
 * @routine C3:A150 MenuListSort
 * @routine C3:A187 MenuListSortPasses
 * WHAT IT DOES: Puts the list of things to wear in order, the strongest first; equal ones stay in the bag's order.
 */
void MenuListSort(void)
{
    for (unsigned n = 1; n < menu_gear_list.count; n++) {
        u8 place = menu_gear_list.places[n];
        u8 power = item_records[game.bag_items[place]].power;
        unsigned at = n;

        while (at != 0 && item_records[menu_gear_list_item((u16)(at - 1))].power < power) {
            menu_gear_list.places[at] = menu_gear_list.places[at - 1];
            at--;
        }
        menu_gear_list.places[at] = place;
    }
}
