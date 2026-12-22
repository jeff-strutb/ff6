/* The world map's scripts: event flags, and jumps that hang on them, on a button or on the way the party faces. */
#include "data/field_events_tables.h"
#include "input/pads.h"
#include "world/world_rides.h"

/* Goes on at the place in the script that comes next, or passes over it. */
static void jump_if(bool jumps)
{
    if (jumps) {
        world_script = script_place(&event_script[world_script]);
    } else {
        world_script += 3;
    }
}

/* Reads a jump's conditions, one to eight by the command's low three bits, and counts how many are met. Each is the
   number of an event flag, and above it whether the flag has to be set. */
static unsigned conditions_met(unsigned conditions)
{
    enum { FLAG_NUMBER = 0x7FFF, WANTS_SET = 0x8000 };
    unsigned met = 0;

    for (unsigned i = 0; i < conditions; i++) {
        u16 condition = WorldScriptTakeWord();

        if (event_flag(condition & FLAG_NUMBER) == ((condition & WANTS_SET) != 0)) {
            met++;
        }
    }
    return met;
}

static unsigned conditions_of(u8 command)
{
    return (command & 7u) + 1;
}

/*
 * @routine EE:7C06 WorldWalkScriptJumpIfAny
 * @routine EE:7107 WorldRideScriptJumpIfAny
 * WHAT IT DOES: Jumps in the script if any of one to eight event flags is as asked.
 */
void WorldScriptJumpIfAny(u8 command)
{
    jump_if(conditions_met(conditions_of(command)) != 0);
}

/*
 * @routine EE:7C80 WorldWalkScriptJumpIfAll
 * @routine EE:7181 WorldRideScriptJumpIfAll
 * WHAT IT DOES: Jumps in the script if all of one to eight event flags are as asked.
 */
void WorldScriptJumpIfAll(u8 command)
{
    unsigned conditions = conditions_of(command);

    jump_if(conditions_met(conditions) == conditions);
}

/*
 * @routine EE:7D46 WorldWalkScriptSetFlag
 * @routine EE:7292 WorldRideScriptFlagSet
 * WHAT IT DOES: Command C8: sets the event flag whose number follows.
 */
void WorldScriptSetFlag(void)
{
    event_flag_set(WorldScriptTakeWord(), true);
}

/*
 * @routine EE:7D6F WorldWalkScriptClearFlag
 * @routine EE:72BB WorldRideScriptFlagClear
 * WHAT IT DOES: Command C9: clears the event flag whose number follows.
 */
void WorldScriptClearFlag(void)
{
    event_flag_set(WorldScriptTakeWord(), false);
}

/*
 * @routine EE:7EA7 WorldWalkScriptJumpUnlessButton
 * WHAT IT DOES: Command D4: jumps in the script unless the A button has just been pressed.
 */
void WorldWalkScriptJumpUnlessButton(void)
{
    jump_if((buttons.pressed & BUTTON_A) == 0);
}

/*
 * @routine EE:7EDB WorldWalkScriptJumpUnlessFacing
 * WHAT IT DOES: Command D5: jumps in the script unless the party faces the way given.
 */
void WorldWalkScriptJumpUnlessFacing(void)
{
    u8 facing = WorldScriptTakeByte();

    jump_if(facing != world_party_facing);
}
