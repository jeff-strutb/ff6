/* event_timers.c: the four timers that events set: commands, the count down, and what they set off. */
#include "data/field_events_tables.h"
#include "field/field_events.h"
#include "field/field_frame.h"
#include "field/field_map.h"
#include "field/field_objects.h"

/*
 * @routine C0:B0E0 EventStartTimer
 * WHAT IT DOES: Event command 0xA0: starts one of the four timers.
 * HOW: The operands are the frames and the place of a script, with the timer's flags and its number in the bits above
 * the place.
 */
EventTurn EventStartTimer(const u8 *operand)
{
    enum { PLACE = 0x3FFFF, NUMBER_SHIFT = 2 };
    enum { FLAGS = TIMER_STILL_ELSEWHERE | TIMER_ON_MAP | TIMER_ENDS_BATTLE | TIMER_IN_BATTLE };

    game.timers[(operand[4] >> NUMBER_SHIFT) % TIMERS] = (EventTimer){
        .flags = operand[4] & FLAGS,
        .frames = script_word(operand),
        .script = script_place(operand + 2) & PLACE
    };
    return EventNextCommand(6);
}

/*
 * @routine C0:B10E EventStopTimer
 * WHAT IT DOES: Event command 0xA1: stops a timer and forgets its script.
 */
EventTurn EventStopTimer(const u8 *operand)
{
    game.timers[operand[0]] = (EventTimer){ .flags = 0, .frames = 0, .script = NO_SCRIPT };
    return EventNextCommand(2);
}

/*
 * @routine C0:BB24 FieldTimersElsewhere
 * WHAT IT DOES: Counts the timers down while a menu or a battle runs, once a frame, all but those that stand still
 * there. Two of the battle's flags say whether the first timer is to be shown, and whether one that ends battles has
 * run out.
 */
void FieldTimersElsewhere(void)
{
    bool time_is_up = false;

    for (unsigned n = 0; n < TIMERS; n++) {
        EventTimer *timer = &game.timers[n];

        if (timer->flags & TIMER_STILL_ELSEWHERE) {
            continue;
        }
        if (timer->frames != 0) {
            timer->frames--;
        } else if (timer->flags & TIMER_ENDS_BATTLE) {
            time_is_up = true;
        }
    }
    bit_put(game.battle_flags, BATTLE_FLAG_TIMER_SHOWN, (game.timers[0].flags & TIMER_IN_BATTLE) != 0);
    bit_put(game.battle_flags, BATTLE_FLAG_TIME_IS_UP, time_is_up);
}

/*
 * @routine C0:BBCC FieldTimersCount
 * WHAT IT DOES: Counts the four timers down by a frame while the party is on a map.
 */
void FieldTimersCount(void)
{
    for (unsigned n = 0; n < TIMERS; n++) {
        if (game.timers[n].frames != 0) {
            game.timers[n].frames--;
        }
    }
}

/* Whether no event runs, the menu is not about to open, and the party's leader stands square on a tile, counted in
   whole dots. */
static bool party_can_be_stopped(void)
{
    enum { TILE_DOTS = 16 };
    const Object *leader = leader_object();

    return !event_running() && !field_menu_wanted && object_dots_x(leader) % TILE_DOTS == 0
        && object_dots_y(leader) % TILE_DOTS == 0;
}

/*
 * @routine C0:BBF1 FieldTimerStartEvent
 * WHAT IT DOES: Starts the script of a timer that has run out, the first of them; its script is then forgotten, so that
 * it runs once.
 * HOW: It has to wait if an event is running, if the leader is between two tiles, or if the picture fades out for the
 * menu: then until that is closed. The way the leader is moved is kept, to be his again after the event. He is not made
 * to stand still: a script that needs it takes the player's control away itself, and others only change the map while
 * the party walks on.
 */
void FieldTimerStartEvent(void)
{
    for (unsigned n = 0; n < TIMERS; n++) {
        EventTimer *timer = &game.timers[n];

        if (timer->frames == 0 && timer->script != NO_SCRIPT && party_can_be_stopped()) {
            Object *leader = leader_object();

            event_start(timer->script);
            leader->movement_kept = leader->movement;
            timer->script = NO_SCRIPT;
            MapNameCloseWindow();
            return;
        }
    }
}
