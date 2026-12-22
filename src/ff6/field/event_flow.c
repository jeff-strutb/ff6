/* Event commands that steer the script: loops, calls, jumps on event flags, choices and waits. */
#include "ff6.h"

/*
 * The interpreter keeps a stack in three places, three bytes for a level, with its depth
 * at $E8: where to return to ($0594), where the level's script began ($05F4), and how many
 * times it is still to run ($05C4). The arrays below are indexed by the depth itself, so
 * $05F1 is the beginning of the level that is running.
 */
enum { LEVEL = 3 };

enum { EVENT_BANK = 0xCA };

/* On to the command after this one; acc gives only its high byte. */
static u16 next_command(u16 acc, u8 length)
{
    return EventNextCommand(W(HI(acc), length));
}

/* The script goes back to where the running level began. Hands back the bank. */
static u8 back_to_level_start(u16 depth)
{
    u8 bank;

    wr8(event_pointer, rd8(event_level_begin + depth));
    wr8(event_pointer + 1, rd8(event_level_begin + 1 + depth));
    bank = rd8(event_level_begin + 2 + depth);
    wr8(event_pointer + 2, bank);
    return bank;
}

/* One level less. Hands back the new depth. */
static u16 drop_level(void)
{
    u16 depth = (u16)(rd16(event_stack_depth) - LEVEL);

    wr16(event_stack_depth, depth);
    return depth;
}

/* The script moves on by so many bytes. Hands back the bank. */
static u8 skip_bytes(u16 count)
{
    bool carry = false;
    u8 bank;

    wr16(event_pointer, add16(rd16(event_pointer), count, &carry));
    bank = add8(rd8(event_pointer + 2), 0, &carry);
    wr8(event_pointer + 2, bank);
    return bank;
}

/* The script goes on at the three-byte address in the command. Hands back the bank. */
static u8 jump_to_operand(u32 operand)
{
    u8 bank;

    wr16(event_pointer, rd16(operand));
    bank = (u8)(rd8(operand + 2) + EVENT_BANK);
    wr8(event_pointer + 2, bank);
    return bank;
}

/*
 * @routine C0:B138 EventLoopBegin
 * WHAT IT DOES: Event command $B0: begins a stretch of script that is run several times.
 * HOW: Opens a level that begins after this command and sets its count.
 * WAITS: no.
 * Entry: acc goes on; the count in $EB. Exit: what the event loop hands back.
 */
u16 EventLoopBegin(u16 acc)
{
    u16 depth = EventBeginLoop(2);
    u8 times = rd8(event_parameters);

    wr8(event_stack_repeats + depth, times);
    return EventRun(W(HI(acc), times));
}

/*
 * @routine C0:B145 EventLoopEnd
 * WHAT IT DOES: Event command $B1: ends a stretch that is run several times.
 * HOW: Counts the level down; while there is some left the script goes back to its
 * beginning, and after that the level is dropped and the script goes on.
 * WAITS: no.
 * Entry: acc goes on. Exit: what the event loop hands back.
 */
u16 EventLoopEnd(u16 acc)
{
    u16 depth = rd16(event_stack_depth);
    u8 left = (u8)(rd8(event_stack_repeats + depth) - 1);

    wr8(event_stack_repeats + depth, left);
    if (left != 0) {
        u8 bank = back_to_level_start(depth);

        return EventRun(W(HI(acc), bank));
    }
    (void)drop_level();
    return next_command(acc, 1);
}

/*
 * @routine C0:B16F EventLoopEndIfFlag
 * WHAT IT DOES: Event command $BC: ends a stretch that is run until an event flag is set.
 * HOW: With the flag clear the script goes back to the level's beginning; with it set the
 * level is dropped.
 * WAITS: no.
 * Entry: the flag's number in $EB and $EC.
 * Exit: what the event loop hands back.
 */
u16 EventLoopEndIfFlag(void)
{
    u8 number_high = rd8(event_parameters + 1);
    struct r_a16_x16_y16 flag = FieldSplitFlagNumber(W(number_high, rd8(event_parameters)));
    u8 flags = rd8(event_flags + flag.y);

    if ((flags & rd8(bit_table + flag.x)) == 0) {
        u8 bank = back_to_level_start(rd16(event_stack_depth));

        return EventRun(W(HI(flag.a), bank));
    }
    (void)drop_level();
    return next_command(flag.a, 3);
}

/*
 * @routine C0:B1A1 EventCall
 * WHAT IT DOES: Event command $B2: calls another piece of script.
 * HOW: The command is four bytes long; the rest is the common part.
 * WAITS: no.
 * Entry: acc goes on; the address at $EB. Exit: what the event loop hands back.
 */
u16 EventCall(u16 acc)
{
    return EventCallAfter(W(HI(acc), 4));
}

/* The place a call returns to: so many bytes past the command. */
static void note_return(u16 depth, u8 length)
{
    bool carry = false;

    wr8(event_stack_return + depth, add8(length, rd8(event_pointer), &carry));
    wr8(event_stack_return + 1 + depth, add8(rd8(event_pointer + 1), 0, &carry));
    wr8(event_stack_return + 2 + depth, add8(rd8(event_pointer + 2), 0, &carry));
}

/* The script goes to a called piece, which is noted as the level's beginning: first the
   word of its address, then its bank, counted from $CA. */
static void enter_script(u16 depth, u32 address)
{
    u8 part = rd8(address);

    wr8(event_pointer, part);
    wr8(event_stack_begin + depth, part);
    part = rd8(address + 1);
    wr8(event_pointer + 1, part);
    wr8(event_stack_begin + 1 + depth, part);
}

static void enter_bank(u16 depth, u8 number)
{
    u8 bank = (u8)(number + EVENT_BANK);

    wr8(event_pointer + 2, bank);
    wr8(event_stack_begin + 2 + depth, bank);
}

/*
 * @routine C0:B1A3 EventCallAfter
 * WHAT IT DOES: Calls a piece of script that is to return a given number of bytes further on.
 * HOW: Opens a level with that return address, the called address as its beginning and a
 * count of one.
 * WAITS: no.
 * Entry: acc, its low byte the length of the calling command, its high byte going on;
 * the address at $EB, its bank counted from $CA.
 * Exit: what the event loop hands back.
 */
u16 EventCallAfter(u16 acc)
{
    u16 depth = rd16(event_stack_depth);

    note_return(depth, LO(acc));
    enter_script(depth, event_parameters);
    enter_bank(depth, rd8(event_parameters + 2));
    depth += LEVEL;
    wr16(event_stack_depth, depth);
    wr8(event_stack_repeats + depth, 1);
    return EventRun(W(HI(acc), 1));
}

/*
 * @routine C0:B1DF EventCallTimes
 * WHAT IT DOES: Event command $B3: calls another piece of script and has it run several times.
 * HOW: As a call, with the count from the command.
 * WAITS: no.
 * Entry: acc goes on; the count in $EB, the address at $EC.
 * Exit: what the event loop hands back.
 */
u16 EventCallTimes(u16 acc)
{
    u16 depth = rd16(event_stack_depth);
    u8 times;

    note_return(depth, 5);
    enter_script(depth, event_parameters + 1);
    enter_bank(depth, rd8(event_parameters + 3));
    depth += LEVEL;
    wr16(event_stack_depth, depth);
    times = rd8(event_parameters);
    wr8(event_stack_repeats + depth, times);
    return EventRun(W(HI(acc), times));
}

/*
 * @routine C0:B21D EventWaitFrames
 * WHAT IT DOES: Event command $B4: the script rests for a number of frames.
 * HOW: Sets the count at $E3, which the event loop takes down by one each frame.
 * WAITS: no.
 * Entry: acc goes on; the frames in $EB. Exit: what the event loop hands back.
 */
u16 EventWaitFrames(u16 acc)
{
    wr16(event_pause, W(HI(acc), rd8(event_parameters)));
    return next_command(acc, 2);
}

/*
 * @routine C0:B227 EventWaitQuarters
 * WHAT IT DOES: Event command $B5: the script rests for a number of quarter seconds.
 * HOW: Fifteen frames for each, by the hardware multiplier.
 * WAITS: no.
 * Entry: acc goes on; the quarters in $EB. Exit: what the event loop hands back.
 */
u16 EventWaitQuarters(u16 acc)
{
    wr8(WRMPYA, rd8(event_parameters));
    wr8(WRMPYB, 15);
    wr16(event_pause, rd16(RDMPYL));
    return next_command(acc, 2);
}

/*
 * @routine C0:B23F EventWait15
 * WHAT IT DOES: Event command $91: the script rests for 15 frames.
 * HOW: Sets the count at $E3.
 * WAITS: no.
 * Entry: acc goes on. Exit: what the event loop hands back.
 */
u16 EventWait15(u16 acc)
{
    wr16(event_pause, 15);
    return next_command(acc, 1);
}

/*
 * @routine C0:B249 EventWait30
 * WHAT IT DOES: Event command $92: the script rests for 30 frames.
 * HOW: Sets the count at $E3.
 * WAITS: no.
 * Entry: acc goes on. Exit: what the event loop hands back.
 */
u16 EventWait30(u16 acc)
{
    wr16(event_pause, 30);
    return next_command(acc, 1);
}

/*
 * @routine C0:B253 EventWait45
 * WHAT IT DOES: Event command $93: the script rests for 45 frames.
 * HOW: Sets the count at $E3.
 * WAITS: no.
 * Entry: acc goes on. Exit: what the event loop hands back.
 */
u16 EventWait45(u16 acc)
{
    wr16(event_pause, 45);
    return next_command(acc, 1);
}

/*
 * @routine C0:B25D EventWait60
 * WHAT IT DOES: Event command $94: the script rests for 60 frames.
 * HOW: Sets the count at $E3.
 * WAITS: no.
 * Entry: acc goes on. Exit: what the event loop hands back.
 */
u16 EventWait60(u16 acc)
{
    wr16(event_pause, 60);
    return next_command(acc, 1);
}

/*
 * @routine C0:B267 EventWait120
 * WHAT IT DOES: Event command $95: the script rests for 120 frames.
 * HOW: Sets the count at $E3.
 * WAITS: no.
 * Entry: acc goes on. Exit: what the event loop hands back.
 */
u16 EventWait120(u16 acc)
{
    wr16(event_pause, 120);
    return next_command(acc, 1);
}

/*
 * @routine C0:B271 EventJumpByChance
 * WHAT IT DOES: Event command $BD: jumps half of the time.
 * HOW: A random byte under $80 passes the command by; the rest jump.
 * WAITS: no.
 * Entry: acc goes on; the address at $EB. Exit: what the event loop hands back.
 */
u16 EventJumpByChance(u16 acc)
{
    u8 bank;

    if (FieldRandom(acc) < 0x80) {
        bank = skip_bytes(4);
        return EventRun(bank);
    }
    bank = jump_to_operand(event_parameters);
    return EventRun(W(HI(acc), bank));
}

/*
 * @routine C0:B299 EventJumpIfBattleFlagClear
 * WHAT IT DOES: Event command $B7: jumps if one of the flags that battles keep is clear.
 * HOW: The flags are bits at $1DC9.
 * WAITS: no.
 * Entry: acc, whose high byte goes on; the flag in $EB, the address at $EC.
 * Exit: what the event loop hands back.
 */
u16 EventJumpIfBattleFlagClear(u16 acc)
{
    struct r_a16_x16_y16 flag = FieldSplitFlagNumber(W(HI(acc), rd8(event_parameters)));
    u8 flags = rd8(battle_flags + flag.y);
    u8 bank;

    if ((flags & rd8(bit_table + flag.x)) != 0) {
        bank = skip_bytes(5);
        return EventRun(bank);
    }
    bank = jump_to_operand(event_parameters + 1);
    return EventRun(W(HI(flag.a), bank));
}

/* A condition is an event flag's number with the state it is to have in the top bit. */
static bool condition_holds(u16 condition)
{
    struct r_a16_z flag;

    if (condition & 0x8000) {
        flag = FieldTestEventFlag(condition & 0x7FFF);
        return !flag.z;
    }
    flag = FieldTestEventFlag(condition);
    return flag.z;
}

/* Jumps to the address that stands behind a command's conditions, at the offset in $20. */
static u16 jump_behind_conditions(void)
{
    u16 place = rd16(field_scratch_4);
    u8 bank;

    wr16(field_scratch_pointer, rd16(rd24(event_pointer) + place));
    place += 2;
    bank = (u8)(rd8(rd24(event_pointer) + place) + EVENT_BANK);
    wr8(event_pointer + 2, bank);
    wr16(event_pointer, rd16(field_scratch_pointer));
    return EventRun(bank);
}

/* The command's length up to its address, from its number: one byte and two for each condition. */
static void find_conditions_end(u16 acc, u8 one_less_than_first)
{
    u8 conditions = (u8)(rd8(event_command) - one_less_than_first);

    wr16(field_scratch_4, W(HI(acc), (conditions << 1) + 1));
    wr16(field_scratch_3, 1);
}

/*
 * @routine C0:B2C8 EventJumpIfAny
 * WHAT IT DOES: Event commands $C0 to $C7: jump if any of one to eight event flags is as asked.
 * HOW: The number of conditions is in the command's own number. Goes through them until
 * one holds. $1E is the offset of the condition, $20 that of the address behind them.
 * WAITS: no.
 * Entry: acc, whose high byte goes on; the command in $EA. Exit: what the event loop hands back.
 */
u16 EventJumpIfAny(u16 acc)
{
    u16 place;

    find_conditions_end(acc, 0xBF);
    do {
        place = rd16(field_scratch_3);
        if (condition_holds(rd16(rd24(event_pointer) + place))) {
            return jump_behind_conditions();
        }
        place = (u16)(rd16(field_scratch_3) + 2);
        wr16(field_scratch_3, place);
    } while (place != rd16(field_scratch_4));

    (void)skip_bytes((u16)(place + 3));
    return EventRun(0);
}

/*
 * @routine C0:B32D EventJumpIfAll
 * WHAT IT DOES: Event commands $C8 to $CF: jump if all of one to eight event flags are as asked.
 * HOW: As the commands before them, but the first condition that does not hold passes the
 * command by.
 * WAITS: no.
 * Entry: acc, whose high byte goes on; the command in $EA. Exit: what the event loop hands back.
 */
u16 EventJumpIfAll(u16 acc)
{
    u16 place;

    find_conditions_end(acc, 0xC7);
    do {
        place = rd16(field_scratch_3);
        if (!condition_holds(rd16(rd24(event_pointer) + place))) {
            (void)skip_bytes((u16)(rd16(field_scratch_4) + 3));
            return EventRun(0);
        }
        place = (u16)(rd16(field_scratch_3) + 2);
        wr16(field_scratch_3, place);
    } while (place != rd16(field_scratch_4));
    return jump_behind_conditions();
}

/*
 * @routine C0:B6D3 EventJumpByAnswer
 * WHAT IT DOES: Event command $B6: jumps to a place that depends on what the player answered.
 * HOW: Behind the command stands one three-byte address for each answer; $056E is the
 * answer, which is then forgotten.
 * WAITS: no.
 * Entry: acc, whose high byte goes on. Exit: what the event loop hands back.
 */
u16 EventJumpByAnswer(u16 acc)
{
    u8 twice = (u8)(rd8(dialog_answer) << 1);
    u16 place = W(HI(acc), twice + rd8(dialog_answer) + 1);
    u8 bank;

    wr8(field_scratch_3, rd8(rd24(event_pointer) + place));
    place++;
    wr8(field_scratch_3 + 1, rd8(rd24(event_pointer) + place));
    place++;
    bank = (u8)(rd8(rd24(event_pointer) + place) + EVENT_BANK);
    wr8(event_pointer + 2, bank);
    wr16(event_pointer, rd16(field_scratch_3));
    wr8(dialog_answer, 0);
    return EventRun(W(HI(acc), bank));
}

/* The place a call by case returns to: behind the list, whose length is the word at $1E. */
static void note_return_behind_list(u16 depth)
{
    bool carry = false;
    u8 part = rd8(field_scratch_3);

    wr8(event_stack_return + depth, add8(part, rd8(event_pointer), &carry));
    part = rd8(event_pointer + 1);
    wr8(event_stack_return + 1 + depth, add8(part, rd8(field_scratch_3 + 1), &carry));
    wr8(event_stack_return + 2 + depth, add8(rd8(event_pointer + 2), 0, &carry));
}

/*
 * @routine C0:B6F7 EventCallByCase
 * WHAT IT DOES: Event command $BE: calls the first of several pieces of script whose case is met.
 * HOW: Behind the count stand three bytes for each case: a script address whose top four
 * bits are the case, 0 to 15. The cases are event flags $1A0 to $1AF, the word at $1EB4
 * that the commands which ask about the party fill in. If none is set the script goes on
 * behind the list; if one is, that is where the call returns to. A count of 0 is not
 * meant to happen: the list is read before its end is looked for.
 * WAITS: no.
 * Entry: acc, whose high byte goes on; the count in $EB. Exit: what the event loop hands back.
 */
u16 EventCallByCase(u16 acc)
{
    enum { FIRST_CASE_FLAG = 0x1A0 };
    u8 twice = (u8)(rd8(event_parameters) << 1);
    u16 place = 2;
    u16 met = acc;
    bool carry = false;
    u16 script;

    wr8(field_scratch_3, (u8)(twice + rd8(event_parameters) + 2));
    wr8(field_scratch_3 + 1, 0);
    do {
        u8 last;

        wr8(field_scratch_pointer, rd8(rd24(event_pointer) + place));
        place++;
        wr8(field_scratch_pointer + 1, rd8(rd24(event_pointer) + place));
        place++;
        last = rd8(rd24(event_pointer) + place);
        wr8(field_scratch_pointer + 2, last);
        place++;
        met = FieldTestEventFlag_a16((u16)(W(HI(met), last >> 4) + FIRST_CASE_FLAG));
        if (LO(met) != 0) {
            u16 depth = rd16(event_stack_depth);

            note_return_behind_list(depth);
            enter_script(depth, field_scratch_pointer);
            enter_bank(depth, rd8(field_scratch_pointer + 2) & 0x03);
            depth += LEVEL;
            wr16(event_stack_depth, depth);
            wr8(event_stack_repeats + depth, 1);
            return EventRun(W(HI(met), 1));
        }
    } while (place != rd16(field_scratch_3));

    script = rd16(event_pointer);
    wr16(event_pointer, add16(script, rd16(field_scratch_3), &carry));
    wr8(event_pointer + 2, add8(rd8(event_pointer + 2), 0, &carry));
    return EventRun(0);
}

/*
 * @routine C0:B8D2 EventRestFrame
 * WHAT IT DOES: Event commands $FB and $FD: do nothing but end the event's turn for this frame.
 * HOW: Moves on by one byte and does not go back to the loop.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EventRestFrame(void)
{
    EventPassCommand(1);
}

/*
 * @routine C0:B8D7 EventReturn
 * WHAT IT DOES: Event command $FE: ends a piece of script.
 * HOW: Counts the level down and runs it again if it is to run more often. If not, the
 * script goes on where the level says. When that was the last level the event is over,
 * and the party's leader is controlled again the way it was before.
 * WAITS: no.
 * Entry: acc goes on. Exit: what the event loop hands back.
 */
u16 EventReturn(u16 acc)
{
    u16 depth = rd16(event_stack_depth);
    u8 left = (u8)(rd8(event_stack_repeats + depth) - 1);
    u8 last;

    wr8(event_stack_repeats + depth, left);
    if (left != 0) {
        last = back_to_level_start(depth);
        return EventRun(W(HI(acc), last));
    }
    depth = drop_level();
    wr8(event_pointer, rd8(event_stack_return + depth));
    wr8(event_pointer + 1, rd8(event_stack_return + 1 + depth));
    last = rd8(event_stack_return + 2 + depth);
    wr8(event_pointer + 2, last);
    if (depth == rd16(zero_word)) {
        u16 leader = rd16(leader_object);

        last = rd8(object_movement_kept + leader);
        wr8(object_movement + leader, last);
    }
    return EventRun(W(HI(acc), last));
}

/*
 * @routine C0:B91A EventStay
 * WHAT IT DOES: Event command $FF, and every number that has no command: ends the event's
 * turn without moving on.
 * HOW: Returns. The idle script at CA:0000 is where the interpreter stands when no event runs.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EventStay(void)
{
}
