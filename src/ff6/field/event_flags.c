/* The event flags: 1792 bits from $1E80 up that tell what has happened so far, and the
   bits that battles keep. Commands that set and clear them, and the ways to ask. */
#include "ff6.h"

enum {
    EVENT_FLAG_BYTES = 0x60,    /* what a new game clears: flags $000 to $2FF */
    CHEST_FLAG_BYTES = 0x30
};

/* Sets the flag that $EB names in a block of 256, and moves the script on. */
static u16 set_flag(u32 flags, u16 acc)
{
    struct r_a16_x16_y16 flag = FieldSplitFlagNumber(W(HI(acc), rd8(event_parameters)));
    u8 eight = rd8(flags + flag.y);

    wr8(flags + flag.y, eight | rd8(bit_table + flag.x));
    return EventNextCommand(W(HI(flag.a), 2));
}

/* Clears the flag that $EB names in a block of 256, and moves the script on. */
static u16 clear_flag(u32 flags, u16 acc)
{
    struct r_a16_x16_y16 flag = FieldSplitFlagNumber(W(HI(acc), rd8(event_parameters)));
    u8 eight = rd8(flags + flag.y);

    wr8(flags + flag.y, eight & rd8(bit_clear_table + flag.x));
    return EventNextCommand(W(HI(flag.a), 2));
}

/* Asks for a flag: its bit where it stands in its byte, or 0. */
static u8 flag_bit(u32 flags, u16 number)
{
    struct r_a16_x16_y16 flag = FieldSplitFlagNumber(number);
    u8 eight = rd8(flags + flag.y);

    return eight & rd8(bit_table + flag.x);
}

/*
 * @routine C0:B593 EventFlagSet0xx
 * WHAT IT DOES: Event command $D0: sets one of the event flags $000 to $0FF.
 * HOW: One bit at $1E80.
 * WAITS: no.
 * Entry: acc, whose high byte goes on; the flag's low byte in $EB. Exit: what the event loop hands back.
 */
u16 EventFlagSet0xx(u16 acc)
{
    return set_flag(event_flags, acc);
}

/*
 * @routine C0:B5A7 EventFlagSet1xx
 * WHAT IT DOES: Event command $D2: sets one of the event flags $100 to $1FF.
 * HOW: One bit at $1EA0.
 * WAITS: no.
 * Entry: acc, whose high byte goes on; the flag's low byte in $EB. Exit: what the event loop hands back.
 */
u16 EventFlagSet1xx(u16 acc)
{
    return set_flag(event_flags + 32, acc);
}

/*
 * @routine C0:B5BB EventFlagSet2xx
 * WHAT IT DOES: Event command $D4: sets one of the event flags $200 to $2FF.
 * HOW: One bit at $1EC0.
 * WAITS: no.
 * Entry: acc, whose high byte goes on; the flag's low byte in $EB. Exit: what the event loop hands back.
 */
u16 EventFlagSet2xx(u16 acc)
{
    return set_flag(event_flags + 64, acc);
}

/*
 * @routine C0:B60B EventFlagSet3xx
 * WHAT IT DOES: Event command $D6: sets one of the event flags $300 to $3FF.
 * HOW: One bit at $1EE0.
 * WAITS: no.
 * Entry: acc, whose high byte goes on; the flag's low byte in $EB. Exit: what the event loop hands back.
 */
u16 EventFlagSet3xx(u16 acc)
{
    return set_flag(object_shown_flags, acc);
}

/*
 * @routine C0:B61F EventFlagSet4xx
 * WHAT IT DOES: Event command $D8: sets one of the event flags $400 to $4FF.
 * HOW: One bit at $1F00.
 * WAITS: no.
 * Entry: acc, whose high byte goes on; the flag's low byte in $EB. Exit: what the event loop hands back.
 */
u16 EventFlagSet4xx(u16 acc)
{
    return set_flag(object_shown_flags + 32, acc);
}

/*
 * @routine C0:B633 EventFlagSet5xx
 * WHAT IT DOES: Event command $DA: sets one of the event flags $500 to $5FF.
 * HOW: One bit at $1F20.
 * WAITS: no.
 * Entry: acc, whose high byte goes on; the flag's low byte in $EB. Exit: what the event loop hands back.
 */
u16 EventFlagSet5xx(u16 acc)
{
    return set_flag(object_shown_flags + 64, acc);
}

/*
 * @routine C0:B647 EventFlagSet6xx
 * WHAT IT DOES: Event command $DC: sets one of the event flags $600 to $6FF.
 * HOW: One bit at $1F40.
 * WAITS: no.
 * Entry: acc, whose high byte goes on; the flag's low byte in $EB. Exit: what the event loop hands back.
 */
u16 EventFlagSet6xx(u16 acc)
{
    return set_flag(object_shown_flags + 96, acc);
}

/*
 * @routine C0:B5CF EventFlagClear0xx
 * WHAT IT DOES: Event command $D1: clears one of the event flags $000 to $0FF.
 * HOW: One bit at $1E80.
 * WAITS: no.
 * Entry: acc, whose high byte goes on; the flag's low byte in $EB. Exit: what the event loop hands back.
 */
u16 EventFlagClear0xx(u16 acc)
{
    return clear_flag(event_flags, acc);
}

/*
 * @routine C0:B5E3 EventFlagClear1xx
 * WHAT IT DOES: Event command $D3: clears one of the event flags $100 to $1FF.
 * HOW: One bit at $1EA0.
 * WAITS: no.
 * Entry: acc, whose high byte goes on; the flag's low byte in $EB. Exit: what the event loop hands back.
 */
u16 EventFlagClear1xx(u16 acc)
{
    return clear_flag(event_flags + 32, acc);
}

/*
 * @routine C0:B5F7 EventFlagClear2xx
 * WHAT IT DOES: Event command $D5: clears one of the event flags $200 to $2FF.
 * HOW: One bit at $1EC0.
 * WAITS: no.
 * Entry: acc, whose high byte goes on; the flag's low byte in $EB. Exit: what the event loop hands back.
 */
u16 EventFlagClear2xx(u16 acc)
{
    return clear_flag(event_flags + 64, acc);
}

/*
 * @routine C0:B65B EventFlagClear3xx
 * WHAT IT DOES: Event command $D7: clears one of the event flags $300 to $3FF.
 * HOW: One bit at $1EE0.
 * WAITS: no.
 * Entry: acc, whose high byte goes on; the flag's low byte in $EB. Exit: what the event loop hands back.
 */
u16 EventFlagClear3xx(u16 acc)
{
    return clear_flag(object_shown_flags, acc);
}

/*
 * @routine C0:B66F EventFlagClear4xx
 * WHAT IT DOES: Event command $D9: clears one of the event flags $400 to $4FF.
 * HOW: One bit at $1F00.
 * WAITS: no.
 * Entry: acc, whose high byte goes on; the flag's low byte in $EB. Exit: what the event loop hands back.
 */
u16 EventFlagClear4xx(u16 acc)
{
    return clear_flag(object_shown_flags + 32, acc);
}

/*
 * @routine C0:B683 EventFlagClear5xx
 * WHAT IT DOES: Event command $DB: clears one of the event flags $500 to $5FF.
 * HOW: One bit at $1F20.
 * WAITS: no.
 * Entry: acc, whose high byte goes on; the flag's low byte in $EB. Exit: what the event loop hands back.
 */
u16 EventFlagClear5xx(u16 acc)
{
    return clear_flag(object_shown_flags + 64, acc);
}

/*
 * @routine C0:B697 EventFlagClear6xx
 * WHAT IT DOES: Event command $DD: clears one of the event flags $600 to $6FF.
 * HOW: One bit at $1F40.
 * WAITS: no.
 * Entry: acc, whose high byte goes on; the flag's low byte in $EB. Exit: what the event loop hands back.
 */
u16 EventFlagClear6xx(u16 acc)
{
    return clear_flag(object_shown_flags + 96, acc);
}

/*
 * @routine C0:B6AB EventBattleFlagSet
 * WHAT IT DOES: Event command $B8: sets one of the flags that battles keep.
 * HOW: One bit at $1DC9.
 * WAITS: no.
 * Entry: acc, whose high byte goes on; the flag's low byte in $EB. Exit: what the event loop hands back.
 */
u16 EventBattleFlagSet(u16 acc)
{
    return set_flag(battle_flags, acc);
}

/*
 * @routine C0:B6BF EventBattleFlagClear
 * WHAT IT DOES: Event command $B9: clears one of the flags that battles keep.
 * HOW: One bit at $1DC9.
 * WAITS: no.
 * Entry: acc, whose high byte goes on; the flag's low byte in $EB. Exit: what the event loop hands back.
 */
u16 EventBattleFlagClear(u16 acc)
{
    return clear_flag(battle_flags, acc);
}

/*
 * @routine C0:BA81 EventNoteLeaderAndButton
 * WHAT IT DOES: Puts where the party's leader looks, and whether the A button is down, among
 * the event flags, where scripts can ask for them.
 * HOW: Event flags $1B0 to $1B3 are the four ways to look, of which one is set, and $1B4 is
 * the button. The event loop calls this before each command.
 * WAITS: no.
 * Entry: acc, whose high byte is that of the table's index (0). Exit: nothing.
 */
void EventNoteLeaderAndButton(u16 acc)
{
    enum { BUTTON_FLAG = 0x10 };
    u16 leader = rd16(leader_object);
    u16 facing = W(HI(acc), rd8(object_facing + leader));
    u8 flags = rd8(event_leader_flags) & 0xF0;

    wr8(event_leader_flags, flags | rd8(bit_table + facing));
    if (rd8(pad_pressed_low) & 0x80) {
        set8(event_leader_flags, BUTTON_FLAG);
    } else {
        clear8(event_leader_flags, BUTTON_FLAG);
    }
}

/* The flag's bit in the low byte; the high byte is what splitting the number leaves. */
static u16 event_flag(u16 number)
{
    struct r_a16_x16_y16 flag = FieldSplitFlagNumber(number);
    u8 eight = rd8(event_flags + flag.y);

    return W(HI(flag.a), eight & rd8(bit_table + flag.x));
}

/*
 * @routine C0:BAAB FieldTestEventFlag
 * WHAT IT DOES: Asks for an event flag, any of them by its whole number.
 * HOW: The number's low three bits pick the bit, the rest the byte from $1E80 up. It makes no
 * difference if the accumulator comes in with 16 bits: the routine that splits the number
 * leaves it at 8, so one byte of flags is read either way.
 * WAITS: no.
 * Entry: number, the flag. Exit: a, the flag's bit where it stands in its byte, or 0; z, true
 * if the flag is clear. The other width hands back a alone.
 */
struct r_a16_z FieldTestEventFlag(u16 number)
{
    struct r_a16_z answer;

    answer.a = event_flag(number);
    answer.z = LO(answer.a) == 0;
    return answer;
}

u16 FieldTestEventFlag_a16(u16 number)
{
    return event_flag(number);
}

/*
 * @routine C0:BAB6 FieldTestEventFlagFrom100
 * WHAT IT DOES: Asks for an event flag counted from $100. Nothing calls it.
 * HOW: Leaves the flag's bit in the accumulator, for a caller that is not there.
 * WAITS: no.
 * Entry: number, the flag less $100. Exit: nothing.
 */
void FieldTestEventFlagFrom100(u16 number)
{
    (void)flag_bit(event_flags + 32, number);
}

/*
 * @routine C0:BAC1 FieldTestEventFlagFrom300
 * WHAT IT DOES: Asks for an event flag counted from $300, the ones that say whether an
 * object is on its map.
 * HOW: One bit at $1EE0.
 * WAITS: no.
 * Entry: number, the flag less $300. Exit: its bit where it stands in its byte, or 0.
 */
u8 FieldTestEventFlagFrom300(u16 number)
{
    return flag_bit(object_shown_flags, number);
}

/*
 * @routine C0:BACC FieldTestEventFlagFrom400
 * WHAT IT DOES: Asks for an event flag counted from $400. Nothing calls it.
 * HOW: Leaves the flag's bit in the accumulator, for a caller that is not there.
 * WAITS: no.
 * Entry: number, the flag less $400. Exit: nothing.
 */
void FieldTestEventFlagFrom400(u16 number)
{
    (void)flag_bit(object_shown_flags + 32, number);
}

/*
 * @routine C0:BAD7 FieldTestEventFlagFrom500
 * WHAT IT DOES: Asks for an event flag counted from $500. Nothing calls it.
 * HOW: Leaves the flag's bit in the accumulator, for a caller that is not there.
 * WAITS: no.
 * Entry: number, the flag less $500. Exit: nothing.
 */
void FieldTestEventFlagFrom500(u16 number)
{
    (void)flag_bit(object_shown_flags + 64, number);
}

/*
 * @routine C0:BAE2 FieldTestEventFlagFrom600
 * WHAT IT DOES: Asks for an event flag counted from $600. Nothing calls it.
 * HOW: Leaves the flag's bit in the accumulator, for a caller that is not there.
 * WAITS: no.
 * Entry: number, the flag less $600. Exit: nothing.
 */
void FieldTestEventFlagFrom600(u16 number)
{
    (void)flag_bit(object_shown_flags + 96, number);
}

/*
 * @routine C0:BAED FieldSplitFlagNumber
 * WHAT IT DOES: Finds where a flag is: which byte of its block, and which bit of that.
 * HOW: Splits the number at its third bit. The bit goes into the tables of masks at
 * C0:BAFC (the bit alone) and C0:BB04 (all but the bit).
 * WAITS: no.
 * Entry: number, the flag. Exit: x and a, the bit's number; y, the byte's.
 */
struct r_a16_x16_y16 FieldSplitFlagNumber(u16 number)
{
    struct r_a16_x16_y16 place;

    place.y = number >> 3;
    place.x = number & 7;
    place.a = place.x;
    return place;
}

/*
 * @routine C0:BB0C FieldClearEventFlags
 * WHAT IT DOES: Clears the event flags $000 to $2FF for a new game.
 * HOW: 96 bytes from $1E80.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void FieldClearEventFlags(void)
{
    u16 i = rd16(zero_word);

    do {
        wr8(event_flags + i, 0);
        i++;
    } while (i != EVENT_FLAG_BYTES);
}

/*
 * @routine C0:BB18 FieldClearChestFlags
 * WHAT IT DOES: Clears the flags of the chests that have been opened, for a new game.
 * HOW: 48 bytes from $1E40.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void FieldClearChestFlags(void)
{
    u16 i = rd16(zero_word);

    do {
        wr8(chest_flags + i, 0);
        i++;
    } while (i != CHEST_FLAG_BYTES);
}
