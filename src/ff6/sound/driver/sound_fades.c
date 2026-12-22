/*
 * sound_fades.c: the volumes, the pan and the tempo and pitch ratios the
 * S-CPU sets, at once or as a fade.
 *
 * Each is a word in 1/256 with a step and a time. The two bytes of a command
 * are the time and the target; time 0 sets the target at once.
 */
#include "driver.h"

enum { SET_BOTH = 0x80, SET_NONE = 0x82, COMMAND_STOP_EFFECTS = 0xF2 };

/* The target is reached at once. */
static void set_level(u16 level, u16 step, u8 target)
{
    wr8((u16)(level + 1), target);
    wr8(level, 0);
    wr8((u16)(step + 1), 0);
    wr8(step, 0);
}

/* The target is reached step by step. */
static void start_fade(u16 level, u16 step, u8 distance, bool up)
{
    wr16(step, FadeStep(distance, up));
    wr8(level, 0);
}

/* Sets one of the volumes or the effect pan, or fades it. A target it already has ends the
   fade instead. */
static void set_or_fade(u16 level, u16 step, u16 time)
{
    u8 target = rd8(zParam2);
    u8 ticks = rd8(zParam1);
    u8 now = 0;

    wr8(time, ticks);
    if (ticks != 0) {
        now = rd8((u16)(level + 1));
        if (target == now)
            wr8(time, 0);
    }
    if (ticks == 0 || target == now)
        set_level(level, step, target);
    else
        start_fade(level, step, (u8)(target - now), target > now);
}

/* The same for the two ratios, which count from $80 round to $7F, so that
   a fade passes through 0, the ratio that changes nothing. */
static void set_or_fade_ratio(u16 level, u16 step, u16 time)
{
    u8 target = rd8(zParam2);
    u8 ticks = rd8(zParam1);
    u8 now = 0, goal = target ^ 0x80;

    wr8(time, ticks);
    if (ticks != 0) {
        copy8(zParam, (u16)(level + 1));
        flip_bits(zParam, 0x80);
        now = rd8(zParam);
        if (goal == now)
            wr8(time, 0);
    }
    if (ticks == 0 || goal == now)
        set_level(level, step, target);
    else
        start_fade(level, step, (u8)(goal - now), goal > now);
}

/*
 * @routine SPC:0C6A SetVolumes
 * WHAT IT DOES: Commands $80 to $82: sets or fades the volume of the music and the
 * effects together, of the music, or of the effects.
 * HOW: The command itself counts the volumes to do: $80 is made $81 and runs to $83,
 * two rounds; $81 and $82 run one, $82 from the effects' words on. A fade of the music
 * to 0 is noted in zSoundFlags, so the S-CPU can follow it in port 3; the carry that
 * says so is cleared by a CLRC that hides in the operand of a MOV.
 * WAITS: no.
 * Entry: zCommand, zParam1 the time, zParam2 the volume. Exit: nothing kept.
 */
void SetVolumes(void)
{
    u8 command = rd8(zCommand);
    u8 last, which = 0;
    bool to_silence = false;

    if (command < SET_NONE)
        to_silence = rd8(zParam2) == 0;
    put_bit(zSoundFlags, SOUND_FADING_OUT, to_silence);

    if (rd8(zCommand) & 1) {
        last = command + 1;
    } else if (rd8(zCommand) & 2) {
        last = command + 1;
        which = zEffectVolume - zMusicVolume;
    } else {
        (void)increase(zCommand);
        last = command + 3;
    }
    wr8(zTemp, last);
    for (;;) {
        set_or_fade(zMusicVolume + which, zMusicVolumeStep + which, zMusicVolumeFadeTime + which);
        (void)increase(zCommand);
        last = rd8(zTemp);
        if (rd8(zCommand) == last)
            break;
        which += zEffectVolume - zMusicVolume;
    }
    wr8(zVolumeChanged, ALL);
}

/*
 * @routine SPC:0CC5 FadeStep
 * WHAT IT DOES: Works out what a fade has to add each tick to cover its way in its
 * time. Every fade of the driver uses it.
 * HOW: The distance divided by zParam1, eight bits before and eight behind the point,
 * negated for a way down.
 * WAITS: no.
 * Entry: A the distance as a subtraction leaves it, C set when the way is up; zParam1
 * the time, not 0. Exit: YA the step, also in zMath.
 */
u16 FadeStep(u8 distance, bool up)
{
    u8 ticks;
    Division d;

    if (!up)
        distance = (u8)-distance;
    ticks = rd8(zParam1);
    d = divide(distance, ticks);
    wr8(zMath + 1, d.quotient);
    d = divide(word(0, d.remainder), ticks);
    wr8(zMath, d.quotient);
    if (!up)
        negate16(zMath);
    return rd16(zMath);
}

/*
 * @routine SPC:0CE5 SetEffectPan
 * WHAT IT DOES: Command $83: sets or fades where the effects stand between left and
 * right, for an effect that follows something on the screen.
 * HOW: At once with time 0 or when it is there already, else by FadeStep.
 * WAITS: no.
 * Entry: zParam1 the time, zParam2 the pan. Exit: nothing kept.
 */
void SetEffectPan(void)
{
    set_or_fade(zEffectPan, zEffectPanStep, zEffectPanFadeTime);
    wr8(zVolumeChanged, ALL);
}

/*
 * @routine SPC:0D09 SetTempoScale
 * WHAT IT DOES: Command $84: speeds the music up or slows it down, at once or bit by
 * bit.
 * HOW: As SetEffectPan, but the way is measured with the top bit turned round, from $80
 * (half) through 0 (as written) to $7F (nearly double). It marks the pitches as
 * changed, which they are not.
 * WAITS: no.
 * Entry: zParam1 the time, zParam2 the ratio. Exit: nothing kept.
 */
void SetTempoScale(void)
{
    set_or_fade_ratio(zTempoScale, zTempoScaleStep, zTempoScaleFadeTime);
    wr8(zPitchChanged, ALL);
}

/*
 * @routine SPC:0D35 SetPitchScale
 * WHAT IT DOES: Command $85: raises or lowers the pitch of all the music, at once or
 * bit by bit.
 * HOW: As SetTempoScale.
 * WAITS: no.
 * Entry: zParam1 the time, zParam2 the ratio. Exit: nothing kept.
 */
void SetPitchScale(void)
{
    set_or_fade_ratio(zPitchScale, zPitchScaleStep, zPitchScaleFadeTime);
    wr8(zPitchChanged, ALL);
}

/*
 * @routine SPC:1138 StepSoundFades
 * WHAT IT DOES: One step of every fade the S-CPU has started.
 * HOW: Each with time left adds its step, and marks its voices when the high byte
 * changes: the music's voices or the effects'. Once an effect volume fade has ended at
 * 0 the effects are stopped as by command $F2 and the volume set back to $FF for the
 * next one. The tempo ratio needs no mark.
 * WAITS: no.
 * Entry: nothing. Exit: nothing kept.
 */
void StepSoundFades(void)
{
    u16 level;
    bool moved;

    if (rd8(zMusicVolumeFadeTime) != 0) {
        (void)decrease(zMusicVolumeFadeTime);
        level = rd16(zMusicVolumeStep);
        level += rd16(zMusicVolume);
        moved = high_byte(level) != rd8(zMusicVolume + 1);
        wr16(zMusicVolume, level);
        if (moved)
            set_bits(zVolumeChanged, rd8(zMusicVoices));
    }
    if (rd8(zEffectVolumeFadeTime) != 0) {
        level = rd16(zEffectVolumeStep);
        level += rd16(zEffectVolume);
        moved = high_byte(level) != rd8(zEffectVolume + 1);
        wr16(zEffectVolume, level);
        if (moved)
            set_bits(zVolumeChanged, rd8(zEffectVoices));
        if (decrease(zEffectVolumeFadeTime) == 0 && high_byte(level) == 0) {
            wr8(zEffectVolume + 1, ALL);
            wr8(zCommand, COMMAND_STOP_EFFECTS);
            StopSounds();
        }
    }
    if (rd8(zEffectPanFadeTime) != 0) {
        (void)decrease(zEffectPanFadeTime);
        level = rd16(zEffectPanStep);
        level += rd16(zEffectPan);
        moved = high_byte(level) != rd8(zEffectPan + 1);
        wr16(zEffectPan, level);
        if (moved)
            set_bits(zVolumeChanged, rd8(zEffectVoices));
    }
    if (rd8(zTempoScaleFadeTime) != 0) {
        (void)decrease(zTempoScaleFadeTime);
        level = rd16(zTempoScaleStep);
        level += rd16(zTempoScale);
        wr16(zTempoScale, level);
    }
    if (rd8(zPitchScaleFadeTime) != 0) {
        (void)decrease(zPitchScaleFadeTime);
        level = rd16(zPitchScaleStep);
        level += rd16(zPitchScale);
        moved = high_byte(level) != rd8(zPitchScale + 1);
        wr16(zPitchScale, level);
        if (moved)
            set_bits(zPitchChanged, rd8(zMusicVoices));
    }
}
