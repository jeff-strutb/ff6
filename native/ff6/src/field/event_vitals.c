/* event_vitals.c: event commands for a character's condition: states, hit points and magic points. */
#include "data/field_events_tables.h"
#include "field/field_events.h"

/* The character a command names, or NULL when there is none. */
static Character *named_character(u8 named)
{
    u8 number = EventCharacterOffset(named);

    return number < CHARACTERS ? &game.characters[number] : NULL;
}

/*
 * @routine C0:AE2D EventClearStatus
 * WHAT IT DOES: Event command 0x88: takes states off a character: those whose bits are clear in the operand.
 */
EventTurn EventClearStatus(const u8 *operand)
{
    Character *character = named_character(operand[0]);

    if (character != NULL) {
        character->states &= operand[1];
        character->states_more &= operand[2];
    }
    return EventNextCommand(4);
}

/*
 * @routine C0:AE47 EventSetStatus
 * WHAT IT DOES: Event command 0x89: gives a character states.
 */
EventTurn EventSetStatus(const u8 *operand)
{
    Character *character = named_character(operand[0]);

    if (character != NULL) {
        character->states |= operand[1];
        character->states_more |= operand[2];
    }
    return EventNextCommand(4);
}

/*
 * @routine C0:AE61 EventToggleStatus
 * WHAT IT DOES: Event command 0x8A: turns a character's states on or off.
 */
EventTurn EventToggleStatus(const u8 *operand)
{
    Character *character = named_character(operand[0]);

    if (character != NULL) {
        character->states ^= operand[1];
        character->states_more ^= operand[2];
    }
    return EventNextCommand(4);
}

/* The second operand byte of the commands for points. */
enum { CHANGE_IS_LOSS = 0x80, CHANGE_AMOUNT = 0x7F, CHANGE_TO_FULL = 0x7F, CHANGE_TO_NONE = 0xFD };

static u16 with_bonus(u16 most, MostBonus bonus)
{
    switch (bonus) {
    case MOST_AND_QUARTER:
        return (u16)(most + most / 4);
    case MOST_AND_HALF:
        return (u16)(most + most / 2);
    case MOST_AND_EIGHTH:
        return (u16)(most + most / 8);
    case MOST_PLAIN:
        break;
    }
    return most;
}

static u16 no_more_than(u32 points, u16 most)
{
    return points < most ? (u16)points : most;
}

/*
 * @routine C0:AEE8 FieldFindMostHitPoints
 * WHAT IT DOES: Works out a character's most hit points with what the things worn add, 9999 at the most.
 */
u16 FieldFindMostHitPoints(const Character *who)
{
    return no_more_than(with_bonus(who->hp_most, who->hp_bonus), 9999);
}

/*
 * @routine C0:AE7B EventChangeHitPoints
 * WHAT IT DOES: Event command 0x8B: gives a character hit points, fills them up, or takes some.
 * HOW: A loss never kills: at least 1 is left, unless there were none to begin with.
 */
EventTurn EventChangeHitPoints(const u8 *operand)
{
    Character *character = named_character(operand[0]);
    u8 change = operand[1] & CHANGE_AMOUNT;

    if (character != NULL) {
        u16 most = FieldFindMostHitPoints(character);

        if (change == CHANGE_TO_FULL) {
            character->hp = most;
        } else if (!(operand[1] & CHANGE_IS_LOSS)) {
            character->hp = no_more_than((u32)character->hp + event_hp_amounts[change], most);
        } else if (character->hp > event_hp_amounts[change]) {
            character->hp -= event_hp_amounts[change];
        } else if (character->hp != 0) {
            character->hp = 1;
        }
    }
    return EventNextCommand(3);
}

/*
 * @routine C0:AFA3 FieldFindMostMagicPoints
 * WHAT IT DOES: Works out a character's most magic points with what the things worn add, 999 at the most.
 */
static u16 FieldFindMostMagicPoints(const Character *who)
{
    return no_more_than(with_bonus(who->mp_most, who->mp_bonus), 999);
}

/*
 * @routine C0:AF3E EventChangeMagicPoints
 * WHAT IT DOES: Event command 0x8C: fills up a character's magic points.
 * HOW: The command also has amounts to give or take, as for hit points, but they are all nothing. Kefka's story has one
 * more, which leaves him none.
 */
EventTurn EventChangeMagicPoints(const u8 *operand)
{
    Character *character = named_character(operand[0]);

    if (character != NULL && (operand[1] & CHANGE_AMOUNT) == CHANGE_TO_FULL) {
        character->mp = FieldFindMostMagicPoints(character);
    } else if (character != NULL && operand[1] == CHANGE_TO_NONE) {
        character->mp = 0;
    }
    return EventNextCommand(3);
}
