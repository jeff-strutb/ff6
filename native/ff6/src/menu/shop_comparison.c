/* The shop: whether a thing would be better than what each character wears. */
#include <string.h>

#include "data/menu_items_tables.h"
#include "menu/menu_gear.h"
#include "menu/menu_shops.h"

/* $7EAA8D: for each of the goods what it would be for the characters in shop.line. */
static u8 signs[SHOP_GOODS][SHOP_CHARACTERS];

/*
 * @routine C3:BCAE ShopSignFor
 * @routine C3:BCC9 ShopMayWearInLine
 * WHAT IT DOES: Tells which sign belongs beside a character for the chosen one of the goods: none if he cannot wear it,
 * or if nobody stands at that place of the line.
 */
ShopSign ShopSignFor(u8 place)
{
    if (place >= shop.line_length || !ShopMayWear(shop.line[place])) {
        return SIGN_NONE;
    }
    return (ShopSign)signs[menu_hand.number][place];
}

/*
 * @routine C3:C19C ShopMayWear
 * WHAT IT DOES: Tells whether a character may wear the chosen one of the goods. No relic's effect counts.
 */
bool ShopMayWear(u8 character)
{
    worn.effects_equipment = 0;
    return (item_records[ShopChosenGoods()].wearers & MenuWearerBit(character)) != 0;
}

/* What is worn against what is offered. */
static ShopSign compare_power(u16 has, u16 offered)
{
    if (has == NOTHING || item_records[has].power < item_records[offered].power) {
        return SIGN_BETTER;
    }
    return item_records[has].power == item_records[offered].power ? SIGN_SAME : SIGN_WORSE;
}

static bool holds_a(ItemKind kind, const Character *who, GearPlace hand)
{
    return who->gear[hand] != NOTHING && item_records[who->gear[hand]].kind == kind;
}

static bool has_at_either(const Character *who, GearPlace one, GearPlace other, u16 item)
{
    return who->gear[one] == item || who->gear[other] == item;
}

/* A weapon is held against the one in the right hand, else the one in the left; without one it is better. */
static ShopSign judge_weapon(const Character *who, u16 item)
{
    if (has_at_either(who, GEAR_RIGHT_HAND, GEAR_LEFT_HAND, item)) {
        return SIGN_WEARS_IT;
    }
    if (holds_a(ITEM_WEAPON, who, GEAR_RIGHT_HAND)) {
        return compare_power(who->gear[GEAR_RIGHT_HAND], item);
    }
    if (holds_a(ITEM_WEAPON, who, GEAR_LEFT_HAND)) {
        return compare_power(who->gear[GEAR_LEFT_HAND], item);
    }
    return SIGN_BETTER;
}

/* A shield is held against the one in the left hand, else the one in the right; without one it is better. */
static ShopSign judge_shield(const Character *who, u16 item)
{
    if (has_at_either(who, GEAR_RIGHT_HAND, GEAR_LEFT_HAND, item)) {
        return SIGN_WEARS_IT;
    }
    if (holds_a(ITEM_SHIELD, who, GEAR_LEFT_HAND)) {
        return compare_power(who->gear[GEAR_LEFT_HAND], item);
    }
    if (holds_a(ITEM_SHIELD, who, GEAR_RIGHT_HAND)) {
        return compare_power(who->gear[GEAR_RIGHT_HAND], item);
    }
    return SIGN_BETTER;
}

/* Armour and helmets have a place of their own. */
static ShopSign judge_place(const Character *who, GearPlace place, u16 item)
{
    return who->gear[place] == item ? SIGN_WEARS_IT : compare_power(who->gear[place], item);
}

/* Relics are not compared, only looked for; anything else has no sign. */
static ShopSign judge(const Character *who, u16 item)
{
    switch (item_records[item].kind) {
    case ITEM_WEAPON:
        return judge_weapon(who, item);
    case ITEM_BODY_ARMOUR:
        return judge_place(who, GEAR_BODY, item);
    case ITEM_SHIELD:
        return judge_shield(who, item);
    case ITEM_HELMET:
        return judge_place(who, GEAR_HEAD, item);
    case ITEM_RELIC:
        return has_at_either(who, GEAR_RELIC_1, GEAR_RELIC_2, item) ? SIGN_WEARS_IT : SIGN_NONE;
    default:
        return SIGN_NONE;
    }
}

/*
 * @routine C3:BCFD ShopCompareGoods
 * @routine C3:BF4F ShopClearComparison
 * WHAT IT DOES: Finds for each of the goods whether it would make each character in the line stronger.
 */
void ShopCompareGoods(void)
{
    unsigned n, record;

    memset(signs, SIGN_NONE, sizeof signs);
    for (n = 0; n < SHOP_GOODS; n++) {
        unsigned at = 0;

        for (record = 0; record < CHARACTERS && at < shop.line_length; record++) {
            if (ShopInLine(record)) {
                signs[n][at] = (u8)judge(&game.characters[record], shop.record->goods[n]);
                at++;
            }
        }
    }
}
