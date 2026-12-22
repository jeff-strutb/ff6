/* Event commands for what the party owns: items, money, espers and learned skills. */
#include "ff6.h"

enum {
    NO_ITEM = 0xFF,
    ITEM_SLOTS = 256,
    MOST_OF_AN_ITEM = 99,
    ESPER_BASE = 0x36,          /* spells come first, espers after them */
    SPELLS_PER_CHARACTER = 0x36,
    CHARACTER_SIZE = 0x25,
    CHARACTERS_END = 0x250,     /* sixteen of them */
    MONEY_MAX_LOW = 0x967F,     /* 9,999,999 is $98967F */
    MONEY_MAX_HIGH = 0x98
};

/* On to the command after this one; acc gives only its high byte. */
static u16 next_command(u16 acc, u8 length)
{
    return EventNextCommand(W(HI(acc), length));
}

/*
 * @routine C0:ACF0 EventGiveItem
 * WHAT IT DOES: Event command $80: gives the party an item.
 * HOW: Leaves the item's number in $1A for the routine that chests use too.
 * WAITS: no.
 * Entry: acc goes on; the item in $EB. Exit: what the event loop hands back.
 */
u16 EventGiveItem(u16 acc)
{
    wr8(field_scratch_1, rd8(event_parameters));
    FieldAddItem();
    return next_command(acc, 2);
}

/*
 * @routine C0:ACFC FieldAddItem
 * WHAT IT DOES: Puts one of an item in the party's bag.
 * HOW: If the item has a slot its number goes up, to 99 at most. If not, the first empty
 * slot takes it. The search for an empty slot has no end of its own: 256 slots are more
 * than there are items.
 * WAITS: no.
 * Entry: the item in $1A. Exit: nothing.
 */
void FieldAddItem(void)
{
    u16 slot = rd16(zero_word);

    do {
        u8 item = rd8(bag_items + slot);

        if (item == rd8(field_scratch_1)) {
            if (rd8(bag_counts + slot) != MOST_OF_AN_ITEM) {
                inc8(bag_counts + slot);
            }
            return;
        }
        slot++;
    } while (slot != ITEM_SLOTS);

    slot = rd16(zero_word);
    while (rd8(bag_items + slot) != NO_ITEM) {
        slot++;
    }
    wr8(bag_items + slot, rd8(field_scratch_1));
    wr8(bag_counts + slot, 1);
}

/*
 * @routine C0:AD2D EventTakeItem
 * WHAT IT DOES: Event command $81: takes one of an item away from the party.
 * HOW: Counts the item's slot down, and empties the slot when none is left. An item the
 * party does not have is passed over.
 * WAITS: no.
 * Entry: acc goes on; the item in $EB. Exit: what the event loop hands back.
 */
u16 EventTakeItem(u16 acc)
{
    u16 slot = rd16(zero_word);

    do {
        u8 item = rd8(bag_items + slot);

        if (item == rd8(event_parameters)) {
            dec8(bag_counts + slot);
            if (rd8(bag_counts + slot) == 0) {
                wr8(bag_items + slot, NO_ITEM);
            }
            break;
        }
        slot++;
    } while (slot != ITEM_SLOTS);
    return next_command(acc, 2);
}

/*
 * @routine C0:AD50 EventGiveMoney
 * WHAT IT DOES: Event command $84: gives the party money, up to 9,999,999.
 * HOW: A 24-bit sum. The cap is tested byte and word apart: a sum whose top byte is over
 * $98 but whose low word is under $967F passes uncapped (an original slip).
 * WAITS: no.
 * Entry: the amount in $EB. Exit: what the event loop hands back.
 */
u16 EventGiveMoney(void)
{
    bool carry = false;
    u16 money = rd16(party_money);
    u8 high;

    wr16(party_money, add16(money, rd16(event_parameters), &carry));
    high = add8(0, rd8(party_money + 2), &carry);
    wr8(party_money + 2, high);
    if (high >= MONEY_MAX_HIGH && rd16(party_money) >= MONEY_MAX_LOW) {
        wr16(party_money, MONEY_MAX_LOW);
        wr8(party_money + 2, MONEY_MAX_HIGH);
    }
    return next_command(0, 3);
}

/*
 * @routine C0:AD7F EventTakeMoney
 * WHAT IT DOES: Event command $85: has the party pay, or notes that it cannot.
 * HOW: Event flag $1BE (bit 6 of $1EB7) is cleared, and set again if the money is not
 * enough; then nothing is taken. "Not enough" is seen by the 24-bit difference having
 * gone below zero, that is a top byte of $A0 or more.
 * WAITS: no.
 * Entry: the price in $EB. Exit: what the event loop hands back.
 */
u16 EventTakeMoney(void)
{
    enum { CANNOT_PAY = 0x40 };
    bool no_borrow = true;
    u16 money;
    u8 high;

    clear8(event_flags + 55, CANNOT_PAY);
    money = rd16(party_money);
    wr16(field_scratch_pointer, sub16(money, rd16(event_parameters), &no_borrow));
    high = sub8(rd8(party_money + 2), 0, &no_borrow);
    wr8(field_scratch_pointer + 2, high);
    if (high >= 0xA0) {
        set8(event_flags + 55, CANNOT_PAY);
    } else {
        wr16(party_money, rd16(field_scratch_pointer));
        wr8(party_money + 2, rd8(field_scratch_pointer + 2));
    }
    return next_command(0, 3);
}

/*
 * @routine C0:ADB8 EventGiveEsper
 * WHAT IT DOES: Event command $86: gives the party an esper.
 * HOW: The script names espers from $36 up. One bit for each at $1A69; the number is
 * left in $EB without its base.
 * WAITS: no.
 * Entry: acc, whose high byte goes on; the esper in $EB. Exit: what the event loop hands back.
 */
u16 EventGiveEsper(u16 acc)
{
    u8 esper = (u8)(rd8(event_parameters) - ESPER_BASE);
    u16 bit, group;
    u8 owned;

    wr8(event_parameters, esper);
    bit = W(HI(acc), esper & 7);
    group = W(HI(acc), rd8(event_parameters) >> 3);
    owned = rd8(espers_owned + group);
    wr8(espers_owned + group, owned | rd8(bit_table + bit));
    return next_command(acc, 2);
}

/*
 * @routine C0:ADD7 EventTakeEsper
 * WHAT IT DOES: Event command $87: takes an esper from the party, and off whoever wears it.
 * HOW: Clears its bit at $1A69, then empties the esper slot of each of the sixteen
 * characters that has it.
 * WAITS: no.
 * Entry: acc, whose high byte goes on; the esper in $EB, from $36 up.
 * Exit: what the event loop hands back.
 */
u16 EventTakeEsper(u16 acc)
{
    u8 esper = (u8)(rd8(event_parameters) - ESPER_BASE);
    struct r_a16_x16_y16 place;
    u16 character;
    u8 owned;

    wr8(event_parameters, esper);
    place = FieldSplitFlagNumber(W(HI(acc), esper));
    owned = rd8(espers_owned + place.y);
    wr8(espers_owned + place.y, owned & rd8(bit_clear_table + place.x));

    character = rd16(zero_word);
    do {
        u8 worn = rd8(character_step_healing_stat + 2 + character);

        if (worn == rd8(event_parameters)) {
            wr8(character_step_healing_stat + 2 + character, 0xFF);
        }
        character += CHARACTER_SIZE;
    } while (character != CHARACTERS_END);
    return next_command(0, 2);
}

/*
 * @routine C0:AE0D EventTeachSpell
 * WHAT IT DOES: Marks a spell as fully learned by a character. No command leads here.
 * HOW: 54 bytes for each character at $1A6E, one for each spell; $FF is learned.
 * WAITS: no.
 * Entry: acc, whose high byte is that of the spell's number (0); the character in $EB, the
 * spell in $EC. Exit: nothing.
 */
void EventTeachSpell(u16 acc)
{
    u16 spell;

    wr8(WRMPYA, rd8(event_parameters));
    wr8(WRMPYB, SPELLS_PER_CHARACTER);
    spell = W(HI(acc), rd8(event_parameters + 1));
    spell += rd16(RDMPYL);
    wr8(spells_known + spell, 0xFF);
    (void)next_command(0, 3);
}

/*
 * @routine C0:AFF8 EventTeachAllSwordSkills
 * WHAT IT DOES: Event command $8F: teaches all eight sword skills.
 * HOW: One bit for each at $1CF7.
 * WAITS: no.
 * Entry: acc goes on. Exit: what the event loop hands back.
 */
u16 EventTeachAllSwordSkills(u16 acc)
{
    wr8(sword_techniques_known, 0xFF);
    return next_command(acc, 1);
}

/*
 * @routine C0:B002 EventTeachLastBlitz
 * WHAT IT DOES: Event command $90: teaches the eighth and last blitz.
 * HOW: Sets the top bit of $1D28, which has one bit for each.
 * WAITS: no.
 * Entry: acc goes on. Exit: what the event loop hands back.
 */
u16 EventTeachLastBlitz(u16 acc)
{
    set8(blitzes_known, 0x80);
    return next_command(acc, 1);
}
