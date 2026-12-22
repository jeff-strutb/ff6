/*
 * voices.c: what a voice sounds like between its notes: volume, pan and
 * pitch as fades, slides, vibrato, tremolo and pan loops move them.
 */
#include "driver.h"

enum { PAN_FULL = 0x80, VOLUME_FULL = 0x7F, DEPTH_SCALE = 15 };

/* One tick of a volume or pan fade; time is its counter's address. */
static void step_fade(u16 time, u16 level, u16 step)
{
    u8 left = rd8(time);
    u8 before;
    u16 sum;

    if (left == 0)
        return;
    wr8(time, left - 1);
    copy16(zTemp, level);
    sum = rd16_high_first(step);
    sum += rd16(zTemp);
    wr8(level, low_byte(sum));
    before = rd8((u16)(level + 1));
    wr8((u16)(level + 1), high_byte(sum));
    if (high_byte(sum) != before)
        set_bits(zVolumeChanged, rd8(zVoiceBit));
}

/* One tick of a pitch slide: a 24-bit step on a 16-bit pitch and its fraction. */
static void step_slide(u8 track)
{
    u8 left, low;
    u16 fraction;
    uint32_t sum;

    copy8(zTemp, vSlideStepLow + track);
    copy16(zTemp + 1, vSlideStep + track);
    if (rd16(zTemp) == 0 && rd8(zTemp + 2) == 0)
        return;
    left = rd8(vSlideTime + track) - 1;
    if (left == 0) {
        wr16(vSlideStep + track, 0);
        wr8(vSlideStepLow + track, 0);
    }
    wr8(vSlideTime + track, left);
    low = rd8(vPitch + track);
    fraction = word(rd8(vSlideFraction + track), low);
    sum = (uint32_t)fraction + rd16(zTemp);
    wr8(vSlideFraction + track, (u8)sum);
    wr8(vPitch + track, (u8)(sum >> 8));
    sum = (sum >> 16) + rd8(zTemp + 2);
    sum += rd8(vPitch + 1 + track);
    wr8(vPitch + 1 + track, (u8)sum);
    set_bits(zPitchChanged, rd8(zVoiceBit));
}

/* One tick of the pan loop, which turns round at the end of its time. */
static void step_pan_loop(u8 track)
{
    u16 level;
    u8 high, before, left;

    if (rd8(vPanLoopDepth + track) == 0)
        return;
    copy16(zTemp, vPanLoopStep + track);
    high = rd8(vPanLoopLevel + 1 + track);
    wr8(zTemp + 2, high);
    level = word(rd8(vPanLoopLevel + track), high);
    level += rd16(zTemp);
    wr8(vPanLoopLevel + track, low_byte(level));
    before = rd8(vPanLoopLevel + 1 + track);
    wr8(vPanLoopLevel + 1 + track, high_byte(level));
    if (high_byte(level) != before)
        set_bits(zVolumeChanged, rd8(zVoiceBit));
    left = rd8(vPanLoopTimer + track) - 1;
    if (left == 0) {
        negate16(zTemp);
        copy16(vPanLoopStep + track, zTemp);
        left = rd8(vPanLoopRate + track);
    }
    wr8(vPanLoopTimer + track, left);
}

/*
 * @routine SPC:0654 StepTrackFades
 * WHAT IT DOES: One tick of everything that moves in a track by itself: vibrato and
 * tremolo delays, volume and pan fades, the pitch slide, the pan loop.
 * HOW: The two delays count down with the direct page moved to page one. A fade adds
 * its step while it has ticks left, and marks the voice only when the high byte
 * changes. The slide adds 24 bits to the pitch and its fraction and clears its step
 * when its time is up. The pan loop negates its step every time its timer runs out. An
 * effect track with a delay above reads into the stack page's free bottom, which the
 * stack never reaches.
 * WAITS: no.
 * Entry: X the track, zVoiceBit its voice. Exit: X kept.
 */
void StepTrackFades(u8 track)
{
    if (rd8(vVibratoDelayLeft + track) != 0)
        (void)decrease(vVibratoDelayLeft + track);
    if (rd8(vTremoloDelayLeft + track) != 0)
        (void)decrease(vTremoloDelayLeft + track);
    step_fade(vVolumeFadeTime + track, vVolume + track, vVolumeStep + track);
    step_fade(vPanFadeTime + track, vPan + track, vPanStep + track);
    step_slide(track);
    step_pan_loop(track);
}

/* The next turn of a vibrato or tremolo: its new step and what is left of
   its growth, which sits in one nibble of vLfoGrowth with the other LFO's in the other. */
static u16 turn(u8 track, u16 step, u8 other_growth, bool high_nibble)
{
    u8 growth;

    wr16(zTemp, rd16_high_first(step));
    if (!high_nibble)
        copy8(zMath2, zMath + 1);
    growth = rd8(vLfoGrowth + track);
    wr8(zTemp + 3, growth);
    wr8(zTemp + 3, rd8(zTemp + 3) & other_growth);
    if (high_nibble)
        growth >>= 4;
    return TurnLfo(growth & 0x07);
}

/* One tick of the vibrato and what it adds to the pitch. */
static void step_vibrato(u8 track)
{
    u16 level, part;
    u8 left;

    wr16(zMath, rd16_high_first(vVibratoStepNow + track));
    level = rd16_high_first(vVibratoLevel + track);
    level += rd16(zMath);
    wr16(zMath2, level);
    wr8(vVibratoLevel + track, low_byte(level));
    if (high_byte(level) != rd8(vVibratoLevel + 1 + track)) {
        u8 depth;

        wr8(vVibratoLevel + 1 + track, high_byte(level));
        double16(zMath2);

        /* the swing at full depth: 15/256 of the pitch */
        wr16(zTemp, (u16)(rd8(vPitch + 1 + track) * DEPTH_SCALE));
        part = scale(rd8(vPitch + track), DEPTH_SCALE);
        part += rd16(zTemp);
        wr16(zTemp, part);

        /* times the level, a signed fraction */
        depth = rd8(zMath2 + 1);
        wr16(zTemp + 2, (u16)(depth * high_byte(part)));
        left = rd8(zTemp);
        part = scale(left, rd8(zMath2 + 1));
        part += rd16(zTemp + 2);
        wr16(zTemp + 2, part);
        left = rd8(zMath2);
        part = scale(left, rd8(zTemp + 1));
        part += rd16(zTemp + 2);
        wr16(zTemp + 2, part);
        if (rd8(zMath2 + 1) & 0x80) {
            part -= rd16(zTemp);
            wr16(zTemp + 2, part);
        }
        part = rd16_high_first(vVibratoPitch + track);
        if (part != rd16(zTemp + 2)) {
            wr16(vVibratoPitch + track, rd16(zTemp + 2));
            set_bits(zPitchChanged, rd8(zVoiceBit));
        }
    }

    left = rd8(vVibratoTimer + track) - 1;
    if (left == 0) {
        u8 growth;

        wr16(vVibratoStepNow + track, turn(track, vVibratoStep + track, 0x70, false));
        growth = rd8(zTemp + 2);
        growth |= rd8(zTemp + 3);
        wr8(vLfoGrowth + track, growth);
        left = rd8(vVibratoRate + track);
    }
    wr8(vVibratoTimer + track, left);
}

/* One tick of the tremolo. */
static void step_tremolo(u8 track)
{
    u16 level;
    u8 left;

    level = rd16_high_first(vTremoloStepNow + track);
    wr16(zMath, level);
    wr8(zMath2, high_byte(level));
    level = rd16_high_first(vTremoloLevel + track);
    level += rd16(zMath);
    wr8(vTremoloLevel + track, low_byte(level));
    if (high_byte(level) != rd8(vTremoloLevel + 1 + track)) {
        wr8(vTremoloLevel + 1 + track, high_byte(level));
        set_bits(zVolumeChanged, rd8(zVoiceBit));
    }
    left = rd8(vTremoloTimer + track) - 1;
    if (left == 0) {
        u8 growth;

        wr16(vTremoloStepNow + track, turn(track, vTremoloStep + track, 0x07, true));
        growth = rd8(zTemp + 2);
        growth = (u8)(growth << 4 | growth >> 4);
        growth |= rd8(zTemp + 3);
        wr8(vLfoGrowth + track, growth);
        left = rd8(vTremoloRate + track);
    }
    wr8(vTremoloTimer + track, left);
}

/*
 * @routine SPC:0745 UpdateVoice
 * WHAT IT DOES: One timer tick of a sounding voice: moves its vibrato and tremolo, and
 * writes its volume and pitch to the DSP if they changed.
 * HOW: Both run once their delay is over. The vibrato's level climbs by its step; when
 * its high byte changes, 15/256 of the pitch times the level, taken as a signed
 * fraction, is the new vVibratoPitch. When the timer of either runs out, TurnLfo gives
 * the next step and the growth left goes back into its nibble of vLfoGrowth. The
 * tremolo's level is used as it is by WriteVoiceVolume. Nothing is written when no
 * voice at all has changed; else the voice's DSP registers are its number times 16.
 * WAITS: no.
 * Entry: X the track, zVoiceBit its voice. Exit: X kept.
 */
void UpdateVoice(u8 track)
{
    u8 depth = rd8(vVibratoDepth + track);
    u8 voice;

    if (depth != 0) {
        wr8(zParam, depth);
        if (rd8(vVibratoDelayLeft + track) == 0)
            step_vibrato(track);
    }
    depth = rd8(vTremoloDepth + track);
    if (depth != 0) {
        wr8(zParam, depth);
        if (rd8(vTremoloDelayLeft + track) == 0)
            step_tremolo(track);
    }

    if (rd16(zVolumeChanged) == 0)
        return;
    wr8(zTemp, track & 0x0F);
    voice = rd8(zTemp);
    wr8(zTemp + 1, (u8)(voice << 4) >> 1);
    voice = rd8(zVoiceBit);
    voice &= rd8(zVolumeChanged);
    if (voice != 0) {
        clear_bits(zVolumeChanged, voice);
        WriteVoiceVolume(track);
    }
    voice = rd8(zVoiceBit);
    voice &= rd8(zPitchChanged);
    if (voice != 0) {
        clear_bits(zPitchChanged, voice);
        set_bits(zTemp + 1, DSP_PITCH);
        WriteVoicePitch(track);
    }
}

/* Where a voice stands, 0 left to $FF right turned round for the left side;
   $80 in mono and for system sounds. */
static void work_out_pan(u8 track)
{
    u8 pan;

    wr8(zTemp + 2, PAN_FULL);
    if (rd8(zSoundFlags) & SOUND_MONO)
        return;
    if (rd8(zSoundFlags) & SOUND_PLAIN)
        return;
    pan = rd8(zVoiceBit);
    if (pan & rd8(zSystemVoices))
        return;
    pan = rd8(vPan + 1 + track);
    if (track >= FIRST_EFFECT_TRACK)
        pan = AddPan(rd8(zEffectPan + 1) ^ 0x80, pan);
    pan = AddPan(rd8(vPanLoopLevel + 1 + track), pan);
    wr8(zTemp + 2, (u8)~pan);
}

/* How loud a voice is: its volume, its tremolo, and the volumes over it. */
static u8 work_out_volume(u8 track)
{
    u8 volume = rd8(vVolume + 1 + track);
    u8 tremolo, over, voice;

    wr8(zTemp + 3, volume);
    tremolo = rd8(vTremoloLevel + 1 + track);
    if (tremolo != 0) {
        volume = scale((u8)(tremolo << 1), volume);
        if (!(tremolo & 0x80)) {
            volume += rd8(zTemp + 3);
            if (volume & 0x80)
                volume = VOLUME_FULL;
        }
    }
    if (track < FIRST_EFFECT_TRACK) {
        volume = scale(rd8(zMusicVolume + 1), volume);
        voice = rd8(zVoiceBit);
        if (voice & rd8(zFullVolume))
            return volume;
        over = rd8(zSongVolume);
    } else {
        voice = rd8(zVoiceBit);
        over = voice & rd8(zSystemVoices) ? 0xFF : rd8(zEffectVolume + 1);
    }
    return scale(over, volume);
}

/*
 * @routine SPC:0888 WriteVoiceVolume
 * WHAT IT DOES: Works out how loud a voice is on the left and on the right and writes
 * it to the DSP.
 * HOW: The pan is the track's, moved by the pan loop and, for effects, by the S-CPU's
 * effect pan; mono and system sounds stand in the middle. The volume is the track's; a
 * positive tremolo level adds its part up to $7F, a negative one leaves its part. Music
 * is scaled by the S-CPU's music volume and by the song's own unless the voice ignores
 * that; effects by the S-CPU's effect volume; system sounds by neither. Left and right
 * get the pan and its complement as fractions, 0 when the voice is muted. zVoiceLevels
 * keeps both, and the DSP is written only where it differs. The loop runs until bit 1
 * of the register number comes on.
 * WAITS: no.
 * Entry: X the track; zTemp twice the voice's number, zTemp + 1 its DSP_VOLUME_LEFT
 * register. Exit: X kept, zTemp + 1 the voice's DSP_PITCH register.
 */
void WriteVoiceVolume(u8 track)
{
    u8 side, volume, at;

    work_out_pan(track);
    wr8(zTemp + 3, work_out_volume(track));
    side = rd8(zTemp + 2);
    do {
        volume = scale(rd8(zTemp + 3), side);
        at = rd8(zVoiceBit);
        if (at & rd8(zMutedVoices))
            volume = 0;
        at = rd8(zTemp);
        wr8(zVoiceLevels + at, volume);
        copy8(DSP_ADDRESS, zTemp + 1);
        if (rd8(DSP_DATA) != volume)
            wr8(DSP_DATA, volume);
        side = (u8)~rd8(zTemp + 2);
        flip_bits(zTemp, 1);
        (void)increase(zTemp + 1);
    } while (!(rd8(zTemp + 1) & DSP_PITCH));
}

/*
 * @routine SPC:0961 TurnLfo
 * WHAT IT DOES: Turns a vibrato or tremolo round at the end of a swing: gives the step
 * for the next one, and lets a delayed one grow to its full depth.
 * HOW: The step is negated. The depth's top bits give the shape: below $80 it swings up
 * from the note and back, $80 to $BF down and back, $C0 up to both sides. While growth
 * is left it counts down, and a quarter of the full step is added: for the first two
 * shapes on the turns that leave the note, so the fourth swing has full depth; for the
 * last on every turn, up to twice the step, which takes the swing from one side to the
 * other. A swing to both sides without a delay has no growth, so it only goes up and
 * back like the first shape, an original bug.
 * WAITS: no.
 * Entry: A growth left, 0 to 7; zMath the step now, zMath2 bit 7 its direction, zTemp
 * the full step, zParam the depth and shape. Exit: YA the new step, zTemp + 2 the
 * growth left; X kept.
 */
u16 TurnLfo(u8 growth)
{
    u16 step;

    wr8(zTemp + 2, 0);
    if (rd8(zParam) >= LFO_BOTH) {
        if (growth != 0) {
            wr8(zTemp + 2, growth - 1);
            if (rd8(zMath + 1) & 0x80)
                negate16(zMath);
            halve16(zTemp);
            halve16(zTemp);
            step = rd16(zTemp);
            step += rd16(zMath);
            wr16(zMath, step);
            if (rd8(zMath2) & 0x80)
                return rd16(zMath);
        }
        negate16(zMath);
        return rd16(zMath);
    }

    if (rd8(zParam) >= LFO_DOWN) {
        negate16(zMath);
        if (growth == 0)
            return rd16(zMath);
        wr8(zTemp + 2, growth - 1);
        if (!(rd8(zMath + 1) & 0x80))
            return rd16(zMath);
        halve16(zTemp);
        halve16(zTemp);
        negate16(zTemp);
    } else {
        negate16(zMath);
        if (growth == 0)
            return rd16(zMath);
        wr8(zTemp + 2, growth - 1);
        if (rd8(zMath + 1) & 0x80)
            return rd16(zMath);
        halve16(zTemp);
        halve16(zTemp);
    }
    step = rd16(zTemp);
    step += rd16(zMath);
    return step;
}

/*
 * @routine SPC:0FD4 AddPan
 * WHAT IT DOES: Moves a pan by a signed offset and holds it between 0 and $FF.
 * HOW: A carry means past the right end when the offset is positive; none means past
 * the left end when it is negative.
 * WAITS: no.
 * Entry: A the offset, Y the pan. Exit: A the sum; X and Y kept.
 */
u8 AddPan(u8 offset, u8 pan)
{
    u16 sum;

    wr8(zMath, offset);
    sum = (u16)(pan + rd8(zMath));
    if (rd8(zMath) & 0x80)
        return sum > 0xFF ? (u8)sum : 0;
    return sum > 0xFF ? 0xFF : (u8)sum;
}
