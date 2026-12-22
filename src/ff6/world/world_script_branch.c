/* The world map's script on foot: event flags, and jumps that hang on them, a button or the facing. */
#include "ff6.h"

enum { SCRIPT_BANK = 0xCA, TARGET_SIZE = 3 };

static u8 script_byte(u16 place)
{
    return rd8(rd24(world_script_pointer) + place);
}

static u16 script_word(u16 place)
{
    return rd16(rd24(world_script_pointer) + place);
}

/* Goes to the three-byte address at the script's place. first_bank is added to its bank. */
static void take_jump(u8 first_bank)
{
    u16 place = rd16(world_script_place);

    wr8(world_scratch_long_1, script_byte(place));
    wr8(world_scratch_long_1 + 1, script_byte((u16)(place + 1)));
    wr8(world_script_pointer + 2, (u8)(script_byte((u16)(place + 2)) + first_bank));
    wr16(world_script_pointer, rd16(world_scratch_long_1));
    wr8(world_script_place, 0);
    wr8(world_script_place + 1, 0);
}

static void skip_jump(void)
{
    wr16(world_script_place, (u16)(rd16(world_script_place) + TARGET_SIZE));
}

/* Sets the count of conditions in $58 and moves the script's place behind them, to the
   jump's address. Hands back where the first condition is. */
static u16 begin_conditions(void)
{
    u16 first = rd16(world_script_place);
    u16 size;

    wr8(world_scratch_1, (u8)((rd8(world_script_command) & 0x07) + 1));
    size = (u16)(((rd16(world_script_command) & 0x0007) + 1) * 2);
    wr16(world_script_place, (u16)(first + size));
    return first;
}

/* One condition: a flag's number, with the top bit set when the flag has to be on and
   clear when it has to be off. Tells whether it is met. */
static bool condition_met(u16 place)
{
    u16 condition = script_word(place);
    bool wanted, on;
    u16 flag_byte;
    u8 flags;

    wr16(world_scratch_2, condition);
    wr16(world_scratch_3, rd16(world_bit_masks + (condition & 0x0007)));
    flag_byte = (u16)((rd16(world_scratch_2) & 0x7FFF) >> 3);
    wanted = (rd8(world_scratch_2 + 1) & 0x80) != 0;
    flags = rd8(event_flags + flag_byte);
    on = (flags & rd8(world_scratch_3)) != 0;
    return on == wanted;
}

/*
 * @routine EE:7C06 WorldWalkScriptJumpIfAny
 * WHAT IT DOES: Commands $AC to $B7: jumps in the script if any of one to eight event
 * flags is as asked.
 * HOW: The command's low three bits are the number of conditions less one. Each is a word:
 * the flag's number, top bit set for a flag that must be on. The three bytes after them
 * are where to go, counted from CA:0000. The first condition met jumps; if none is, the
 * address is passed over.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void WorldWalkScriptJumpIfAny(void)
{
    u16 place = begin_conditions();

    do {
        if (condition_met(place)) {
            take_jump(SCRIPT_BANK);
            WorldWalkScriptNext();
            return;
        }
        place += 2;
    } while (dec8(world_scratch_1) != 0);

    skip_jump();
    WorldWalkScriptNext();
}

/*
 * @routine EE:7C80 WorldWalkScriptJumpIfAll
 * WHAT IT DOES: Commands $B8 to $BF: jumps in the script if all of one to eight event flags
 * are as asked.
 * HOW: Laid out like WorldWalkScriptJumpIfAny. The first condition not met passes over the
 * address and ends the search.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void WorldWalkScriptJumpIfAll(void)
{
    u16 place = begin_conditions();

    do {
        if (!condition_met(place)) {
            skip_jump();
            WorldWalkScriptNext();
            return;
        }
        place += 2;
    } while (dec8(world_scratch_1) != 0);

    take_jump(SCRIPT_BANK);
    WorldWalkScriptNext();
}

/* Takes a flag's number from the script. Its bit goes to $5C; its byte is handed back. */
static u16 take_flag(void)
{
    u16 place = rd16(world_script_place);
    u16 flag = script_word(place);

    wr16(world_script_place, (u16)(place + 2));
    wr16(world_scratch_2, flag);
    wr16(world_scratch_3, rd16(world_bit_masks + (flag & 0x0007)));
    return (u16)(rd16(world_scratch_2) >> 3);
}

/*
 * @routine EE:7D46 WorldWalkScriptSetFlag
 * WHAT IT DOES: Command $C8: turns an event flag on.
 * HOW: The word after the command is the flag's number: its low three bits the bit, the
 * rest the byte from $1E80.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void WorldWalkScriptSetFlag(void)
{
    u16 flag_byte = take_flag();
    u8 flags = rd8(event_flags + flag_byte);

    wr8(event_flags + flag_byte, flags | rd8(world_scratch_3));
    WorldWalkScriptNext();
}

/*
 * @routine EE:7D6F WorldWalkScriptClearFlag
 * WHAT IT DOES: Command $C9: turns an event flag off.
 * HOW: As WorldWalkScriptSetFlag, with the bit turned round in $5C first.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void WorldWalkScriptClearFlag(void)
{
    u16 flag_byte = take_flag();
    u8 flags;

    wr8(world_scratch_3, rd8(world_scratch_3) ^ 0xFF);
    flags = rd8(event_flags + flag_byte);
    wr8(event_flags + flag_byte, flags & rd8(world_scratch_3));
    WorldWalkScriptNext();
}

/*
 * @routine EE:7EA7 WorldWalkScriptJumpUnlessButton
 * WHAT IT DOES: Command $D4: jumps in the script unless a button is held.
 * HOW: The button is the top bit of $08, which is A if $08 is laid out as the pad's own
 * low byte. The address is three bytes, counted from CA:0000.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void WorldWalkScriptJumpUnlessButton(void)
{
    if (rd8(world_buttons_new) & 0x80) {
        skip_jump();
    } else {
        take_jump(SCRIPT_BANK);
    }
    WorldWalkScriptNext();
}

/*
 * @routine EE:7EDB WorldWalkScriptJumpUnlessFacing
 * WHAT IT DOES: Command $D5: jumps in the script unless the party faces the way given.
 * HOW: A byte for the facing (0 up, 1 right, 2 down, 3 left), then the address. Unlike the
 * other jumps this one does not add $CA to the bank, so the address must be a whole one;
 * that looks like an oversight of the original.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void WorldWalkScriptJumpUnlessFacing(void)
{
    u16 place = rd16(world_script_place);
    u8 facing = script_byte(place);

    wr16(world_script_place, (u16)(place + 1));
    if (facing == rd8(world_party_facing)) {
        skip_jump();
    } else {
        take_jump(0);
    }
    WorldWalkScriptNext();
}
