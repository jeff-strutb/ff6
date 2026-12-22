/* Running the event script: the waits that hold it up, fetching a command, and
   the first group of commands, which give an object a script of its own. */
#include "ff6.h"

/* What $E1 says the event is waiting for. */
enum { WAIT_OBJECT = 0x80, WAIT_FADE = 0x40, WAIT_CAMERA = 0x20 };

enum {
    FIRST_PARTY_COMMAND = 0x31,     /* below it a command's number is an object's */
    FIRST_OTHER_COMMAND = 0x35,     /* $31 to $34 are the four of the party */
    OBJECT_SIZE = 41,
    COMMAND_BYTES = 6
};

/*
 * @routine C0:989D EventReset
 * WHAT IT DOES: Leaves no event running: the event pointer goes to the first
 * byte of the event scripts, and nothing is waited for.
 * HOW: The pointer $E5 and the return address under it at $0594 both become
 * CA:0000, the call depth $E8 and the pause $E3 become 0, the object awaited is
 * none.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EventReset(void)
{
    u16 none = rd16(zero_word);

    wr16(event_pause, none);
    wr16(event_stack_depth, none);
    wr16(event_pointer, 0x0000);
    wr8(event_pointer + 2, 0xCA);
    wr16(event_stack_return, 0x0000);
    wr8(event_stack_return + 2, 0xCA);
    wr8(event_stack_repeats, 1);
    wr8(event_wait_object, 0x80);
    wr8(event_wait_for, 0);
}

/*
 * @routine C0:9A5A EventFrame
 * WHAT IT DOES: The event script's turn in a frame of the field.
 * HOW: Counts the frame in $47. Every fourth frame, or every one while $58 is
 * set, and never while a map change waits in $84, the list of objects to deal
 * with is made anew. Then the script runs on.
 * WAITS: no.
 * Entry: A's high byte, zero in practice, goes on. Exit: A as the script left it.
 */
u16 EventFrame(u16 a)
{
    u8 high = HI(a);
    u8 now;

    inc8(object_frame_count);
    now = rd8(map_wanted);
    if (now != 0) {
        return EventRun(W(high, now));
    }
    if (rd8(field_same_map) == 0) {
        now = rd8(object_frame_count) & 0x03;
        if (now != 0) {
            return EventRun(W(high, now));
        }
    }
    ObjectBuildOrder();
    now = rd8(object_list_length);    /* the list's length, which that routine leaves in A too */
    return EventRun(W(high, now));
}

/* Whether a coordinate of the camera is at most one from where it is to go.
   If not, `last` is the last value compared. */
static bool near_target(u32 place, u32 target, u8 *last)
{
    u8 now = rd8(place);

    if (now == rd8(target)) {
        return true;
    }
    now++;
    if (now == rd8(target)) {
        return true;
    }
    now = (u8)(now - 2);
    *last = now;
    return now == rd8(target);
}

/*
 * @routine C0:9A6D EventRun
 * WHAT IT DOES: Runs the event script's next command, unless something it waits
 * for is still going on.
 * HOW: Held up by, in turn: the pause $E3, which is counted down; $0798; a
 * layer's map being drawn anew ($055A to $055C neither 0 nor 5); and what $E1
 * names: an object's own script still running, the screen's fade, or the camera
 * not yet within one tile of its goal. When the fade is over that wait is
 * cleared, but the script goes on only a frame later; the other two go on at
 * once, the camera being stopped. Then six bytes from the pointer $E5 go to $EA
 * on. Commands below $31 are for an object, $31 to $34 for one of the party,
 * and the rest go through the table at C0:98C4. Commands end by coming back here,
 * so that many run in one frame.
 * WAITS: no; it returns and is called again in the next frame.
 * Entry: A, handed back if the pause holds; its high byte, zero in practice,
 * goes on. Exit: A as the last command left it.
 */
u16 EventRun(u16 a)
{
    static const u32 layer_state[3] = { layer1_redraw_stage, layer2_redraw_stage, layer3_redraw_stage };
    u8 high = HI(a);
    u16 pause = rd16(event_pause);
    u8 now, command;

    if (pause != 0) {
        wr16(event_pause, (u16)(pause - 1));
        return a;
    }
    now = rd8(object_list_stale);
    if (now != 0) {
        return W(high, now);
    }
    for (int layer = 0; layer < 3; layer++) {
        now = rd8(layer_state[layer]);
        if (now != 0 && now != 5) {
            return W(high, now);
        }
    }
    EventNoteLeaderAndButton(W(high, now));

    if (rd8(event_wait_for) & WAIT_OBJECT) {
        u16 object;
        wr8(WRMPYA, rd8(event_wait_object));
        wr8(WRMPYB, OBJECT_SIZE);
        object = rd16(RDMPYL);
        now = rd8(object_movement + object) & 0x0F;
        if (now != 0) {
            return W(high, now);
        }
        clear8(event_wait_for, WAIT_OBJECT);
    } else if (rd8(event_wait_for) & WAIT_FADE) {
        now = rd8(field_fade_step);
        if (now == 0) {
            now = (u8)(rd8(event_wait_for) & ~WAIT_FADE);
            wr8(event_wait_for, now);
        }
        return W(high, now);
    } else if (rd8(event_wait_for) & WAIT_CAMERA) {
        u16 none;
        if (!near_target(camera_tile_x, pan_target_x, &now) || !near_target(camera_tile_y, pan_target_y, &now)) {
            return W(high, now);
        }
        clear8(event_wait_for, WAIT_CAMERA);
        none = rd16(zero_word);
        wr16(pan_speed_1_x, none);
        wr16(pan_speed_1_y, none);
        wr16(pan_speed_2_x, none);
        wr16(pan_speed_2_y, none);
        wr16(pan_speed_3_x, none);
        wr16(pan_speed_3_y, none);
    }

    command = 0;
    for (int i = COMMAND_BYTES - 1; i >= 0; i--) {
        command = rd8(rd24(event_pointer) + i);
        wr8(event_command + i, command);
    }
    if (command < FIRST_PARTY_COMMAND) {
        return EventObjectCommand(command);
    }
    if (command < FIRST_OTHER_COMMAND) {
        return EventStartPartyMemberScript(W(high, command));
    }
    command = (u8)(command - FIRST_OTHER_COMMAND);
    wr16(field_scratch_pointer, rd16(event_commands + (u16)(W(high, command) << 1)));
    return EventCommandJump(rd16(field_scratch_pointer), 0);
}

/* Moves the event pointer on and gives its new bank. */
static u8 step_event(u8 count)
{
    bool carry = false;
    u8 part;

    wr8(event_pointer, add8(count, rd8(event_pointer), &carry));
    wr8(event_pointer + 1, add8(rd8(event_pointer + 1), 0, &carry));
    part = add8(rd8(event_pointer + 2), 0, &carry);
    wr8(event_pointer + 2, part);
    return part;
}

/*
 * @routine C0:9B5C EventNextCommand
 * WHAT IT DOES: The end of most commands: passes the command's bytes and runs
 * the next one in the same frame.
 * HOW: Adds to the pointer $E5 and goes back to the runner.
 * WAITS: no.
 * Entry: A's low byte the command's length. Exit: as the runner's.
 */
u16 EventNextCommand(u16 a)
{
    u8 bank = step_event(LO(a));

    return EventRun(W(HI(a), bank));
}

/*
 * @routine C0:9B70 EventPassCommand
 * WHAT IT DOES: The end of commands that let a frame go by: passes the
 * command's bytes and leaves the next one for the next frame.
 * HOW: Adds to the pointer $E5.
 * WAITS: no.
 * Entry: A the command's length. Exit: nothing.
 */
void EventPassCommand(u8 a)
{
    (void)step_event(a);
}

/*
 * @routine C0:9B82 EventBeginLoop
 * WHAT IT DOES: Passes the command that begins a loop, and notes where the
 * loop's body starts.
 * HOW: The moved pointer goes to $E5 and also on the stack of loop starts and
 * return places at $05F4; the depth $E8, counted in bytes, goes up by 3.
 * WAITS: no.
 * Entry: A the command's length. Exit: the new depth (in X), at which the caller
 * puts the loop's count.
 */
u16 EventBeginLoop(u8 a)
{
    u16 depth = rd16(event_stack_depth);
    bool carry = false;
    u8 part;

    part = add8(a, rd8(event_pointer), &carry);
    wr8(event_pointer, part);
    wr8(event_stack_begin + depth, part);
    part = add8(rd8(event_pointer + 1), 0, &carry);
    wr8(event_pointer + 1, part);
    wr8(event_stack_begin + 1 + depth, part);
    part = add8(rd8(event_pointer + 2), 0, &carry);
    wr8(event_pointer + 2, part);
    wr8(event_stack_begin + 2 + depth, part);
    depth = (u16)(depth + 3);
    wr16(event_stack_depth, depth);
    return depth;
}

/*
 * @routine C0:9BA5 EventObjectCommand
 * WHAT IT DOES: The commands $00 to $30: gives the object of that number the
 * script that follows.
 * HOW: The number times 41 is the object's record; the rest is shared with the
 * party's commands.
 * WAITS: no.
 * Entry: A the command. Exit: as the runner's.
 */
u16 EventObjectCommand(u8 a)
{
    wr8(WRMPYA, a);
    wr8(WRMPYB, OBJECT_SIZE);
    return EventGiveObjectScript(rd16(RDMPYL));
}

/*
 * @routine C0:9BB4 EventGiveObjectScript
 * WHAT IT DOES: Sets an object going on the script inside the event, and passes
 * that script in the event itself.
 * HOW: The object's state at $087C gets 1 in its low four bits, its place in
 * the script $0886 becomes 0 and its script pointer $0883 the event pointer plus
 * 2. The command's second byte is the script's length, and its top bit says
 * that the event is to wait for the object: then $E2 gets the object's number,
 * for the party's commands found by dividing the place of its record by 41.
 * WAITS: no.
 * Entry: Y the object's record. Exit: as the runner's.
 */
u16 EventGiveObjectScript(u16 y)
{
    u8 now = rd8(object_movement + y) & 0xF0;
    u8 length;
    bool carry = false;

    wr8(object_movement + y, now | 1);
    wr8(object_steps_left + y, 0);
    now = rd8(event_pointer);
    wr8(object_script + y, add8(now, 2, &carry));
    now = rd8(event_pointer + 1);
    wr8(object_script + 1 + y, add8(now, 0, &carry));
    now = rd8(event_pointer + 2);
    wr8(object_script + 2 + y, add8(now, 0, &carry));

    if (rd8(event_parameters) & 0x80) {
        u8 object = rd8(event_command);
        if (object >= FIRST_PARTY_COMMAND) {
            u8 place = (u8)((object - FIRST_PARTY_COMMAND) << 1);
            wr16(WRDIVL, rd16(leader_object + place));
            wr8(WRDIVB, OBJECT_SIZE);
            object = rd8(RDDIVL);
        }
        wr8(event_wait_object, object);
        wr8(event_wait_for, WAIT_OBJECT);
    }
    length = rd8(event_parameters) & 0x7F;
    return EventNextCommand((u16)(length + 2));
}
