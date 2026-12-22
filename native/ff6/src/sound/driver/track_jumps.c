/*
 * track_jumps.c: loops and jumps in a track, and the look ahead along them.
 *
 * A track has four places for loops and uses them in a ring, so a fifth inside
 * the others would take the first one's.
 */
#include "sound/driver/driver.h"

/* The loop around this one. */
static u8 loop_around(u8 loop)
{
    return (u8)((loop + LOOP_SLOTS - 1) % LOOP_SLOTS);
}

/*
 * @routine SPC:16C0 StartLoop
 * WHAT IT DOES: Starts a loop: what follows is played `passes` times, or for ever for 0.
 */
void StartLoop(Track *track, u8 passes)
{
    track->loop = (u8)((track->loop + 1) % LOOP_SLOTS);
    track->loops[track->loop] = (Loop){ .start = track->next, .passes_left = passes, .pass = 1 };
}

/*
 * @routine SPC:16F0 EndLoop
 * WHAT IT DOES: The end of a loop: goes back, or on after the last pass.
 */
void EndLoop(Track *track)
{
    Loop *loop = &track->loops[track->loop];

    loop->pass++;
    if (loop->passes_left == 1) {
        track->loop = loop_around(track->loop);
        return;
    }
    if (loop->passes_left != 0) {
        loop->passes_left--;
    }
    track->next = loop->start;
}

/*
 * @routine SPC:1665 JumpOnPass
 * WHAT IT DOES: Leaves a loop for another place on a given pass, for repeats with different endings.
 * HOW: On the loop's last pass that is the end of it. On an earlier one the loop is still there, and its end can come
 * later at the other place.
 */
void JumpOnPass(Track *track, const SoundEvent *event)
{
    const Loop *loop = &track->loops[track->loop];

    if (loop->pass != event->value) {
        return;
    }
    if (loop->passes_left == 1) {
        track->loop = loop_around(track->loop);
    }
    track->next = event->target;
}

/*
 * @routine SPC:1759 JumpIfArmed
 * WHAT IT DOES: Goes on somewhere else once the game has asked for it, and else plays on.
 */
void JumpIfArmed(Track *track, const SoundEvent *event)
{
    if (track->jump_armed) {
        track->jump_armed = false;
        track->next = event->target;
    }
}

/*
 * @routine SPC:05D4 FindNextNote
 * @routine SPC:15CF SlurOff
 * @routine SPC:15F3 RollOff
 * @routine SPC:1639 PeekEffectTrack2
 * @routine SPC:163D PeekEffectTrack
 * @routine SPC:1633 PeekEffectTrack1
 * @routine SPC:1658 PeekJump
 * @routine SPC:1695 PeekJumpOnPass
 * @routine SPC:1725 PeekEndLoop
 * WHAT IT DOES: Looks ahead in a track for its next note, tie, rest or end without playing anything, so that the note
 * in hand knows how it will end.
 * HOW: Loops and jumps are followed as they will go. An end of a slur or a roll on the way takes effect now, so that
 * its last note is let go, and so does a new instrument, which ends both.
 */
SoundEventKind FindNextNote(Track *track)
{
    u32 at = track->next;
    u8 in_loop = track->loop;
    bool jump_armed = track->jump_armed;

    for (;;) {
        const SoundEvent *event = &sound_events[at];
        const Loop *loop = &track->loops[in_loop];

        at++;
        switch ((SoundEventKind)event->kind) {
        case EVENT_NOTE:
        case EVENT_TIE:
        case EVENT_REST:
        case EVENT_END:
            return (SoundEventKind)event->kind;
        case EVENT_INSTRUMENT:
            track->slur = false;
            track->roll = false;
            break;
        case EVENT_SLUR_OFF:
            track->slur = false;
            break;
        case EVENT_ROLL_OFF:
            track->roll = false;
            break;
        case EVENT_JUMP:
        case EVENT_EFFECT_TRACK:
            at = event->target;
            break;
        case EVENT_JUMP_IF_ARMED:
            if (jump_armed) {
                jump_armed = false;
                at = event->target;
            }
            break;
        case EVENT_LOOP_END:
            if (loop->passes_left == 1) {
                in_loop = loop_around(in_loop);
            } else {
                at = loop->start;
            }
            break;
        case EVENT_JUMP_ON_PASS:
            if (loop->pass == event->value) {
                at = event->target;
                if (loop->passes_left == 1) {
                    in_loop = loop_around(in_loop);
                }
            }
            break;
        default:
            break;
        }
    }
}
