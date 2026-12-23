/* equip_best.c: choosing the best equipment for a member, and taking everything off. */
#include "battle/battle_commands.h"
#include "data/menu_gear_tables.h"
#include "menu/menu_gear.h"
#include "menu/menu_items.h"
#include "menu/menu_party.h"

/* Empties a slot; what was in it goes into the bag. */
void menu_gear_to_bag(u16 *slot)
{
    if (*slot != NOTHING) {
        MenuBagAdd(*slot);
        *slot = NOTHING;
    }
}

/*
 * @routine C3:96A8 MenuEquipTakeAllOff
 * WHAT IT DOES: Takes off everything the member wears and puts it in the bag.
 */
void MenuEquipTakeAllOff(void)
{
    Character *member = MenuTakeUpChosenMember();

    for (unsigned slot = GEAR_RIGHT_HAND; slot <= GEAR_BODY; slot++) {
        menu_gear_to_bag(&member->gear[slot]);
    }
}

/* Whether an item is one that the choice passes over: things with a drawback, such as the Cursed Shield. */
static bool passed_over(u16 item)
{
    for (unsigned n = 0; n < ITEMS_NOT_CHOSEN; n++) {
        if (items_not_chosen[n] == item) {
            return true;
        }
    }
    return false;
}

/*
 * @routine C3:9819 MenuEquipStrongest
 * WHAT IT DOES: Picks the strongest item of the list that the automatic choice may use; NOTHING when there is none.
 */
static u16 MenuEquipStrongest(void)
{
    for (u16 entry = 0; entry < menu_gear_list.count; entry++) {
        u16 item = menu_gear_list_item(entry);

        if (!passed_over(item)) {
            return item;
        }
    }
    return NOTHING;
}

/*
 * @routine C3:983F MenuEquipStrongestBothHands
 * WHAT IT DOES: Picks the strongest weapon of the list that can be held in both hands; if there is none, the strongest
 * of any kind.
 */
static u16 MenuEquipStrongestBothHands(void)
{
    for (u16 entry = 0; entry < menu_gear_list.count; entry++) {
        u16 item = menu_gear_list_item(entry);

        if (!passed_over(item) && (item_records[item].weapon_flags & WEAPON_IN_BOTH_HANDS)) {
            return item;
        }
    }
    return MenuEquipStrongest();
}

/* Puts an item, or NOTHING, in a slot and takes it out of the bag. */
static void wear(Character *member, GearPlace slot, u16 item)
{
    member->gear[slot] = item;
    if (item != NOTHING) {
        MenuBagTake(item);
    }
}

/*
 * @routine C3:96F0 MenuEquipBest
 * WHAT IT DOES: Gives a member the best equipment there is in the bag and on him.
 * HOW: Takes everything off, then fills slot by slot with the strongest item that fits. With the relic that lets a
 * weapon be held in both hands the first hand gets the strongest weapon fit for that and the second stays empty. Else
 * the second hand gets a shield, or another weapon with the relic for two. Then head and body.
 */
void MenuEquipBest(void)
{
    Character *member;

    MenuGearSumsUp();
    MenuEquipTakeAllOff();
    member = MenuTakeUpChosenMember();
    MenuListWeapons();
    MenuListSort();
    if (worn.effects_equipment & WORN_ONE_WEAPON_BOTH_HANDS) {
        wear(member, GEAR_RIGHT_HAND, MenuEquipStrongestBothHands());
    } else {
        wear(member, GEAR_RIGHT_HAND, MenuEquipStrongest());
        if (worn.effects_equipment & WORN_TWO_WEAPONS) {
            MenuListWeapons();
        } else {
            MenuListShields();
        }
        MenuListSort();
        wear(member, GEAR_LEFT_HAND, MenuEquipStrongest());
    }
    for (GearPlace slot = GEAR_HEAD; slot <= GEAR_BODY; slot++) {
        MenuListForSlot((u8)slot);
        MenuListSort();
        wear(member, slot, MenuEquipStrongest());
    }
}

/*
 * @routine C3:96D2 MenuEquipBestFor
 * WHAT IT DOES: Gives a character of the party the best equipment there is, with no screen, for the events. One who is
 * not in the party is left as he is.
 */
void MenuEquipBestFor(void)
{
    MenuListParty();
    for (u8 place = 0; place < MENU_MEMBERS; place++) {
        if (menu_party[place].character != NULL && menu_party[place].number == menu_request.operand) {
            menu_chosen_number = place;
            MenuGearSumsUp();
            MenuEquipBest();
            return;
        }
    }
}
