/*
 * event_flags.c: the event flags, which tell what has happened so far, and the
 * flags that battles keep: the commands that set and clear them.
 */
#include <string.h>

#include "data/field_events_tables.h"
#include "field/field_events.h"
#include "field/field_objects.h"
#include "input/pads.h"

/* The flag an ordinary flag command is for: each pair of commands has 256 of them. */
static unsigned named_flag(const u8 *operand)
{
    enum { FIRST = 0xD0, FLAGS_IN_BLOCK = 256 };

    return (event_script[event_place] - FIRST) / 2u * FLAGS_IN_BLOCK + operand[0];
}

/*
 * @routine C0:B593 EventFlagSet0xx
 * @routine C0:B5A7 EventFlagSet1xx
 * @routine C0:B5BB EventFlagSet2xx
 * @routine C0:B60B EventFlagSet3xx
 * @routine C0:B61F EventFlagSet4xx
 * @routine C0:B633 EventFlagSet5xx
 * @routine C0:B647 EventFlagSet6xx
 * WHAT IT DOES: Event commands 0xD0, 0xD2 and so on to 0xDC: set an event flag, each command one of the next 256.
 */
EventTurn EventFlagSet(const u8 *operand)
{
    event_flag_set(named_flag(operand), true);
    return EventNextCommand(2);
}

/*
 * @routine C0:B5CF EventFlagClear0xx
 * @routine C0:B5E3 EventFlagClear1xx
 * @routine C0:B5F7 EventFlagClear2xx
 * @routine C0:B65B EventFlagClear3xx
 * @routine C0:B66F EventFlagClear4xx
 * @routine C0:B683 EventFlagClear5xx
 * @routine C0:B697 EventFlagClear6xx
 * WHAT IT DOES: Event commands 0xD1, 0xD3 and so on to 0xDD: clear an event flag, each command one of the next 256.
 */
EventTurn EventFlagClear(const u8 *operand)
{
    event_flag_set(named_flag(operand), false);
    return EventNextCommand(2);
}

/*
 * @routine C0:B6AB EventBattleFlagSet
 * WHAT IT DOES: Event command 0xB8: sets one of the flags that battles keep.
 */
EventTurn EventBattleFlagSet(const u8 *operand)
{
    bit_put(game.battle_flags, operand[0], true);
    return EventNextCommand(2);
}

/*
 * @routine C0:B6BF EventBattleFlagClear
 * WHAT IT DOES: Event command 0xB9: clears one of the flags that battles keep.
 */
EventTurn EventBattleFlagClear(const u8 *operand)
{
    bit_put(game.battle_flags, operand[0], false);
    return EventNextCommand(2);
}

/* Event commands 0xE5 and 0xE6 of the bonus content: set and clear one of its own flags. */
EventTurn EventBonusFlagSet(const u8 *operand)
{
    bonus_flag_set(operand[0], true);
    return EventNextCommand(2);
}

EventTurn EventBonusFlagClear(const u8 *operand)
{
    bonus_flag_set(operand[0], false);
    return EventNextCommand(2);
}

/*
 * @routine C0:BA81 EventNoteLeaderAndButton
 * WHAT IT DOES: Puts where the party's leader looks, and whether the A button is down, among the event flags, where
 * scripts can ask for them.
 */
void EventNoteLeaderAndButton(void)
{
    enum { FACINGS = 4, FLAG_BUTTON = FLAG_LEADER_FACING + FACINGS };

    for (unsigned facing = 0; facing < FACINGS; facing++) {
        event_flag_set(FLAG_LEADER_FACING + facing, facing == leader_object()->facing);
    }
    event_flag_set(FLAG_BUTTON, (buttons.held & BUTTON_A) != 0);
}

/*
 * @routine C0:BB0C FieldClearEventFlags
 * WHAT IT DOES: Clears the event flags for a new game, all but those that say whether a map's object is there.
 */
void FieldClearEventFlags(void)
{
    memset(game.event_flags, 0, FLAG_OBJECTS / 8);
}

/*
 * @routine C0:BB18 FieldClearChestFlags
 * WHAT IT DOES: Clears the flags of the chests that have been opened, for a new game: the first 384 of the 512.
 */
void FieldClearChestFlags(void)
{
    enum { CHEST_BYTES = 48 };

    memset(game.chests, 0, CHEST_BYTES);
}
