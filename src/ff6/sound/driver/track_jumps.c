/*
 * track_jumps.c: loops and jumps in a track, and their twins for the
 * look-ahead, which move zPointer and zPeekDepth and leave the track alone.
 *
 * A track has four loop slots and uses them in a ring; its depth is the
 * number of the slot in use among those of all tracks, or, before its
 * first loop, the last slot number of the ring's start.
 */
#include "driver.h"

enum { LOOP_SLOTS = 4 };

/* A jump's target: an address as the song was written, moved to where it lies. */
static u16 in_song(u16 address)
{
    return (u16)(address + rd16(zSongOffset));
}

/*
 * @routine SPC:1602 PlayEffectTrack1
 * WHAT IT DOES: Sequence command $E9: goes on with the first track of a game effect.
 * HOW: Falls into GoToEffectTrack with offset 0.
 * WAITS: no.
 * Entry: X the track, A the effect. Exit: X kept; true when the track ended.
 */
bool PlayEffectTrack1(u8 track, u8 effect)
{
    return GoToEffectTrack(track, effect, 0);
}

/*
 * @routine SPC:1606 PlayEffectTrack2
 * WHAT IT DOES: Sequence command $EA: goes on with the second track of a game effect.
 * HOW: Falls into GoToEffectTrack with offset 2.
 * WAITS: no.
 * Entry: X the track, A the effect. Exit: X kept; true when the track ended.
 */
bool PlayEffectTrack2(u8 track, u8 effect)
{
    return GoToEffectTrack(track, effect, 2);
}

/*
 * @routine SPC:1608 GoToEffectTrack
 * WHAT IT DOES: Moves a track to one of an effect's two sequences.
 * HOW: The address from EffectTracks becomes the track's position. An address of 0 ends
 * the track through EndTrack.
 * WAITS: no.
 * Entry: X the track, A the effect, Y 0 or 2. Exit: X kept; true when the track ended.
 */
bool GoToEffectTrack(u8 track, u8 effect, u8 which)
{
    u16 start = FindEffectTrack(effect, which);

    wr16(zTrackPos + track, start);
    if (high_byte(start) == 0)
        return EndTrack(track);
    return false;
}

/*
 * @routine SPC:1616 FindEffectTrack
 * WHAT IT DOES: Finds the sequence of one of an effect's two tracks.
 * HOW: Four bytes an effect in EffectTracks; the address is worked out in zPointer2.
 * WAITS: no.
 * Entry: A the effect, Y 0 or 2. Exit: YA the sequence's address, X kept.
 */
u16 FindEffectTrack(u8 effect, u8 which)
{
    u8 low, high;

    wr8(zPointer2 + 1, 0);
    wr8(zPointer2 + 1, (u8)(rd8(zPointer2 + 1) << 1 | effect >> 7));
    effect = (u8)(effect << 1);
    wr8(zPointer2 + 1, (u8)(rd8(zPointer2 + 1) << 1 | effect >> 7));
    effect = (u8)(effect << 1);
    wr8(zPointer2, effect);
    wr16(zPointer2, (u16)(EffectTracks + which + rd16(zPointer2)));
    low = rd8(rd16(zPointer2));
    high = rd8((u16)(rd16(zPointer2) + 1));
    return word(low, high);
}

/*
 * @routine SPC:1633 PeekEffectTrack1
 * WHAT IT DOES: The look-ahead's $E9: the track goes over to an effect's first
 * sequence.
 * HOW: The effect from the sequence, then PeekEffectTrack with offset 0.
 * WAITS: no.
 * Entry: Y 0, zPointer after the command. Exit: as PeekEffectTrack.
 */
bool PeekEffectTrack1(u8 offset)
{
    u8 effect = rd8((u16)(rd16(zPointer) + offset));

    return PeekEffectTrack(effect, 0);
}

/*
 * @routine SPC:1639 PeekEffectTrack2
 * WHAT IT DOES: The look-ahead's $EA: the track goes over to an effect's second
 * sequence.
 * HOW: The effect from the sequence, then falls into PeekEffectTrack with offset 2.
 * WAITS: no.
 * Entry: Y 0, zPointer after the command. Exit: as PeekEffectTrack.
 */
bool PeekEffectTrack2(u8 offset)
{
    u8 effect = rd8((u16)(rd16(zPointer) + offset));

    return PeekEffectTrack(effect, 2);
}

/*
 * @routine SPC:163D PeekEffectTrack
 * WHAT IT DOES: What the look-ahead does where a track goes over to an effect's
 * sequence.
 * HOW: FindEffectTrack's address goes to zPointer. If there is one, the return address
 * is dropped, so that FindNextNote's caller gets $EB, the end of the track, straight
 * from here: the note before is let go. If it is 0, the look-ahead goes on from there,
 * in the zero page. The test looks the wrong way round: the $EB fits the effect that
 * does not exist.
 * WAITS: no.
 * Entry: A the effect, Y 0 or 2. Exit: X kept; true with A $EB, one level up, when
 * there is such a sequence.
 */
bool PeekEffectTrack(u8 effect, u8 which)
{
    u16 start = FindEffectTrack(effect, which);

    wr16(zPointer, start);
    return high_byte(start) != 0;
}

/*
 * @routine SPC:164A JumpTrack
 * WHAT IT DOES: Sequence command $F6: goes on somewhere else, the way a song repeats
 * for ever.
 * HOW: The target, low byte first, plus zSongOffset. In an effect's track it would be
 * moved by the song's offset too.
 * WAITS: no.
 * Entry: X the track, A the target's low byte. Exit: X kept.
 */
void JumpTrack(u8 track, u8 param)
{
    (void)ReadTrackByte(track);
    wr16(zTrackPos + track, in_song(word(param, rd8(zParam))));
}

/*
 * @routine SPC:1658 PeekJump
 * WHAT IT DOES: The look-ahead's $F6, and the end of PeekJumpOnPass.
 * HOW: The target at zPointer, Y bytes on, plus zSongOffset, becomes zPointer.
 * WAITS: no.
 * Entry: Y 0 or 1. Exit: X kept.
 */
void PeekJump(u8 offset)
{
    u8 low = rd8((u16)(rd16(zPointer) + offset));
    u8 high = rd8((u16)(rd16(zPointer) + (u8)(offset + 1)));

    wr16(zPointer, in_song(word(low, high)));
}

/* The slot below this one in the track's ring. */
static bool ring_left(u8 track, u16 depth)
{
    return rd8(depth) == (u8)(track * 2 - 1);
}

/*
 * @routine SPC:1665 JumpOnPass
 * WHAT IT DOES: Sequence command $F5: leaves a loop for another place on a given pass,
 * for repeats with different endings.
 * HOW: Three bytes: the pass and the target. The slot's count of passes must equal the
 * first; then, if this is the loop's last pass, its slot is given up, and the track
 * goes to the target plus zSongOffset.
 * WAITS: no.
 * Entry: X the track, A the pass. Exit: X kept.
 */
void JumpOnPass(u8 track, u8 pass)
{
    u8 slot, now, left;

    wr8(zTemp + 2, pass);
    wr8(zTemp, ReadTrackByte(track));
    wr8(zTemp + 1, ReadTrackByte(track));
    slot = rd8(zLoopDepth + track);
    now = rd8(vLoopPass + slot);
    if (rd8(zTemp + 2) != now)
        return;
    left = rd8(vLoopsLeft + slot);
    if (left == 1) {
        (void)decrease(zLoopDepth + track);
        if (ring_left(track, zLoopDepth + track))
            wr8(zLoopDepth + track, (u8)(track * 2 - 1 + LOOP_SLOTS));
    }
    wr16(zTrackPos + track, in_song(rd16(zTemp)));
}

/*
 * @routine SPC:1695 PeekJumpOnPass
 * WHAT IT DOES: The look-ahead's $F5.
 * HOW: As JumpOnPass with zPeekDepth and zPointer. When the pass is another, the three
 * bytes are stepped over.
 * WAITS: no.
 * Entry: X the track, zPointer after the command. Exit: X kept.
 */
void PeekJumpOnPass(u8 track)
{
    u8 slot = rd8(zPeekDepth);
    u8 pass = rd8(vLoopPass + slot);
    u8 left;

    if (rd8(rd16(zPointer)) != pass) {
        (void)increase16(zPointer);
        (void)increase16(zPointer);
        (void)increase16(zPointer);
        return;
    }
    slot = rd8(zPeekDepth);
    left = rd8(vLoopsLeft + slot);
    if (left == 1) {
        (void)decrease(zPeekDepth);
        if (ring_left(track, zPeekDepth))
            wr8(zPeekDepth, rd8(zPeekDepth) + LOOP_SLOTS);
    }
    PeekJump(1);
}

/*
 * @routine SPC:16C0 StartLoop
 * WHAT IT DOES: Sequence command $E2: starts a loop: what follows is played again up to
 * command $E3.
 * HOW: Takes the next slot of the track's ring and keeps there how often to go round
 * (the byte plus one; 0 for ever), the first pass, for music tracks alone, and where to
 * go back to.
 * WAITS: no.
 * Entry: X the track, zParam the repeats. Exit: X kept.
 */
void StartLoop(u8 track)
{
    u8 slot, count, entry;

    (void)increase(zLoopDepth + track);
    if (rd8(zLoopDepth + track) == (u8)(track * 2 + LOOP_SLOTS))
        wr8(zLoopDepth + track, (u8)(track * 2));
    slot = rd8(zLoopDepth + track);
    count = rd8(zParam);
    if (count != 0)
        count++;
    wr8(vLoopsLeft + slot, count);
    if (track < FIRST_EFFECT_TRACK)
        wr8(vLoopPass + slot, 1);
    entry = (u8)(slot << 1);
    copy8(vLoopStart + entry, zTrackPos + track);
    copy8(vLoopStart + 1 + entry, zTrackPos + 1 + track);
}

/*
 * @routine SPC:16F0 EndLoop
 * WHAT IT DOES: Sequence command $E3: the end of a loop: goes back, or on after the
 * last pass.
 * HOW: Counts the pass, for music tracks alone. A count of 0 goes back for ever; else
 * one less, and at none left the slot is given up and the track goes on.
 * WAITS: no.
 * Entry: X the track. Exit: X kept.
 */
void EndLoop(u8 track)
{
    u8 slot = rd8(zLoopDepth + track);
    u8 left, entry;

    if (track < FIRST_EFFECT_TRACK)
        (void)increase(vLoopPass + slot);
    left = rd8(vLoopsLeft + slot);
    if (left == 1) {
        (void)decrease(zLoopDepth + track);
        if (ring_left(track, zLoopDepth + track))
            wr8(zLoopDepth + track, (u8)(track * 2 - 1 + LOOP_SLOTS));
        return;
    }
    if (left != 0)
        wr8(vLoopsLeft + slot, left - 1);
    entry = (u8)(slot << 1);
    copy8(zTrackPos + track, vLoopStart + entry);
    copy8(zTrackPos + 1 + track, vLoopStart + 1 + entry);
}

/*
 * @routine SPC:1725 PeekEndLoop
 * WHAT IT DOES: The look-ahead's $E3.
 * HOW: As EndLoop, with zPeekDepth and zPointer, and without counting: a look ahead
 * over the same loop end twice sees the same count, which is right, since a loop has a
 * note in it.
 * WAITS: no.
 * Entry: X the track. Exit: X kept.
 */
void PeekEndLoop(u8 track)
{
    u8 slot = rd8(zPeekDepth);
    u8 left = rd8(vLoopsLeft + slot);
    u8 entry;

    if (left == 1) {
        (void)decrease(zPeekDepth);
        if (ring_left(track, zPeekDepth))
            wr8(zPeekDepth, rd8(zPeekDepth) + LOOP_SLOTS);
        return;
    }
    entry = (u8)(slot << 1);
    copy8(zPointer, vLoopStart + entry);
    copy8(zPointer + 1, vLoopStart + 1 + entry);
}

/*
 * @routine SPC:1759 JumpIfArmed
 * WHAT IT DOES: Sequence command $FC: goes on somewhere else once the game has asked
 * for it, and else plays on.
 * HOW: Two bytes of target. A voice in zJumpArmed, which command $89 fills, leaves it
 * and jumps, the target moved by zSongOffset. FindNextNote steps over this command
 * either way.
 * WAITS: no.
 * Entry: X the track, zVoiceBit its voice, A the target's low byte. Exit: X kept.
 */
void JumpIfArmed(u8 track, u8 param)
{
    u8 voice;

    (void)ReadTrackByte(track);
    voice = rd8(zVoiceBit);
    voice &= rd8(zJumpArmed);
    if (voice == 0)
        return;
    clear_bits(zJumpArmed, voice);
    wr16(zTrackPos + track, in_song(word(param, rd8(zParam))));
}
