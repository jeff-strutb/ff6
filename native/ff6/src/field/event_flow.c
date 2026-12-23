/* event_flow.c: event commands that steer the script: loops, calls, jumps on event flags, choices and waits. */
#include "data/field_events_tables.h"
#include "field/field_events.h"
#include "field/field_frame.h"
#include "field/field_objects.h"

/* The script goes on elsewhere. */
static EventTurn jump_to(u32 place)
{
    event_place = place;
    return EVENT_GOES_ON;
}

static EventLevel *running_level(void)
{
    return &event_levels[event_depth - 1];
}

/* Counts the running level down and starts it again if it is to run more often. */
static bool runs_again(void)
{
    EventLevel *level = running_level();

    level->runs_left--;
    if (level->runs_left == 0) {
        return false;
    }
    event_place = level->begin;
    return true;
}

/*
 * @routine C0:B1A3 EventCallAfter
 * WHAT IT DOES: Calls a piece of script, to run a number of times and then return to a given place.
 */
void event_call(u32 script, u32 return_to, u8 runs)
{
    event_levels[event_depth] = (EventLevel){ .return_to = return_to, .begin = script, .runs_left = runs };
    event_depth++;
    event_place = script;
}

void event_start(u32 script)
{
    event_depth = 0;
    event_call(script, NO_SCRIPT, 1);
}

void event_call_entrance(u32 script)
{
    event_call(SCRIPT_ENTRANCE_OVER, event_place, 1);
    event_call(script, SCRIPT_ENTRANCE_OVER, 1);
}

/*
 * @routine C0:B138 EventLoopBegin
 * @routine C0:9B82 EventBeginLoop
 * WHAT IT DOES: Event command 0xB0: begins a stretch of script that is run several times.
 * HOW: Opens a level that begins after this command and sets its count.
 */
EventTurn EventLoopBegin(const u8 *operand)
{
    event_place += 2;
    event_levels[event_depth].begin = event_place;
    event_levels[event_depth].runs_left = operand[0];
    event_depth++;
    return EVENT_GOES_ON;
}

/*
 * @routine C0:B145 EventLoopEnd
 * WHAT IT DOES: Event command 0xB1: ends a stretch that is run several times.
 * HOW: While there is some of the count left the script goes back to the level's beginning; after that the level is
 * dropped and the script goes on.
 */
EventTurn EventLoopEnd(const u8 *operand)
{
    (void)operand;
    if (runs_again()) {
        return EVENT_GOES_ON;
    }
    event_depth--;
    return EventNextCommand(1);
}

/* A flag as scripts ask for it: one of the bonus content's own has another bit in its number. */
static bool asked_flag(u16 number)
{
    enum { BONUS_FLAG = 0x4000 };

    return number & BONUS_FLAG ? bonus_flag(number & ~BONUS_FLAG) : event_flag(number);
}

/*
 * @routine C0:B16F EventLoopEndIfFlag
 * WHAT IT DOES: Event command 0xBC: ends a stretch that is run until an event flag is set.
 */
EventTurn EventLoopEndIfFlag(const u8 *operand)
{
    if (!asked_flag(script_word(operand))) {
        return jump_to(running_level()->begin);
    }
    event_depth--;
    return EventNextCommand(3);
}

/*
 * @routine C0:B1A1 EventCall
 * WHAT IT DOES: Event command 0xB2: calls another piece of script.
 */
EventTurn EventCall(const u8 *operand)
{
    event_call(script_place(operand), event_place + 4, 1);
    return EVENT_GOES_ON;
}

/*
 * @routine C0:B1DF EventCallTimes
 * WHAT IT DOES: Event command 0xB3: calls another piece of script and has it run several times.
 */
EventTurn EventCallTimes(const u8 *operand)
{
    event_call(script_place(operand + 1), event_place + 5, operand[0]);
    return EVENT_GOES_ON;
}

/*
 * @routine C0:B21D EventWaitFrames
 * WHAT IT DOES: Event command 0xB4: the script rests for a number of frames.
 */
EventTurn EventWaitFrames(const u8 *operand)
{
    event_pause = operand[0];
    return EventNextCommand(2);
}

/*
 * @routine C0:B227 EventWaitQuarters
 * WHAT IT DOES: Event command 0xB5: the script rests for a number of quarter seconds.
 */
EventTurn EventWaitQuarters(const u8 *operand)
{
    event_pause = (u16)(operand[0] * 15);
    return EventNextCommand(2);
}

/*
 * @routine C0:B23F EventWait15
 * @routine C0:B249 EventWait30
 * @routine C0:B253 EventWait45
 * @routine C0:B25D EventWait60
 * @routine C0:B267 EventWait120
 * WHAT IT DOES: Event commands 0x91 to 0x95: the script rests for 15, 30, 45, 60 or 120 frames.
 */
EventTurn EventWaitSetTime(const u8 *operand)
{
    enum { FIRST = 0x91 };
    static const u8 times[] = { 15, 30, 45, 60, 120 };

    (void)operand;
    event_pause = times[event_script[event_place] - FIRST];
    return EventNextCommand(1);
}

/*
 * @routine C0:B271 EventJumpByChance
 * WHAT IT DOES: Event command 0xBD: jumps half of the time.
 */
EventTurn EventJumpByChance(const u8 *operand)
{
    if (FieldRandom() < 0x80) {
        return EventNextCommand(4);
    }
    return jump_to(script_place(operand));
}

/*
 * @routine C0:B299 EventJumpIfBattleFlagClear
 * WHAT IT DOES: Event command 0xB7: jumps if one of the flags that battles keep is clear.
 */
EventTurn EventJumpIfBattleFlagClear(const u8 *operand)
{
    if (bit_get(game.battle_flags, operand[0])) {
        return EventNextCommand(5);
    }
    return jump_to(script_place(operand + 1));
}

/* A condition is an event flag's number with the state it is to have in the top bit. */
static bool condition_holds(const u8 *condition)
{
    enum { SET = 0x8000, FLAG = 0x7FFF };
    u16 word = script_word(condition);

    return asked_flag(word & FLAG) == ((word & SET) != 0);
}

/* How many conditions the command has: its own number says it, in both groups of eight. They stand one after the other,
   and behind them the place to jump to. */
static unsigned conditions_in_command(void)
{
    return event_script[event_place] % 8 + 1u;
}

/* The same as condition_holds, for a script that does not run yet: where the leader looks and the A button are noted
   among the flags only as it runs (EventNoteLeaderAndButton). */
static bool condition_would_hold(const u8 *condition)
{
    enum { SET = 0x8000, FLAG = 0x7FFF, FACINGS = 4, FLAG_BUTTON = FLAG_LEADER_FACING + FACINGS };
    u16 word = script_word(condition), flag = word & FLAG;
    bool is_set = flag == FLAG_BUTTON ? true
        : flag >= FLAG_LEADER_FACING && flag < FLAG_BUTTON ? flag - FLAG_LEADER_FACING == (int)leader_object()->facing
        : asked_flag(flag);

    return is_set == ((word & SET) != 0);
}

u8 event_first_command(u32 script)
{
    enum { JUMP_IF_ANY = 0xC0, JUMP_IF_ALL = 0xC8, JUMPS_END = 0xD0, MOST = 32 };   /* scripts can go in a ring */

    for (unsigned n = 0; n < MOST; n++) {
        u8 command = event_script[script];
        const u8 *operand = &event_script[script + 1];
        unsigned conditions = command % 8 + 1u, hold = 0;

        if (command < JUMP_IF_ANY || command >= JUMPS_END) {
            break;
        }
        for (unsigned i = 0; i < conditions; i++) {
            hold += condition_would_hold(operand + i * 2);
        }
        if (command < JUMP_IF_ALL ? hold != 0 : hold == conditions) {
            script = script_place(operand + conditions * 2);
        } else {
            script += 1 + conditions * 2 + 3;
        }
    }
    return event_script[script];
}

static EventTurn jump_behind_conditions(const u8 *operand, unsigned conditions, bool jumps)
{
    if (jumps) {
        return jump_to(script_place(operand + conditions * 2));
    }
    return EventNextCommand(1 + conditions * 2 + 3);
}

/*
 * @routine C0:B2C8 EventJumpIfAny
 * WHAT IT DOES: Event commands 0xC0 to 0xC7: jump if any of one to eight event flags is as asked.
 */
EventTurn EventJumpIfAny(const u8 *operand)
{
    unsigned conditions = conditions_in_command();
    unsigned n = 0;

    while (n < conditions && !condition_holds(operand + n * 2)) {
        n++;
    }
    return jump_behind_conditions(operand, conditions, n < conditions);
}

/*
 * @routine C0:B32D EventJumpIfAll
 * WHAT IT DOES: Event commands 0xC8 to 0xCF: jump if all of one to eight event flags are as asked.
 */
EventTurn EventJumpIfAll(const u8 *operand)
{
    unsigned conditions = conditions_in_command();
    unsigned n = 0;

    while (n < conditions && condition_holds(operand + n * 2)) {
        n++;
    }
    return jump_behind_conditions(operand, conditions, n == conditions);
}

/*
 * @routine C0:B6D3 EventJumpByAnswer
 * WHAT IT DOES: Event command 0xB6: jumps to a place that depends on what the player answered, and forgets the answer.
 * HOW: Behind the command stands a place for each answer.
 */
EventTurn EventJumpByAnswer(const u8 *operand)
{
    u32 place = script_place(operand + dialog_answer * 3);

    dialog_answer = 0;
    return jump_to(place);
}

/*
 * @routine C0:B6F7 EventCallByCase
 * WHAT IT DOES: Event command 0xBE: calls the first of several pieces of script whose case is met.
 * HOW: Behind the count stands a place for each case, with the case, 0 to 15, in its top four bits. The cases are the
 * flags that the commands which ask fill in. If none is set the script goes on behind the list; if one is, that is
 * where the call returns to.
 */
EventTurn EventCallByCase(const u8 *operand)
{
    enum { CASE_SHIFT = 20, PLACE = 0x3FFFF };
    unsigned cases = operand[0];
    u32 length = 2 + cases * 3;

    for (unsigned n = 0; n < cases; n++) {
        u32 entry = script_place(operand + 1 + n * 3);

        if (event_flag(FLAG_ANSWERS + (entry >> CASE_SHIFT))) {
            event_call(entry & PLACE, event_place + length, 1);
            return EVENT_GOES_ON;
        }
    }
    return EventNextCommand(length);
}

/*
 * @routine C0:B8D2 EventRestFrame
 * WHAT IT DOES: Event commands 0xFB and 0xFD: do nothing but end the event's turn for this frame.
 */
EventTurn EventRestFrame(const u8 *operand)
{
    (void)operand;
    return EventPassCommand(1);
}

/*
 * @routine C0:B8D7 EventReturn
 * WHAT IT DOES: Event command 0xFE: ends a piece of script.
 * HOW: Counts the level down and runs it again if it is to run more often. If not, the script goes on where the level
 * says. When that was the last level the event is over, and the party's leader is controlled again the way it was
 * before.
 */
EventTurn EventReturn(const u8 *operand)
{
    (void)operand;
    if (runs_again()) {
        return EVENT_GOES_ON;
    }
    event_place = running_level()->return_to;
    event_depth--;
    if (event_depth == 0) {
        Object *leader = leader_object();

        leader->movement = leader->movement_kept;
    }
    return EVENT_GOES_ON;
}

/*
 * @routine C0:B91A EventStay
 * WHAT IT DOES: Event command 0xFF, and every number that has no command: ends the event's turn without moving on.
 * HOW: The first command of all is one, and there the script stands when no event runs.
 */
EventTurn EventStay(const u8 *operand)
{
    (void)operand;
    return EVENT_TURN_OVER;
}
