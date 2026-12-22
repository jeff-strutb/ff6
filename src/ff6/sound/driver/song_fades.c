/*
 * song_fades.c: what a song sets for itself as a whole: tempo, volume and the
 * echo, at once or as fades that run in music ticks.
 */
#include "driver.h"

enum { ECHO_TAPS = 8 };

/* Adds a fade's step to its word. */
static void add_step(u16 level, u16 step)
{
    u16 sum = rd16(step);

    sum += rd16(level);
    wr16(level, sum);
}

/*
 * @routine SPC:0395 StepSongFades
 * WHAT IT DOES: One music tick of the song's fades: tempo, echo volume, echo feedback,
 * echo filter.
 * HOW: Each with ticks left adds its step. The filter's eight taps share one count.
 * WAITS: no.
 * Entry: nothing. Exit: nothing kept.
 */
void StepSongFades(void)
{
    u8 tap;

    if (rd8(zTempoFadeTime) != 0) {
        (void)decrease(zTempoFadeTime);
        add_step(zTempo, zTempoStep);
    }
    if (rd8(zEchoVolumeFadeTime) != 0) {
        (void)decrease(zEchoVolumeFadeTime);
        add_step(zEchoVolume, zEchoVolumeStep);
    }
    if (rd8(zEchoFeedbackFadeTime) != 0) {
        (void)decrease(zEchoFeedbackFadeTime);
        add_step(zEchoFeedback, zEchoFeedbackStep);
    }
    if (rd8(zEchoFilterFadeTime) != 0) {
        (void)decrease(zEchoFilterFadeTime);
        for (tap = 2 * ECHO_TAPS; tap != 0; tap -= 2) {
            u16 sum;

            wr16(zTemp, rd16_high_first(vEchoFilterStep - 2 + tap));
            sum = rd16(zEchoFilter - 2 + tap);
            sum += rd16(zTemp);
            wr16(zEchoFilter - 2 + tap, sum);
        }
    }
}

/*
 * @routine SPC:11AF SetTempo
 * WHAT IT DOES: Sequence command $F0: sets the song's tempo.
 * HOW: The high byte; a fade under way ends.
 * WAITS: no.
 * Entry: A the tempo. Exit: X kept.
 */
void SetTempo(u8 param)
{
    wr8(zTempo + 1, param);
    wr8(zTempo, 0);
    wr8(zTempoFadeTime, 0);
}

/*
 * @routine SPC:11B8 FadeTempo
 * WHAT IT DOES: Sequence command $F1: fades the tempo to a new one.
 * HOW: FadeStep's step over the ticks given. With 0 ticks SetTempo; when it is already
 * the tempo, the fade is dropped.
 * WAITS: no.
 * Entry: X the track, A the ticks. Exit: X kept.
 */
void FadeTempo(u8 track, u8 param)
{
    u8 target = read_fade(track, zTempoFadeTime, param);
    u8 now;
    u16 step;

    if (rd8(zParam1) == 0) {
        SetTempo(target);
        return;
    }
    now = rd8(zTempo + 1);
    if (target == now) {
        wr8(zTempoFadeTime, 0);
        return;
    }
    step = FadeStep((u8)(target - now), target > now);
    (void)rd8(zTrack);
    wr16(zTempoStep, step);
}

/*
 * @routine SPC:11D0 SetSongVolume
 * WHAT IT DOES: Sequence command $F4: sets the volume of the whole song.
 * HOW: WriteVoiceVolume scales the music voices by it, but for those that ignore it. It
 * is heard from each voice's next change on.
 * WAITS: no.
 * Entry: A the volume. Exit: X kept.
 */
void SetSongVolume(u8 param)
{
    wr8(zSongVolume, param);
}

/* An echo volume or feedback as the DSP takes it: signed, half of what the
   sequence gives, with the sign that ReadTrackByte left in zParam. */
static u8 halve_signed(u8 param)
{
    return (u8)((rd8(zParam) & 0x80) | param >> 1);
}

/* Signed values are compared with the top bit turned round, for which the
   one in memory is turned round and back. */
static u8 distance_from(u16 level, u8 target, bool *up)
{
    u8 goal = target ^ 0x80;
    u8 now;

    flip_bits(level, 0x80);
    now = rd8(level);
    flip_bits(level, 0x80);
    *up = goal >= now;
    return (u8)(goal - now);
}

/*
 * @routine SPC:1205 SetEchoVolume
 * WHAT IT DOES: Sequence command $F2: sets the volume of the echo.
 * HOW: Half the byte, its sign kept: the DSP's volume is signed. A fade under way ends.
 * WAITS: no.
 * Entry: A the volume, also in zParam. Exit: X kept.
 */
void SetEchoVolume(u8 param)
{
    wr8(zEchoVolume + 1, halve_signed(param));
    wr8(zEchoVolume, 0);
    wr8(zEchoVolumeFadeTime, 0);
}

/*
 * @routine SPC:1212 FadeEchoVolume
 * WHAT IT DOES: Sequence command $F3: fades the echo's volume to a new one.
 * HOW: As FadeTempo, on signed values.
 * WAITS: no.
 * Entry: X the track, A the ticks. Exit: X kept.
 */
void FadeEchoVolume(u8 track, u8 param)
{
    u8 target = read_fade(track, zEchoVolumeFadeTime, param);
    u8 distance;
    u16 step;
    bool up;

    if (rd8(zParam1) == 0) {
        SetEchoVolume(target);
        return;
    }
    distance = distance_from(zEchoVolume + 1, halve_signed(target), &up);
    if (distance == 0) {
        wr8(zEchoVolumeFadeTime, 0);
        return;
    }
    step = FadeStep(distance, up);
    (void)rd8(zTrack);
    wr16(zEchoVolumeStep, step);
}

/*
 * @routine SPC:1279 FadeEchoFeedback
 * WHAT IT DOES: Sequence command $F7: sets how much of the echo comes back into it, at
 * once or as a fade.
 * HOW: 0 ticks sets it. The value goes to the DSP as it is, signed.
 * WAITS: no.
 * Entry: X the track, A the ticks. Exit: X kept.
 */
void FadeEchoFeedback(u8 track, u8 param)
{
    u8 target = read_fade(track, zEchoFeedbackFadeTime, param);
    u8 distance;
    u16 step;
    bool up;

    if (rd8(zParam1) == 0) {
        wr8(zEchoFeedback + 1, target);
        return;
    }
    distance = distance_from(zEchoFeedback + 1, target, &up);
    step = FadeStep(distance, up);
    (void)rd8(zTrack);
    wr16(zEchoFeedbackStep, step);
}

/*
 * @routine SPC:129B FadeEchoFilter
 * WHAT IT DOES: Sequence command $F8: chooses one of the four echo filters, at once or
 * as a fade from the one before.
 * HOW: EchoFilters holds eight taps each. 0 ticks sets the taps' high bytes; else each
 * tap gets its own step, with its fraction cleared.
 * WAITS: no.
 * Entry: X the track, A the ticks. Exit: X kept.
 */
void FadeEchoFilter(u8 track, u8 param)
{
    u8 filter = read_fade(track, zEchoFilterFadeTime, param) & 3;
    u8 at = (u8)((filter + 1) * ECHO_TAPS);
    u8 tap = 2 * ECHO_TAPS;

    if (rd8(zParam1) == 0) {
        for (; tap != 0; tap -= 2, at--)
            copy8(zEchoFilter - 1 + tap, EchoFilters - 1 + at);
    } else {
        for (; tap != 0; tap -= 2, at--) {
            u8 goal, now;
            u16 step;

            wr8(zEchoFilter - 2 + tap, 0);
            wr8(zTemp, rd8(zEchoFilter - 1 + tap) ^ 0x80);
            goal = rd8(EchoFilters - 1 + at) ^ 0x80;
            now = rd8(zTemp);
            step = FadeStep((u8)(goal - now), goal >= now);
            wr8(vEchoFilterStep - 2 + tap, low_byte(step));
            wr8(vEchoFilterStep - 1 + tap, high_byte(step));
        }
    }
    (void)rd8(zTrack);
}

/*
 * @routine SPC:1752 RaiseSongMark
 * WHAT IT DOES: Sequence command $F9: tells the game that the song has reached a place.
 * HOW: Counts zSongMark up, which MainLoop shows the S-CPU in port 1.
 * WAITS: no.
 * Entry: nothing. Exit: A, X and Y kept.
 */
void RaiseSongMark(void)
{
    (void)increase(zSongMark);
}

/*
 * @routine SPC:1755 ClearSongMark
 * WHAT IT DOES: Sequence command $FA: sets the mark for the game back to 0.
 * HOW: Zero to zSongMark.
 * WAITS: no.
 * Entry: nothing. Exit: A, X and Y kept.
 */
void ClearSongMark(void)
{
    wr8(zSongMark, 0);
}
