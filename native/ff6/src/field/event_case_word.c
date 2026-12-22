/*
 * event_case_word.c: event commands that ask something, whose answers are sixteen
 * event flags from FLAG_ANSWERS on, one for each case, and the script's own numbers.
 */
#include "data/field_events_tables.h"
#include "field/field_events.h"
#include "field/field_objects.h"

/* The command is over, with these cases for its answer. */
static EventTurn answer(u16 cases, u32 length)
{
    event_flags_word_set(FLAG_ANSWERS, cases);
    return EventNextCommand(length);
}

/*
 * @routine C0:B39E EventAskWhichParty
 * WHAT IT DOES: Event command 0xE4: makes the number of the party in play the case.
 */
EventTurn EventAskWhichParty(const u8 *operand)
{
    (void)operand;
    return answer((u16)(1u << game.party), 1);
}

/*
 * @routine C0:B3B7 EventAskWhoIsInParties
 * WHAT IT DOES: Event command 0xE3: a case for each character that is in any party.
 */
EventTurn EventAskWhoIsInParties(const u8 *operand)
{
    u16 cases = 0;

    (void)operand;
    for (unsigned n = 0; n < CHARACTERS; n++) {
        if (objects[n].state.party != 0) {
            cases |= (u16)(1u << n);
        }
    }
    return answer(cases, 1);
}

/*
 * @routine C0:B40B EventAskWhoIsHere
 * WHAT IT DOES: Event command 0xDE: a case for each character of the party in play.
 */
EventTurn EventAskWhoIsHere(const u8 *operand)
{
    u16 cases = 0;

    (void)operand;
    for (unsigned n = 0; n < CHARACTERS; n++) {
        if (objects[n].state.party == game.party) {
            cases |= (u16)(1u << n);
        }
    }
    return answer(cases, 1);
}

/*
 * @routine C0:B465 EventAskWhoExists
 * WHAT IT DOES: Event command 0xDF: a case for each character that has been made.
 */
EventTurn EventAskWhoExists(const u8 *operand)
{
    u16 cases = 0;

    (void)operand;
    for (unsigned n = 0; n < CHARACTERS; n++) {
        if (objects[n].state.present) {
            cases |= (u16)(1u << n);
        }
    }
    return answer(cases, 1);
}

/*
 * @routine C0:B4B9 EventAskWhoLeads
 * WHAT IT DOES: Event command 0xE2: a case for the character at the head of the party in play: of its members the one
 * with the lowest place.
 */
EventTurn EventAskWhoLeads(const u8 *operand)
{
    unsigned lowest = PARTY_PLACES;
    u16 cases = 0;

    (void)operand;
    for (unsigned n = 0; n < CHARACTERS; n++) {
        const CharacterPlace *place = &game.places[n];

        if (place->party == game.party && place->slot < lowest) {
            lowest = place->slot;
            cases = (u16)(1u << n);
        }
    }
    return answer(cases, 1);
}

/*
 * @routine C0:B513 EventAskFirstRoster
 * WHAT IT DOES: Event command 0xE0: a case for each character who can be had.
 */
EventTurn EventAskFirstRoster(const u8 *operand)
{
    (void)operand;
    return answer(event_flags_word(FLAG_ROSTER), 1);
}

/*
 * @routine C0:B51E EventAskSecondRoster
 * WHAT IT DOES: Event command 0xE1: a case for each character whose level counts when a new one's is set.
 */
EventTurn EventAskSecondRoster(const u8 *operand)
{
    (void)operand;
    return answer(event_flags_word(FLAG_ROSTER_LEVEL), 1);
}

/*
 * @routine C0:B529 EventNumberSet
 * WHAT IT DOES: Event command 0xE8: sets one of the script's numbers.
 */
EventTurn EventNumberSet(const u8 *operand)
{
    game.event_numbers[operand[0]] = script_word(operand + 1);
    return EventNextCommand(4);
}

/*
 * @routine C0:B53C EventNumberAdd
 * WHAT IT DOES: Event command 0xE9: adds to one of the script's numbers, to 65535 at the most.
 */
EventTurn EventNumberAdd(const u8 *operand)
{
    u16 *number = &game.event_numbers[operand[0]];
    u32 sum = (u32)*number + script_word(operand + 1);

    *number = sum > UINT16_MAX ? UINT16_MAX : (u16)sum;
    return EventNextCommand(4);
}

/*
 * @routine C0:B556 EventNumberSubtract
 * WHAT IT DOES: Event command 0xEA: takes from one of the script's numbers, to 0 at the least.
 */
EventTurn EventNumberSubtract(const u8 *operand)
{
    u16 *number = &game.event_numbers[operand[0]];
    u16 amount = script_word(operand + 1);

    *number = *number > amount ? (u16)(*number - amount) : 0;
    return EventNextCommand(4);
}

/*
 * @routine C0:B571 EventNumberCompare
 * WHAT IT DOES: Event command 0xEB: compares one of the script's numbers with a value: case 0 if they are the same, 1
 * if the number is more, 2 if it is less.
 */
EventTurn EventNumberCompare(const u8 *operand)
{
    enum { SAME = 1 << 0, MORE = 1 << 1, LESS = 1 << 2 };
    u16 number = game.event_numbers[operand[0]];
    u16 value = script_word(operand + 1);

    if (number == value) {
        return answer(SAME, 4);
    }
    return answer(number > value ? MORE : LESS, 4);
}
