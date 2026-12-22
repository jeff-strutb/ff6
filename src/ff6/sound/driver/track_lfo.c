/*
 * track_lfo.c: the sequence commands for vibrato, tremolo and pan loop.
 */
#include "driver.h"

enum {
    DEPTH_BITS = 0x3F, VIBRATO_GROWTH = 0x07, TREMOLO_GROWTH = 0x70, PAN_DEPTH_BITS = 0x7F
};

/*
 * @routine SPC:12E3 SetVibrato
 * WHAT IT DOES: Sequence command $C9: gives a track's notes a vibrato.
 * HOW: Three bytes: the ticks before it sets in, the ticks from turn to turn, and depth
 * with shape. WorkOutLfoStep makes the step; falls into RestartVibrato.
 * WAITS: no.
 * Entry: X the track, also in zTrack; A the delay. Exit: X kept.
 */
void SetVibrato(u8 track, u8 param)
{
    u8 rate, depth;

    wr8(vVibratoDelay + track, param);
    rate = ReadTrackByte(track);
    wr8(vVibratoRate + track, rate);
    wr8(zTemp, rate);
    depth = ReadTrackByte(track);
    wr8(vVibratoDepth + track, depth);
    WorkOutLfoStep(depth);
    track = rd8(zTrack);
    wr16(vVibratoStep + track, rd16(zTemp));
    RestartVibrato(track);
}

/*
 * @routine SPC:1302 RestartVibrato
 * WHAT IT DOES: Starts a track's vibrato from the note, as every new note does.
 * HOW: Level and pitch change to 0, the timer full, the delay counted from its start,
 * and StartLfo's first step and growth. The tremolo's growth is kept.
 * WAITS: no.
 * Entry: X the track, zParam depth and shape. Exit: X kept.
 */
void RestartVibrato(u8 track)
{
    u8 kept, delay;

    wr16(vVibratoPitch + track, 0);
    wr16(vVibratoLevel + track, 0);
    copy8(vVibratoTimer + track, vVibratoRate + track);
    wr16(zTemp, rd16_high_first(vVibratoStep + track));
    kept = rd8(vLfoGrowth + track) & TREMOLO_GROWTH;
    delay = rd8(vVibratoDelay + track);
    wr8(vVibratoDelayLeft + track, delay);
    wr8(vLfoGrowth + track, StartLfo(delay, kept));
    copy16(vVibratoStepNow + track, zTemp);
}

/*
 * @routine SPC:133C WorkOutLfoStep
 * WHAT IT DOES: Works out what a vibrato or tremolo moves by each tick.
 * HOW: The depth's low six bits plus one, over the rate, as 8 and 8 bits; rate 0 is
 * 256. The low two bits are cleared, so the step can be quartered, but the result is
 * never 0.
 * WAITS: no.
 * Entry: A the depth, zTemp the rate. Exit: zTemp the step.
 */
void WorkOutLfoStep(u8 param)
{
    u8 way = (param & DEPTH_BITS) + 1;
    u8 rate;

    wr8(zTemp + 1, 0);
    rate = rd8(zTemp);
    if (rate != 0) {
        Division d = divide(way, rate);

        wr8(zTemp + 1, d.quotient);
        way = divide(word(0, d.remainder), rate).quotient;
    }
    wr8(zTemp, way);
    halve16(zTemp);
    halve16(zTemp);
    if (rd16(zTemp) == 0)
        (void)increase(zTemp);
    double16(zTemp);
    double16(zTemp);
}

/*
 * @routine SPC:1366 StartLfo
 * WHAT IT DOES: Gives a vibrato or tremolo its first step, and its growth when it is
 * delayed.
 * HOW: With a delay it starts at a quarter of the step with seven turns to grow;
 * TurnLfo adds the rest. The shape that goes down first starts negated. The growth
 * always goes into bits 0 to 2, the vibrato's; for a tremolo that is the wrong nibble,
 * so a delayed tremolo restarts the vibrato's growth and leaves its own as it was, an
 * original bug. Without a delay a jump into a MOV's operand keeps the other nibble
 * alone.
 * WAITS: no.
 * Entry: A the delay, with Z set for 0; Y the growth to keep; zTemp the step, zParam
 * the shape. Exit: A the growth, zTemp the first step, X kept.
 */
u8 StartLfo(u8 delay, u8 other_growth)
{
    if (delay != 0) {
        halve16(zTemp);
        halve16(zTemp);
    }
    if (rd8(zParam) >= LFO_DOWN && rd8(zParam) < LFO_BOTH)
        negate16(zTemp);
    return delay != 0 ? other_growth | VIBRATO_GROWTH : other_growth;
}

/*
 * @routine SPC:138C StopVibrato
 * WHAT IT DOES: Sequence command $CA: ends a track's vibrato.
 * HOW: Depth 0, and nothing more added to the pitch.
 * WAITS: no.
 * Entry: X the track, A 0. Exit: X kept.
 */
void StopVibrato(u8 track, u8 param)
{
    wr8(vVibratoDepth + track, param);
    wr8(vVibratoPitch + track, param);
    wr8(vVibratoPitch + 1 + track, param);
}

/*
 * @routine SPC:1396 SetTremolo
 * WHAT IT DOES: Sequence command $CB: gives a track's notes a tremolo.
 * HOW: Its three bytes are SetVibrato's; falls into RestartTremolo.
 * WAITS: no.
 * Entry: X the track, also in zTrack; A the delay. Exit: X kept.
 */
void SetTremolo(u8 track, u8 param)
{
    u8 rate, depth;

    wr8(vTremoloDelay + track, param);
    rate = ReadTrackByte(track);
    wr8(vTremoloRate + track, rate);
    wr8(zTemp, rate);
    depth = ReadTrackByte(track);
    wr8(vTremoloDepth + track, depth);
    WorkOutLfoStep(depth);
    track = rd8(zTrack);
    copy16(vTremoloStep + track, zTemp);
    RestartTremolo(track);
}

/*
 * @routine SPC:13B6 RestartTremolo
 * WHAT IT DOES: Starts a track's tremolo from the full volume, as every new note does.
 * HOW: As RestartVibrato. It keeps the tremolo's own old growth and not the vibrato's:
 * see StartLfo.
 * WAITS: no.
 * Entry: X the track, zParam depth and shape. Exit: X kept.
 */
void RestartTremolo(u8 track)
{
    u8 kept, delay;

    wr16(vTremoloLevel + track, 0);
    copy8(vTremoloTimer + track, vTremoloRate + track);
    wr16(zTemp, rd16_high_first(vTremoloStep + track));
    kept = rd8(vLfoGrowth + track) & TREMOLO_GROWTH;
    delay = rd8(vTremoloDelay + track);
    wr8(vTremoloDelayLeft + track, delay);
    wr8(vLfoGrowth + track, StartLfo(delay, kept));
    copy16(vTremoloStepNow + track, zTemp);
}

/*
 * @routine SPC:13EA StopTremolo
 * WHAT IT DOES: Sequence command $CC: ends a track's tremolo.
 * HOW: Depth and level 0.
 * WAITS: no.
 * Entry: X the track, A 0. Exit: X kept.
 */
void StopTremolo(u8 track, u8 param)
{
    wr8(vTremoloDepth + track, param);
    wr8(vTremoloLevel + track, param);
    wr8(vTremoloLevel + 1 + track, param);
}

/*
 * @routine SPC:13F4 SetPanLoop
 * WHAT IT DOES: Sequence command $CD: makes a track wander from side to side.
 * HOW: Two bytes, the ticks for a swing, made even and at least 2 ($FF gives 256), and
 * the depth, whose top bit starts it the other way. The step is depth over half a
 * swing, since the first runs from the middle; the timer starts at that half. The way
 * back is taken by StepTrackFades. Falls into StopPanLoop's code with the depth, which
 * starts the level at 0.
 * WAITS: no.
 * Entry: X the track, also in zTrack; A the ticks. Exit: X kept.
 */
void SetPanLoop(u8 track, u8 param)
{
    u8 ticks = param + 1;
    u8 half, depth;
    bool other_way;

    if (ticks == 0) {
        half = 0x80;
    } else {
        ticks &= 0xFE;
        if (ticks == 0)
            ticks = 2;
        half = ticks >> 1;
    }
    wr8(vPanLoopRate + track, ticks);
    wr8(vPanLoopTimer + track, half);

    other_way = ReadTrackByte(track) & 0x80;
    depth = rd8(zParam) & PAN_DEPTH_BITS;
    if (other_way)
        depth ^= PAN_DEPTH_BITS;
    wr8(zTemp, depth);
    if (half & 0x80) {
        wr8(zTemp + 1, 0);
    } else {
        Division d = divide(rd8(zTemp), half);

        wr8(zTemp + 1, d.quotient);
        wr8(zTemp, divide(word(0, d.remainder), half).quotient);
        if (rd16(zTemp) == 0)
            (void)increase(zTemp);
    }
    if (other_way)
        negate16(zTemp);
    track = rd8(zTrack);
    copy16(vPanLoopStep + track, zTemp);
    StopPanLoop(track, rd8(zParam));
}

/*
 * @routine SPC:144A StopPanLoop
 * WHAT IT DOES: Sequence command $CE: brings a wandering track back to its place. Also
 * SetPanLoop's end.
 * HOW: Stores the depth, 0 to stop, and puts the level to 0. The volume is not marked,
 * so it is heard with the next change.
 * WAITS: no.
 * Entry: X the track, A the depth, 0 as a command. Exit: X kept.
 */
void StopPanLoop(u8 track, u8 param)
{
    wr8(vPanLoopDepth + track, param);
    wr16(vPanLoopLevel + track, 0);
}
