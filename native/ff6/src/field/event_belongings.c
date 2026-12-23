/* event_belongings.c: event commands for what the party owns: items, money, espers and learnt skills. */
#include "data/bonus_tables.h"
#include "data/field_events_tables.h"
#include "field/field_events.h"

/*
 * @routine C0:ACF0 EventGiveItem
 * WHAT IT DOES: Event command 0x80: gives the party an item.
 */
EventTurn EventGiveItem(const u8 *operand)
{
    FieldAddItem(operand[0]);
    return EventNextCommand(2);
}

/* The bag's first place that holds the item, or BAG_PLACES. */
static unsigned bag_place(u16 item)
{
    unsigned place = 0;

    while (place < BAG_PLACES && game.bag_items[place] != item) {
        place++;
    }
    return place;
}

/*
 * @routine C0:ACFC FieldAddItem
 * WHAT IT DOES: Puts one of an item in the party's bag: one more in its place, to 99 at most, or the first empty place.
 * HOW: Should the bag be full of other things, the item is lost.
 */
void FieldAddItem(u16 item)
{
    enum { MOST = 99 };
    unsigned place = bag_place(item);

    if (place < BAG_PLACES) {
        if (game.bag_counts[place] != MOST) {
            game.bag_counts[place]++;
        }
        return;
    }
    place = bag_place(NOTHING);
    if (place < BAG_PLACES) {
        game.bag_items[place] = item;
        game.bag_counts[place] = 1;
    }
}

/* Takes one of an item away from the party, if it has any. */
static void take_item(u16 item)
{
    unsigned place = bag_place(item);

    if (place < BAG_PLACES) {
        game.bag_counts[place]--;
        if (game.bag_counts[place] == 0) {
            game.bag_items[place] = NOTHING;
        }
    }
}

/*
 * @routine C0:AD2D EventTakeItem
 * WHAT IT DOES: Event command 0x81: takes one of an item away from the party, if it has any.
 */
EventTurn EventTakeItem(const u8 *operand)
{
    take_item(operand[0]);
    return EventNextCommand(2);
}

/* Event commands 0x66 and 0x68 of the bonus content: give and take one of the new items, which are counted from 0. */
EventTurn EventGiveNewItem(const u8 *operand)
{
    FieldAddItem(FIRST_NEW_ITEM + operand[0]);
    return EventNextCommand(2);
}

EventTurn EventTakeNewItem(const u8 *operand)
{
    take_item(FIRST_NEW_ITEM + operand[0]);
    return EventNextCommand(2);
}

/*
 * @routine C0:AD50 EventGiveMoney
 * WHAT IT DOES: Event command 0x84: gives the party money, up to 9,999,999.
 */
EventTurn EventGiveMoney(const u8 *operand)
{
    game.money += script_word(operand);
    if (game.money > MOST_MONEY) {
        game.money = MOST_MONEY;
    }
    return EventNextCommand(3);
}

/*
 * @routine C0:AD7F EventTakeMoney
 * WHAT IT DOES: Event command 0x85: has the party pay, or sets an event flag when it has not enough.
 */
EventTurn EventTakeMoney(const u8 *operand)
{
    enum { FLAG_CANNOT_PAY = 0x1BE };
    u16 price = script_word(operand);
    bool enough = game.money >= price;

    event_flag_set(FLAG_CANNOT_PAY, !enough);
    if (enough) {
        game.money -= price;
    }
    return EventNextCommand(3);
}

enum { FIRST_ESPER = 54 };              /* scripts count the espers on behind the spells */

/*
 * @routine C0:ADB8 EventGiveEsper
 * WHAT IT DOES: Event command 0x86: gives the party an esper.
 */
EventTurn EventGiveEsper(const u8 *operand)
{
    bit_put(game.espers, operand[0] - FIRST_ESPER, true);
    return EventNextCommand(2);
}

/*
 * @routine C0:ADD7 EventTakeEsper
 * WHAT IT DOES: Event command 0x87: takes an esper from the party, and off whoever wears it.
 */
EventTurn EventTakeEsper(const u8 *operand)
{
    unsigned esper = operand[0] - FIRST_ESPER;

    bit_put(game.espers, esper, false);
    for (unsigned n = 0; n < CHARACTERS; n++) {
        if (game.characters[n].esper == esper) {
            game.characters[n].esper = NOTHING;
        }
    }
    return EventNextCommand(2);
}

/*
 * @routine C0:AFF8 EventTeachAllSwordSkills
 * WHAT IT DOES: Event command 0x8F: teaches all eight sword skills.
 */
EventTurn EventTeachAllSwordSkills(const u8 *operand)
{
    (void)operand;
    game.swordtechs = 0xFF;
    return EventNextCommand(1);
}

/*
 * @routine C0:B002 EventTeachLastBlitz
 * WHAT IT DOES: Event command 0x90: teaches the eighth and last blitz.
 */
EventTurn EventTeachLastBlitz(const u8 *operand)
{
    enum { LAST_BLITZ = 7 };

    (void)operand;
    bit_put(&game.blitzes, LAST_BLITZ, true);
    return EventNextCommand(1);
}
