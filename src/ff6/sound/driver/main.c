/*
 * main.c: the driver's start, its endless loop, and the clocks that turn
 * timer ticks into music and effect ticks.
 */
#include "driver.h"

enum {
    ZERO_PAGE_CLEARED = 0xF0,
    TICK_PERIOD = 0x27,             /* timer 0: 39 times 125 us, 4.875 ms */
    MAIN_VOLUME = 0x3F,
    START_ECHO_DELAY = 5,
    GAIN_FIXED = 0xA0,
    KEY_REGISTERS = 5, ALL_REGISTERS = 17,   /* of DspShadowRegisters */
    FADE_TICKS = 7,                 /* timer ticks to a step of the S-CPU's fades */
    EFFECT_TEMPO = 0x78,
    LAST_WAIT = 2,                  /* ticks before the next event when a note is keyed off */
    FIRST_FREE_EFFECT_TRACK = 0x18, FIRST_FREE_EFFECT_BIT = 0x10
};

/*
 * @routine SPC:0200 DriverStart
 * WHAT IT DOES: Starts the sound driver once the S-CPU has uploaded it: clears its
 * memory, silences the DSP, starts the timers, and goes to work.
 * HOW: Zero page $00 to $EF to 0, and no song playing or kept (zSavedSong and zSong
 * together count down from 0 to $FFFF). Main and echo volumes, pitch modulation, noise
 * and echo switches to 0, the sample directory to its page, every voice's gain to a
 * fixed $A0 (the envelopes do the work). Timer 0 runs at 4.875 ms, timer 1 at 16 ms for
 * the echo delay. The echo buffer is set to delay 5 before the main volume goes up to
 * $3F. Falls into MainLoop.
 * WAITS: for the echo buffer to turn over (SetEchoDelay).
 * Entry: from the console's boot program after the upload. Exit: never.
 */
_Noreturn void DriverStart(void)
{
    u8 dsp_register;

    for (u8 at = 0; at != ZERO_PAGE_CLEARED; at++)
        wr8(at, 0);
    (void)decrease16(zSavedSong);
    WriteDsp(DSP_MAIN_LEFT, 0);
    WriteDsp(DSP_MAIN_RIGHT, 0);
    WriteDsp(DSP_ECHO_LEFT, 0);
    WriteDsp(DSP_ECHO_RIGHT, 0);
    WriteDsp(DSP_PITCH_MOD, 0);
    WriteDsp(DSP_NOISE, 0);
    WriteDsp(DSP_ECHO_ON, 0);
    WriteDsp(DSP_DIRECTORY, SampleDirectory >> 8);
    for (dsp_register = DSP_GAIN; dsp_register < DSP_END; dsp_register += DSP_VOICE) {
        wr8(DSP_ADDRESS, dsp_register);
        wr8(DSP_DATA, GAIN_FIXED);
    }

    wr8(CONTROL, 0x30);
    wr8(TIMER0, TICK_PERIOD);
    wr8(TIMER1, 0x80);
    wr8(TIMER2, 0x05);
    wr8(CONTROL, 0x07);
    wr8(zParam1, START_ECHO_DELAY);
    SetEchoDelay();
    WriteDsp(DSP_MAIN_LEFT, MAIN_VOLUME);
    WriteDsp(DSP_MAIN_RIGHT, MAIN_VOLUME);
    (void)decrease(zKeyOff);
    wr8(zFadeDivider, FADE_TICKS);
    (void)decrease(zEffectVolume + 1);
    MainLoop();
}

/* The DSP registers that are written every timer tick, from their copies. */
static void write_shadow_registers(void)
{
    u8 left;

    if (rd8(zSoundFlags) & SOUND_PLAIN)
        left = KEY_REGISTERS;
    else
        left = rd8(zModeFlags) & MODE_NO_ECHO_WRITES ? KEY_REGISTERS : ALL_REGISTERS;
    for (; left != 0; left--) {
        u8 source;

        copy8(DSP_ADDRESS, DspShadowRegisters - 1 + left);
        source = rd8(DspShadowSources - 1 + left);
        copy8(DSP_DATA, source);
    }
}

/* What the S-CPU can read back: ports 0 to 3. */
static void answer_ports(void)
{
    u8 music, mark;

    if (rd8(zSoundFlags) & SOUND_FADING_OUT) {
        music = rd8(zMusicVolumeFadeTime);
    } else {
        music = rd8(zMusicVoices);
        (void)rd8(StrayOperand);
    }
    wr16(PORT2, word(rd8(zJumpArmed), music));
    mark = rd8(zSongMark);
    wr16(PORT0, word(0, mark));
}

/* Works out every voice in zVoiceQueue, voice 0 on track 0 first. */
static void update_music_voices(void)
{
    u8 track = 0;

    for (;;) {
        u8 queue = shift_down(zVoiceQueue);

        if (queue & 1) {
            wr8(zTrack, track);
            UpdateVoice(track);
        } else if (queue >> 1 == 0) {
            return;
        }
        track += 2;
        (void)shift_up(zVoiceBit);
    }
}

/* The same for the effects, voice 7 on the last track first. */
static void update_effect_voices(void)
{
    u8 track = LAST_TRACK;

    for (;;) {
        u8 queue = shift_up(zVoiceQueue);

        if (queue & 0x80) {
            wr8(zTrack, track);
            UpdateVoice(track);
        } else if ((u8)(queue << 1) == 0) {
            return;
        }
        track -= 2;
        (void)shift_down(zVoiceBit);
    }
}

/*
 * @routine SPC:0272 MainLoop
 * WHAT IT DOES: The driver's endless loop: takes the S-CPU's commands at once, and on
 * every timer tick writes the DSP, answers the S-CPU, moves the sequences on and works
 * out what the voices should sound like next.
 * HOW: PollCommand until timer 0 has ticked. Then the shadow registers go to the DSP
 * (key on, pitch modulation, noise, flags, key off; and with them echo switches,
 * volumes, feedback and filter unless a mode bit holds the echo) and the key masks are
 * cleared. Port 1 answers with the song's mark, port 2 with the armed jump, port 3 with
 * the voices the song plays, or, while the music fades to silence, with the steps left;
 * in report mode ReportLevels answers instead. While paused nothing else happens.
 * Otherwise every seventh tick steps the S-CPU's fades, TickTracks runs the sequences,
 * and UpdateVoice each music voice that sounds and is not taken by an effect, then each
 * effect voice. The changed marks are dropped at the end, also for voices nobody worked
 * out. The choice for port 3 hides a two-byte instruction in the operand of another,
 * whose stray read of $ADEB does nothing.
 * WAITS: for timer 0.
 * Entry: jumped to with the stack empty, also by a command that starts the song or
 * pauses. Exit: never.
 */
_Noreturn void MainLoop(void)
{
    for (;;) {
        u8 voices;

        if (PollCommand())
            continue;
        if (rd8(COUNTER0) == 0)
            continue;

        write_shadow_registers();
        wr8(zKeyOff, 0);
        wr8(zKeyOn, 0);
        if (rd8(zModeFlags) & MODE_REPORT)
            ReportLevels();
        else
            answer_ports();

        if (rd16(zPausedMusic) == 0) {
            if (decrease(zFadeDivider) == 0) {
                wr8(zFadeDivider, FADE_TICKS);
                StepSoundFades();
            }
            if (TickTracks())
                continue;

            wr8(zVoiceBit, 1);
            voices = rd8(zEffectVoices);
            voices |= rd8(zSystemVoices);
            voices = (u8)~voices;
            voices &= rd8(zMusicVoices);
            voices &= rd8(zMusicStarted);
            wr8(zVoiceQueue, voices);
            update_music_voices();

            wr8(zVoiceBit, LAST_TRACK_BIT);
            voices = rd8(zEffectVoices);
            voices |= rd8(zSystemVoices);
            wr8(zVoiceQueue, voices);
            update_effect_voices();
        }
        wr16(zVolumeChanged, 0);
    }
}

/* One tick of one track: its next event when the wait is over, and the key
   off two ticks before it unless the note is held. */
static void tick_track(u8 track)
{
    u8 effect;

    wr8(zTrack, track);
    if (decrease(zTrackWait + track) == 0) {
        StepTrack(track);
    } else {
        effect = track >= FIRST_EFFECT_TRACK;
        if (rd8(zTrackWait + track) == LAST_WAIT) {
            u8 held = rd8(zMusicHold + effect);

            if ((held & rd8(zVoiceBit)) == 0) {
                bool taken = false;

                if (!effect) {
                    clear_bits(zMusicStarted, rd8(zVoiceBit));
                    held = rd8(zEffectVoices);
                    held |= rd8(zSystemVoices);
                    taken = held & rd8(zVoiceBit);
                }
                if (!taken)
                    set_bits(zKeyOff, rd8(zVoiceBit));
            }
        }
    }
    StepTrackFades(track);
}

/* One tick of every track in zVoiceQueue, from this one up. */
static void tick_queue(u8 track)
{
    for (;;) {
        u8 queue = shift_down(zVoiceQueue);

        if (queue & 1)
            tick_track(track);
        else if (queue >> 1 == 0)
            return;
        track += 2;
        (void)shift_up(zVoiceBit);
    }
}

/* Adds the tempo to the music clock; true when a music tick is due. */
static bool music_tick_due(void)
{
    u8 tempo, ratio;
    u16 clock;

    if (rd8(zModeFlags) & MODE_FAST)
        return true;
    tempo = rd8(zTempo + 1);
    ratio = rd8(zTempoScale + 1);
    if (ratio != 0) {
        u8 part = scale(tempo, ratio);

        if (rd8(zTempoScale + 1) & 0x80) {
            tempo = part != 0 ? part : 1;
        } else {
            u16 sum = (u16)((u8)(part << 1) + rd8(zTempo + 1));
            tempo = sum > 0xFF ? 0xFF : (u8)sum;
        }
    }
    clock = (u16)(tempo + rd8(zMusicClock));
    wr8(zMusicClock, low_byte(clock));
    return clock > 0xFF;
}

/*
 * @routine SPC:0308 TickTracks
 * WHAT IT DOES: Turns one timer tick into music and effect ticks: the song runs at its
 * own tempo, the effects at a fixed one.
 * HOW: The song's tempo, scaled by the S-CPU's ratio, is added to zMusicClock and a
 * carry is a music tick. A ratio below $80 speeds up by twice the ratio's part of the
 * tempo, held at $FF; $80 and up slows down to the ratio's part, at least 1; 0 leaves
 * the tempo alone. Fast forward ticks every time. A music tick runs every music track,
 * then the song's fades, then looks for a command. Then $78 is added to zEffectClock
 * the same way for tracks 12 to 15, the only ones the effects use. A tick counts the
 * track's wait down: at 0 StepTrack reads on; at 2 the note is keyed off, unless held
 * for a tie, slur or roll or, for the music, taken by an effect. The table of the two
 * hold masks is indexed through an INC Y that hides in the operand of a MOV.
 * WAITS: no.
 * Entry: nothing. Exit: true when a command in between restarted MainLoop.
 */
bool TickTracks(void)
{
    u16 clock;
    u8 voices;

    if (music_tick_due()) {
        wr8(zVoiceBit, 1);
        copy8(zVoiceQueue, zMusicVoices);
        tick_queue(0);
        StepSongFades();
        if (PollCommand())
            return true;
    }

    clock = (u16)(EFFECT_TEMPO + rd8(zEffectClock));
    wr8(zEffectClock, low_byte(clock));
    if (clock <= 0xFF)
        return false;
    wr8(zVoiceBit, FIRST_FREE_EFFECT_BIT);
    voices = rd8(zEffectVoices);
    voices |= rd8(zSystemVoices);
    wr8(zVoiceQueue, (u8)(voices << 4 | voices >> 4));
    tick_queue(FIRST_FREE_EFFECT_TRACK);
    return false;
}
