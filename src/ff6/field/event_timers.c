/* The four timers that events set: commands, the count down, and what they set off. */
#include "ff6.h"

/* Six bytes for each timer: flags, the frames left (a word), and the script to run at
   the end (three bytes, the bank counted from $CA). */
enum { TIMER_SIZE = 6, TIMERS_END = 4 * TIMER_SIZE };

enum {
    TIMER_STOPS_ELSEWHERE = 0x80,   /* does not count in menus and battles */
    TIMER_ENDS_BATTLE = 0x20,       /* at zero, tells the battle or menu to stop */
    TIMER_SHOWN = 0x10,
    TIMER_NUMBER = 0x0C,
    TIMER_SCRIPT_BANK = 0x03
};

enum { EVENT_BANK = 0xCA };

static const u32 timer_flags[4] = { timer_1_flags, timer_2_flags, timer_3_flags, timer_4_flags };
static const u32 timer_frames[4] = { timer_1_frames, timer_2_frames, timer_3_frames, timer_4_frames };

/*
 * @routine C0:B0E0 EventStartTimer
 * WHAT IT DOES: Event command $A0: starts one of the four timers.
 * HOW: The operands are the frames (a word) and a script address whose third byte also
 * holds the timer's flags and, in bits 2 and 3, its number.
 * WAITS: no.
 * Entry: acc, whose high byte goes on; the operands at $EB. Exit: what the event loop hands back.
 */
u16 EventStartTimer(u16 acc)
{
    u8 four_times = rd8(event_parameters + 4) & TIMER_NUMBER;
    u16 timer;
    u8 flags;

    wr8(field_scratch_1, four_times);
    timer = W(HI(acc), (four_times >> 1) + rd8(field_scratch_1));
    wr8(timer_1_frames + timer, rd8(event_parameters));
    wr8(timer_1_frames + 1 + timer, rd8(event_parameters + 1));
    wr8(timer_script + timer, rd8(event_parameters + 2));
    wr8(timer_script + 1 + timer, rd8(event_parameters + 3));
    flags = rd8(event_parameters + 4);
    wr8(timer_1_flags + timer, flags);
    wr8(timer_script + 2 + timer, flags & TIMER_SCRIPT_BANK);
    return EventNextCommand(W(HI(acc), 6));
}

/*
 * @routine C0:B10E EventStopTimer
 * WHAT IT DOES: Event command $A1: stops a timer and forgets its script.
 * HOW: Clears its six bytes.
 * WAITS: no.
 * Entry: acc, whose high byte goes on; the timer's number in $EB.
 * Exit: what the event loop hands back.
 */
u16 EventStopTimer(u16 acc)
{
    u8 twice = (u8)(rd8(event_parameters) << 1);
    u16 timer;

    wr8(field_scratch_1, twice);
    timer = W(HI(acc), (twice << 1) + rd8(field_scratch_1));
    wr8(timer_1_flags + timer, 0);
    wr8(timer_1_frames + timer, 0);
    wr8(timer_1_frames + 1 + timer, 0);
    wr8(timer_script + timer, 0);
    wr8(timer_script + 1 + timer, 0);
    wr8(timer_script + 2 + timer, 0);
    return EventNextCommand(2);
}

/*
 * @routine C0:BB24 FieldTimersElsewhere
 * WHAT IT DOES: Counts the timers down while a menu or a battle runs, once a frame.
 * HOW: Called from those programs' interrupts, so it saves everything and sets its own
 * data bank. Bit 6 of $1DD1 says that the first timer is to be shown, bit 5 that a timer
 * with the flag for it has run out. A timer with its top flag set stands still here.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void FieldTimersElsewhere(void)
{
    enum { SHOW_TIMER = 0x40, TIME_IS_UP = 0x20 };
    int i;

    clear8(timer_messages, SHOW_TIMER | TIME_IS_UP);
    if (rd8(timer_1_flags) & TIMER_SHOWN) {
        set8(timer_messages, SHOW_TIMER);
    }
    for (i = 0; i < 4; i++) {
        u16 frames;

        if (rd8(timer_flags[i]) & TIMER_STOPS_ELSEWHERE) {
            continue;
        }
        frames = rd16(timer_frames[i]);
        if (frames != 0) {
            wr16(timer_frames[i], (u16)(frames - 1));
        } else if (rd8(timer_flags[i]) & TIMER_ENDS_BATTLE) {
            set8(timer_messages, TIME_IS_UP);
        }
    }
}

/*
 * @routine C0:BBCC FieldTimersCount
 * WHAT IT DOES: Counts the four timers down by a frame while the party is on a map.
 * HOW: A timer at zero stays there.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void FieldTimersCount(void)
{
    int i;

    for (i = 0; i < 4; i++) {
        u16 frames = rd16(timer_frames[i]);

        if (frames != 0) {
            wr16(timer_frames[i], (u16)(frames - 1));
        }
    }
}

/* Whether the event interpreter is idle and the party's leader stands square on a tile. */
static bool party_can_be_stopped(void)
{
    u16 leader;

    if (rd16(event_pointer) != 0 || rd8(event_pointer + 2) != EVENT_BANK) {
        return false;
    }
    leader = rd16(leader_object);
    return (rd8(object_x + leader) & 0x0F) == 0 && (rd8(object_y + leader) & 0x0F) == 0;
}

/*
 * @routine C0:BBF1 FieldTimerStartEvent
 * WHAT IT DOES: Starts the script of a timer that has run out.
 * HOW: Goes through the timers for the first at zero that has a script. It has to wait
 * for another frame if an event is running or the leader is between two tiles. The
 * interpreter's stack is set up with one level, whose return is to CA:0000, the idle
 * script. The object being worked on ($DA, not the leader's offset at $0803) is put
 * under the script's control, with the way it was controlled kept beside it. The timer's
 * script is forgotten, so it runs once.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void FieldTimerStartEvent(void)
{
    u16 timer = rd16(zero_word);

    do {
        if (rd16(timer_1_frames + timer) == 0
            && (rd16(timer_script + timer) != 0 || rd8(timer_script + 2 + timer) != 0)
            && party_can_be_stopped()) {
            u16 script = rd16(timer_script + timer);
            u16 object;
            u8 bank;

            wr16(event_pointer, script);
            wr16(event_stack_begin, script);
            bank = (u8)(rd8(timer_script + 2 + timer) + EVENT_BANK);
            wr8(event_pointer + 2, bank);
            wr8(event_stack_begin + 2, bank);
            wr16(event_stack_return, 0x0000);
            wr8(event_stack_return + 2, EVENT_BANK);
            wr8(event_stack_repeats + 3, 1);
            wr16(event_stack_depth, 3);
            object = rd16(current_object);
            wr8(object_movement_kept + object, rd8(object_movement + object));
            wr8(object_movement + object, 4);
            wr8(timer_script + timer, 0);
            wr8(timer_script + 1 + timer, 0);
            wr8(timer_script + 2 + timer, 0);
            (void)MapNameCloseWindow(0);
            return;
        }
        timer += TIMER_SIZE;
    } while (timer != TIMERS_END);
}
