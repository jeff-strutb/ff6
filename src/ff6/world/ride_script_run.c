/* The world map's script for a vehicle: reading commands, moving, flags, jumps, pauses and the end. */
#include "ff6.h"

/*
 * The script's pointer is at $EA (24 bits) with an offset at $ED. $F0 is the command, $EF counts how
 * long it goes on. $E7 bit 0: a script runs; bit 2: the command goes on in the next frame. The end of
 * a script clears bit 1 along with bit 0.
 *
 * Every command ends in one of two ways: at WorldRideScriptNextCommand the next command follows at once, at
 * WorldRideScriptRest the script rests until the next frame.
 */
enum {
    SCRIPT_BANK = 0xCA,
    SCRIPT_RUNS = 0x03,
    SCRIPT_GOES_ON = 0x04
};

/* The byte or word at the script's place. */
static u8 script_byte(u16 at)
{
    return rd8(rd24(world_script_pointer) + at);
}

static u16 script_word(u16 at)
{
    return rd16(rd24(world_script_pointer) + at);
}

/* The flag a number means: its bit goes to $5C, its byte's offset is handed back. */
static u16 flag_place(u16 number, u16 bits)
{
    wr16(world_scratch_2, number);
    wr16(world_scratch_3, rd16(world_bit_masks + (number & 7)));
    return (u16)((number & bits) >> 3);
}

/* Counts a jump's conditions, puts the script's offset behind them, and hands back where they start. */
static u16 conditions_begin(void)
{
    u16 at;
    u16 bytes;

    wr8(world_scratch_1, (u8)((rd8(world_script_command) & 7) + 1));
    at = rd16(world_script_place);
    bytes = (u16)(((rd16(world_script_command) & 7) + 1) * 2);
    wr16(world_script_place, (u16)(bytes + rd16(world_script_place)));
    return at;
}

/* Is a condition met? Bit 15 set asks for the flag set, clear for the flag clear. */
static bool condition_met(u16 at)
{
    u16 flag_byte = flag_place(script_word(at), 0x7FFF);
    u8 flags;
    bool wants_set;

    wants_set = (rd8(world_scratch_2 + 1) & 0x80) != 0;
    flags = rd8(event_flags + flag_byte);
    flags &= rd8(world_scratch_3);
    return (flags != 0) == wants_set;
}

/* Goes on at the three-byte address at the script's place, which counts from CA:0000. */
static void script_jump(void)
{
    u16 at = rd16(world_script_place);

    wr8(world_scratch_long_1, script_byte(at));
    wr8(world_scratch_long_1 + 1, script_byte((u16)(at + 1)));
    wr8(world_script_pointer + 2, (u8)(script_byte((u16)(at + 2)) + SCRIPT_BANK));
    wr16(world_script_pointer, rd16(world_scratch_long_1));
    wr8(world_script_place, 0);
    wr8(world_script_place + 1, 0);
}

static void script_skip_address(void)
{
    wr16(world_script_place, (u16)(rd16(world_script_place) + 3));
}

/*
 * @routine EE:7084 WorldRideScriptStep
 * WHAT IT DOES: One frame of the world map's script.
 * HOW: A command that goes on is done again from the number kept at $F0; otherwise the next one is
 * read.
 * WAITS: as the commands do that play a scene.
 * Entry: the script's pointer at $EA and $ED. Exit: nothing.
 */
void WorldRideScriptStep(void)
{
    if ((rd8(world_party_state) & SCRIPT_GOES_ON) != 0) {
        WorldRideScriptDoCommand(rd8(world_script_command));
    } else {
        WorldRideScriptNextCommand();
    }
}

/*
 * @routine EE:7093 WorldRideScriptNextCommand
 * WHAT IT DOES: Reads the next command of the world map's script and does it.
 * HOW: Keeps the command's number at $F0, moves the offset at $ED on by one and goes on into the
 * jump through the table.
 * WAITS: as the commands do that play a scene.
 * Entry: the script's pointer at $EA and $ED. Exit: nothing.
 */
void WorldRideScriptNextCommand(void)
{
    u16 at = rd16(world_script_place);
    u8 command = script_byte(at);

    wr8(world_script_command, command);
    wr16(world_script_place, (u16)(at + 1));
    WorldRideScriptDoCommand(command);
}

/*
 * @routine EE:709C WorldRideScriptDoCommand
 * WHAT IT DOES: Does the command whose number is given.
 * HOW: Jumps through the table at EE:76FB, two bytes to a command.
 * WAITS: as the commands do that play a scene.
 * Entry: the command. Exit: nothing.
 */
void WorldRideScriptDoCommand(u8 command)
{
    WorldRideScriptCommandTable((u16)(command * 2));
}

/*
 * @routine EE:70A6 WorldRideScriptRest
 * WHAT IT DOES: Ends the script's work for this frame.
 * HOW: Only the way out: takes back the flags that the frame's step saved.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void WorldRideScriptRest(void)
{
}

/*
 * @routine EE:70A8 WorldRideScriptMoveVehicle
 * WHAT IT DOES: Commands 00 to 7F: presses the vehicle's buttons for some frames.
 * HOW: The byte after the command is the number of further frames. The command's bits become a
 * button word at $60, which the script's steering reads: bit 0 both L and R, so that a turn is sharp;
 * bit 1 B, slower; bit 2 A, faster; bits 3 to 6 right, left, down and up. The steering takes them up
 * in the same frame.
 * WAITS: no.
 * Entry: the command at $F0. Exit: nothing.
 */
void WorldRideScriptMoveVehicle(void)
{
    u8 left;

    if ((rd8(world_party_state) & SCRIPT_GOES_ON) == 0) {
        u16 at = rd16(world_script_place);

        wr8(world_script_count, script_byte(at));
        wr16(world_script_place, (u16)(at + 1));
        set8(world_party_state, SCRIPT_GOES_ON);
    }
    wr8(world_scratch_5, 0);
    wr8(world_scratch_5 + 1, 0);
    if ((rd8(world_script_command) & 0x01) != 0) {
        set8(world_scratch_5, 0x30);
    }
    if ((rd8(world_script_command) & 0x02) != 0) {
        set8(world_scratch_5 + 1, 0x80);
    }
    if ((rd8(world_script_command) & 0x04) != 0) {
        set8(world_scratch_5, 0x80);
    }
    set8(world_scratch_5 + 1, (rd8(world_script_command) >> 3) & 0x0F);

    left = rd8(world_script_count);
    if (left != 0) {
        wr8(world_script_count, (u8)(left - 1));
    } else {
        clear8(world_party_state, SCRIPT_GOES_ON);
    }
    WorldRideScriptRest();
}

/*
 * @routine EE:7107 WorldRideScriptJumpIfAny
 * WHAT IT DOES: Commands 80 to B7: jumps if any of one to eight conditions about event flags is met.
 * HOW: The low three bits of the command are the number of conditions less one. Each is a word: the
 * flag's number, and in bit 15 whether it must be set or clear. The three-byte address behind them
 * counts from CA:0000. The flag's bit comes from the table at EE:7CFA.
 * WAITS: no.
 * Entry: the command at $F0. Exit: nothing.
 */
void WorldRideScriptJumpIfAny(void)
{
    u16 at = conditions_begin();

    do {
        if (condition_met(at)) {
            script_jump();
            WorldRideScriptNextCommand();
            return;
        }
        at = (u16)(at + 2);
    } while (dec8(world_scratch_1) != 0);
    script_skip_address();
    WorldRideScriptNextCommand();
}

/*
 * @routine EE:7181 WorldRideScriptJumpIfAll
 * WHAT IT DOES: Commands B8 to BF: jumps if all of one to eight conditions about event flags are met.
 * HOW: Laid out like the commands that jump on any condition; the first one that is not met ends the
 * search and the script goes on behind the address.
 * WAITS: no.
 * Entry: the command at $F0. Exit: nothing.
 */
void WorldRideScriptJumpIfAll(void)
{
    u16 at = conditions_begin();

    do {
        if (!condition_met(at)) {
            script_skip_address();
            WorldRideScriptNextCommand();
            return;
        }
        at = (u16)(at + 2);
    } while (dec8(world_scratch_1) != 0);
    script_jump();
    WorldRideScriptNextCommand();
}

/* The flag named by the word at the script's place, which is passed over. */
static u16 script_flag(void)
{
    u16 at = rd16(world_script_place);
    u16 number = script_word(at);

    wr16(world_script_place, (u16)(at + 2));
    return flag_place(number, 0xFFFF);
}

/*
 * @routine EE:7292 WorldRideScriptFlagSet
 * WHAT IT DOES: Command C8: sets an event flag.
 * HOW: The word after the command is the flag's number; the bit comes from the table at EE:7CFA.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void WorldRideScriptFlagSet(void)
{
    u16 flag_byte = script_flag();
    u8 flags = rd8(event_flags + flag_byte);

    flags |= rd8(world_scratch_3);
    wr8(event_flags + flag_byte, flags);
    WorldRideScriptNextCommand();
}

/*
 * @routine EE:72BB WorldRideScriptFlagClear
 * WHAT IT DOES: Command C9: clears an event flag.
 * HOW: As the command that sets one, with the bit turned round at $5C first.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void WorldRideScriptFlagClear(void)
{
    u16 flag_byte = script_flag();
    u8 flags;

    wr8(world_scratch_3, rd8(world_scratch_3) ^ 0xFF);
    flags = rd8(event_flags + flag_byte);
    flags &= rd8(world_scratch_3);
    wr8(event_flags + flag_byte, flags);
    WorldRideScriptNextCommand();
}

/*
 * @routine EE:7473 WorldRideScriptWait
 * WHAT IT DOES: Command E0: rests for a while.
 * HOW: The byte after the command counts long steps: the first lasts 15 frames, each further one 4.
 * $F1 counts the frames of a step, $EF the steps. A length of 0 cannot be told from a command that
 * has not begun: the next frame takes the byte after it for the length.
 * WAITS: no; it is taken up again in each frame.
 * Entry: nothing. Exit: nothing.
 */
void WorldRideScriptWait(void)
{
    if (rd8(world_script_count) == 0) {
        u16 at = rd16(world_script_place);

        wr8(world_script_count, script_byte(at));
        wr16(world_script_place, (u16)(at + 1));
        wr8(world_next_map_flags, 0x0F);
        set8(world_party_state, SCRIPT_GOES_ON);
    }
    if (dec8(world_next_map_flags) == 0) {
        if (dec8(world_script_count) != 0) {
            wr8(world_next_map_flags, 4);
        } else {
            clear8(world_party_state, SCRIPT_GOES_ON);
        }
    }
    WorldRideScriptRest();
}

/*
 * @routine EE:75C8 WorldRideScriptEnd
 * WHAT IT DOES: Command FF: ends the script and gives the player the vehicle back.
 * HOW: Clears the two low bits of $E7, by which the frame's work knows that a script runs.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void WorldRideScriptEnd(void)
{
    clear8(world_party_state, SCRIPT_RUNS);
    WorldRideScriptRest();
}
