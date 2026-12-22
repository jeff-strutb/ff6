/* Event commands that ask something and leave the answer in the case word, and the
   script's own numbers. The case word at $1EB4 is also event flags $1A0 to $1AF. */
#include "ff6.h"

enum {
    OBJECT_SIZE = 0x29,
    HALF_THE_CHARACTERS = 8,
    CHARACTERS = 16
};

/* In the first byte of an object, and in its copy at $1850. */
enum {
    MEMBER_OF_PARTY = 0x07,     /* which party, 0 none */
    MEMBER_ORDER = 0x18,        /* the place in the party, 0 to 3 */
    MEMBER_EXISTS = 0x40
};

enum character_test {
    IN_ANY_PARTY,
    IN_THIS_PARTY,
    EXISTS
};

/* On to the command after this one; acc gives only its high byte. */
static u16 next_command(u16 acc, u8 length)
{
    return EventNextCommand(W(HI(acc), length));
}

static bool passes(u8 member, enum character_test test)
{
    switch (test) {
    case IN_ANY_PARTY:
        return (member & MEMBER_OF_PARTY) != 0;
    case IN_THIS_PARTY:
        return (member & MEMBER_OF_PARTY) == rd8(party_number);
    default:
        return (member & MEMBER_EXISTS) != 0;
    }
}

/* One bit in a byte of the case word for each of eight characters that passes. */
static void mark_eight(u32 first_object, u32 case_byte, enum character_test test)
{
    u16 bit = rd16(zero_word);
    u16 object = bit;

    do {
        if (passes(rd8(first_object + object), test)) {
            u8 cases = rd8(case_byte);

            wr8(case_byte, cases | rd8(bit_table + bit));
        }
        object += OBJECT_SIZE;
        bit++;
    } while (bit != HALF_THE_CHARACTERS);
}

/* The case word gets one bit for each of the sixteen characters that passes. */
static void mark_characters(enum character_test test)
{
    wr8(event_case_word, 0);
    wr8(event_case_word + 1, 0);
    mark_eight(object_flags, event_case_word, test);
    mark_eight(object_flags_second_eight, event_case_word + 1, test);
}

/*
 * @routine C0:B39E EventAskWhichParty
 * WHAT IT DOES: Event command $E4: makes the number of the party in play the case.
 * HOW: Shifts a bit up as often as $1A6D says, and clears the word's high byte.
 * WAITS: no.
 * Entry: nothing. Exit: what the event loop hands back.
 */
u16 EventAskWhichParty(void)
{
    u16 shifts;
    u8 bit = 1;

    wr8(event_case_word + 1, 0);
    shifts = (u8)(rd8(party_number) + 1);
    while (--shifts != 0) {
        bit = (u8)(bit << 1);
    }
    wr8(event_case_word, bit);
    return next_command(0, 1);
}

/*
 * @routine C0:B3B7 EventAskWhoIsInParties
 * WHAT IT DOES: Event command $E3: marks in the case word the characters that are in any party.
 * HOW: Looks at the party number in the objects of the sixteen characters, eight for each byte.
 * WAITS: no.
 * Entry: nothing. Exit: what the event loop hands back.
 */
u16 EventAskWhoIsInParties(void)
{
    mark_characters(IN_ANY_PARTY);
    return next_command(0, 1);
}

/*
 * @routine C0:B40B EventAskWhoIsHere
 * WHAT IT DOES: Event command $DE: marks in the case word the characters of the party in play.
 * HOW: Compares the party number in each character's object with the one at $1A6D.
 * WAITS: no.
 * Entry: nothing. Exit: what the event loop hands back.
 */
u16 EventAskWhoIsHere(void)
{
    mark_characters(IN_THIS_PARTY);
    return next_command(0, 1);
}

/*
 * @routine C0:B465 EventAskWhoExists
 * WHAT IT DOES: Event command $DF: marks in the case word the characters that have been made.
 * HOW: Looks at bit 6 of each character's object.
 * WAITS: no.
 * Entry: nothing. Exit: what the event loop hands back.
 */
u16 EventAskWhoExists(void)
{
    mark_characters(EXISTS);
    return next_command(0, 1);
}

/*
 * @routine C0:B4B9 EventAskWhoLeads
 * WHAT IT DOES: Event command $E2: marks in the case word the character at the head of the party.
 * HOW: Of the characters in the party in play, finds the one with the lowest place, and
 * takes its bit from a table of words. With nobody in the party $1E is used as it was
 * found (an original slip).
 * WAITS: no.
 * Entry: nothing. Exit: what the event loop hands back.
 */
u16 EventAskWhoLeads(void)
{
    enum { NO_ORDER_YET = 0x20 };
    u16 character;
    u16 leader;

    wr8(field_scratch_1, NO_ORDER_YET);
    character = rd16(zero_word);
    do {
        u8 party = rd8(character_flags + character) & MEMBER_OF_PARTY;

        if (party == rd8(party_number)) {
            u8 order = rd8(character_flags + character) & MEMBER_ORDER;

            if (order < rd8(field_scratch_1)) {
                wr8(field_scratch_1, order);
                wr16(field_scratch_3, character);
            }
        }
        character++;
    } while (character != CHARACTERS);

    leader = rd16(field_scratch_3);
    wr16(event_case_word, rd16(bit_word_table + (u16)(leader << 1)));
    return next_command(0, 1);
}

/*
 * @routine C0:B513 EventAskFirstRoster
 * WHAT IT DOES: Event command $E0: makes the first of the two rosters kept among the event
 * flags the case word.
 * HOW: Copies the word at $1EDC, which is event flags $2E0 to $2EF, one for each character.
 * WAITS: no.
 * Entry: acc goes on. Exit: what the event loop hands back.
 */
u16 EventAskFirstRoster(u16 acc)
{
    wr16(event_case_word, rd16(event_roster_first));
    return next_command(acc, 1);
}

/*
 * @routine C0:B51E EventAskSecondRoster
 * WHAT IT DOES: Event command $E1: makes the second of the two rosters kept among the
 * event flags the case word.
 * HOW: Copies the word at $1EDE, event flags $2F0 to $2FF: the characters whose levels
 * count when a new one's level is set.
 * WAITS: no.
 * Entry: acc goes on. Exit: what the event loop hands back.
 */
u16 EventAskSecondRoster(u16 acc)
{
    wr16(event_case_word, rd16(event_roster_second));
    return next_command(acc, 1);
}

/* The offset of the script number that $EB names. */
static u16 script_number(u16 acc)
{
    return W(HI(acc), rd8(event_parameters) << 1);
}

/*
 * @routine C0:B529 EventNumberSet
 * WHAT IT DOES: Event command $E8: sets one of the script's numbers.
 * HOW: They are words at $1FC2.
 * WAITS: no.
 * Entry: acc, whose high byte goes on; which number in $EB, the value in $EC.
 * Exit: what the event loop hands back.
 */
u16 EventNumberSet(u16 acc)
{
    u16 number = script_number(acc);

    wr16(event_numbers + number, rd16(event_parameters + 1));
    return next_command(0, 4);
}

/*
 * @routine C0:B53C EventNumberAdd
 * WHAT IT DOES: Event command $E9: adds to one of the script's numbers.
 * HOW: A sum over 65535 becomes the word at $0002, which is always $FFFF.
 * WAITS: no.
 * Entry: acc, whose high byte goes on; which number in $EB, the addend in $EC.
 * Exit: what the event loop hands back.
 */
u16 EventNumberAdd(u16 acc)
{
    u16 number = script_number(acc);
    u16 value = rd16(event_numbers + number);
    bool carry = false;

    value = add16(value, rd16(event_parameters + 1), &carry);
    if (carry) {
        value = rd16(all_ones_word);
    }
    wr16(event_numbers + number, value);
    return next_command(0, 4);
}

/*
 * @routine C0:B556 EventNumberSubtract
 * WHAT IT DOES: Event command $EA: takes from one of the script's numbers.
 * HOW: A difference below zero becomes zero.
 * WAITS: no.
 * Entry: acc, whose high byte goes on; which number in $EB, what to take in $EC.
 * Exit: what the event loop hands back.
 */
u16 EventNumberSubtract(u16 acc)
{
    u16 number = script_number(acc);
    u16 value = rd16(event_numbers + number);
    bool no_borrow = true;

    value = sub16(value, rd16(event_parameters + 1), &no_borrow);
    if (!no_borrow) {
        value = rd16(zero_word);
    }
    wr16(event_numbers + number, value);
    return next_command(0, 4);
}

/*
 * @routine C0:B571 EventNumberCompare
 * WHAT IT DOES: Event command $EB: compares one of the script's numbers with a value.
 * HOW: The case is 0 if they are the same, 1 if the number is more, 2 if it is less.
 * WAITS: no.
 * Entry: acc, whose high byte goes on; which number in $EB, the value in $EC.
 * Exit: what the event loop hands back.
 */
u16 EventNumberCompare(u16 acc)
{
    enum { CASE_SAME = 0x01, CASE_MORE = 0x02, CASE_LESS = 0x04 };
    u16 number = script_number(acc);
    u16 value = rd16(event_numbers + number);
    u16 other = rd16(event_parameters + 1);
    u8 answer;

    if (value < other) {
        answer = CASE_LESS;
    } else if (value == other) {
        answer = CASE_SAME;
    } else {
        answer = CASE_MORE;
    }
    wr8(event_case_word, answer);
    wr8(event_case_word + 1, 0);
    return next_command(acc, 4);
}
