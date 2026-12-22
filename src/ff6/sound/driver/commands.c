/*
 * commands.c: the commands the S-CPU gives through the four ports, but for
 * those that start songs and effects or send data.
 */
#include "driver.h"

enum {
    COMMAND_SONGS = 0x10, COMMAND_SYSTEM_SOUNDS = 0x20, COMMAND_UNUSED = 0x30,
    CONTROL_LOW_END = 0x90, CONTROL_HIGH = 0xF0,
    STOP_MUSIC_ONLY = 0x01, STOP_EFFECTS_ONLY = 0x02, VOICE_3_BIT = 0x08,
    TICK_PERIOD = 0x27, TICK_PERIOD_FAST = 0x01,
    MODE_COMMAND_REPORT = 1, MODE_COMMAND_NO_ECHO = 2, MODE_COMMAND_RESET = 0xF0
};

/*
 * @routine SPC:064D ClearPorts
 * WHAT IT DOES: Empties the ports the S-CPU writes, so that a command is taken once.
 * HOW: Bit 4 of the control register clears ports 0 and 1; the timers stay on.
 * WAITS: no.
 * Entry: nothing. Exit: A, X and Y kept.
 */
void ClearPorts(void)
{
    wr8(CONTROL, 0x17);
    wr8(CONTROL, 0x07);
}

/*
 * @routine SPC:09E1 PollCommand
 * WHAT IT DOES: Looks for a command from the S-CPU and carries it out.
 * HOW: Port 0 not 0 is a command, read until two reads agree; all four ports are kept
 * in zCommand on, the ports cleared, and the command answered in port 0. $10 to $1F go
 * through SongCommands by RET, $20 to $2F are system sounds, $80 up go to
 * RunControlCommand, the rest does nothing.
 * WAITS: as long as the command does.
 * Entry: nothing. Exit: true when the command goes to MainLoop, a song started or
 * everything paused, instead of returning.
 */
bool PollCommand(void)
{
    u8 command;
    u16 ports;

    if (rd8(PORT0) == 0)
        return false;
    do {
        command = rd8(PORT0);
    } while (rd8(PORT0) != command);
    wr16(zParam2, rd16(PORT2));
    ports = rd16(PORT0);
    wr16(zCommand, ports);
    ClearPorts();
    command = low_byte(ports);
    wr8(PORT0, command);

    if (command & 0x80)
        return RunControlCommand(command);
    if (command < COMMAND_SONGS || command >= COMMAND_UNUSED)
        return false;
    if (command >= COMMAND_SYSTEM_SOUNDS) {
        PlaySystemSound(command);
        return false;
    }
    (void)rd16_high_first(SongCommands + 2 * (command & 0x0F));
    switch (command) {
    case 0x10: PlaySong(); return true;
    case 0x11: PlaySongPart2(); return true;
    case 0x14: SaveAndPlaySong(); return true;
    case 0x15: SaveAndPlaySongPart2(); return true;
    case 0x18: PlayEffect(); return false;
    default: NoCommand(); return false;
    }
}

/*
 * @routine SPC:0C54 RunControlCommand
 * WHAT IT DOES: Runs a command from $80 up: volumes, pan, tempo, pitch, pause, stop,
 * echo, transfers.
 * HOW: $80 to $8F and $F0 to $FF share ControlCommands, entered by RET; $90 to $EF do
 * nothing.
 * WAITS: as long as the command does.
 * Entry: X the command. Exit: true when the command goes to MainLoop instead of
 * returning.
 */
bool RunControlCommand(u8 command)
{
    if (command < CONTROL_HIGH && command >= CONTROL_LOW_END)
        return false;
    (void)rd16_high_first(ControlCommands + 2 * (command & 0x1F));
    switch (command) {
    case 0x80: case 0x81: case 0x82: SetVolumes(); return false;
    case 0x83: SetEffectPan(); return false;
    case 0x84: SetTempoScale(); return false;
    case 0x85: SetPitchScale(); return false;
    case 0x89: ArmSongJump(); return false;
    case 0xF0: case 0xF1: case 0xF2: StopSounds(); return false;
    case 0xF3: SetMono(); return false;
    case 0xF4: MuteVoices(); return false;
    case 0xF5: return PauseSounds();
    case 0xF6: SetFastForward(); return false;
    case 0xFC: SetEchoDelay(); return false;
    case 0xFD: WriteDspDirect(); return false;
    case 0xFE: ReceiveTransfer(); return false;
    case 0xFF: SetDriverMode(); return false;
    default: NoCommand(); return false;
    }
}

/*
 * @routine SPC:0D61 SetMono
 * WHAT IT DOES: Command $F3: chooses mono or stereo sound, the menu's setting.
 * HOW: A bit that WriteVoiceVolume looks at; every volume is worked out again.
 * WAITS: no.
 * Entry: zParam1 0 for stereo, else mono. Exit: nothing kept.
 */
void SetMono(void)
{
    if (rd8(zParam1) == 0)
        clear_bits(zSoundFlags, SOUND_MONO);
    else
        set_bits(zSoundFlags, SOUND_MONO);
    wr8(zVolumeChanged, ALL);
}

/*
 * @routine SPC:0D6F StopSounds
 * WHAT IT DOES: Commands $F0 to $F2: stops the music and the effects, the music alone,
 * or the effects alone.
 * HOW: The command's low two bits leave one half out. The music's voices are keyed off
 * unless an effect has them, and no song is playing, paused or kept after it. The
 * effects' voices are keyed off and every effect track stopped; of the voices only
 * zEffectVoices is gone through, so a system sound plays on.
 * WAITS: no.
 * Entry: zCommand. Exit: nothing kept.
 */
void StopSounds(void)
{
    u8 voices, track;

    if (!(rd8(zCommand) & STOP_EFFECTS_ONLY)) {
        voices = rd8(zEffectVoices);
        voices |= rd8(zSystemVoices);
        voices = (u8)~voices;
        set_bits(zKeyOff, voices);
        clear_bits(zKeyOn, voices);
        clear_bits(zEchoOn, voices);
        clear_bits(zPitchModOn, voices);
        clear_bits(zNoiseOn, voices);
        wr8(zMusicVoices, 0);
        wr8(zPausedMusic, 0);
        wr8(zMusicEcho, 0);
        wr8(zMusicPitchMod, 0);
        wr8(zMusicNoise, 0);
        wr8(zVoiceQueue, 0);
        wr8(zSavedSong, NO_SONG);
        wr8(zSong, NO_SONG);
        clear_bits(zSoundFlags, SOUND_FADING_OUT);
        if (rd8(zCommand) & STOP_MUSIC_ONLY)
            return;
    }

    voices = rd8(zEffectVoices);
    set_bits(zKeyOff, voices);
    clear_bits(zKeyOn, voices);
    clear_bits(zVolumeChanged, voices);
    clear_bits(zPitchChanged, voices);
    wr8(zTemp2, voices);
    track = LAST_TRACK;
    wr8(zVoiceBit, LAST_TRACK_BIT);
    do {
        if (shift_up(zTemp2) & 0x80)
            StopTrack(track);
        track -= 2;
        (void)shift_down(zVoiceBit);
    } while (!(rd8(zVoiceBit) & VOICE_3_BIT));
}

/*
 * @routine SPC:0DC3 MuteVoices
 * WHAT IT DOES: Command $F4: silences the voices of a mask while they play on.
 * HOW: WriteVoiceVolume writes 0 for them; every volume is worked out again.
 * WAITS: no.
 * Entry: zParam1 the voices. Exit: nothing kept.
 */
void MuteVoices(void)
{
    copy8(zMutedVoices, zParam1);
    wr8(zVolumeChanged, ALL);
}

/*
 * @routine SPC:0DCA PauseSounds
 * WHAT IT DOES: Command $F5: holds the music and the effects where they are, or lets
 * them go on.
 * HOW: To pause, every voice's envelope is switched off, so that it stands still, its
 * volumes go to 0, and the voices that play move to zPausedMusic and zPausedEffects,
 * unless nothing plays; MainLoop does nothing while either holds one. Then the stack is
 * emptied and MainLoop entered anew. To go on, the envelopes are switched on, the masks
 * moved back and all volumes worked out again. A system sound's voice is not held: it
 * goes on with the rest.
 * WAITS: no.
 * Entry: zParam1 0 to go on, else pause. Exit: true (to MainLoop) for a pause, false
 * after going on.
 */
bool PauseSounds(void)
{
    u8 dsp_register, at;
    u16 playing;

    if (rd8(zParam1) == 0) {
        for (dsp_register = DSP_ENVELOPE; dsp_register < DSP_END; dsp_register += DSP_VOICE) {
            wr8(DSP_ADDRESS, dsp_register);
            set_bits(DSP_DATA, 0x80);
        }
        playing = rd16(zPausedMusic);
        if (playing != 0) {
            wr8(zVolumeChanged, ALL);
            wr8(zMusicVoices, low_byte(playing));
            wr8(zEffectVoices, high_byte(playing));
            wr16(zPausedMusic, 0);
        }
        return false;
    }

    for (dsp_register = DSP_ENVELOPE; dsp_register < DSP_END; dsp_register += DSP_VOICE) {
        wr8(DSP_ADDRESS, dsp_register);
        clear_bits(DSP_DATA, 0x80);
    }
    for (dsp_register = DSP_VOLUME_LEFT; dsp_register < DSP_END; dsp_register += DSP_VOICE) {
        wr8(DSP_ADDRESS, dsp_register);
        wr8(DSP_DATA, 0);
        wr8(DSP_ADDRESS, dsp_register + 1);
        wr8(DSP_DATA, 0);
    }
    copy8(zTemp, zMusicVoices);
    copy8(zTemp + 1, zEffectVoices);
    playing = rd16(zTemp);
    if (playing != 0) {
        wr16(zPausedMusic, playing);
        wr8(zMusicVoices, 0);
        wr8(zEffectVoices, 0);
        wr8(zVolumeChanged, 0);
    }
    wr8(zKeyOn, 0);
    for (at = 16; at != 0; at--)
        wr8(zVoiceLevels - 1 + at, 0);
    return true;
}

/*
 * @routine SPC:0F83 SetFastForward
 * WHAT IT DOES: Command $F6: runs the music as fast as it will go, or at its own speed
 * again.
 * HOW: Timer 0 is set to its shortest period, and TickTracks makes every timer tick a
 * music tick.
 * WAITS: no.
 * Entry: zParam1 0 for normal, else fast. Exit: nothing kept.
 */
void SetFastForward(void)
{
    bool fast = rd8(zParam1) != 0;

    put_bit(zModeFlags, MODE_FAST, fast);
    wr8(CONTROL, 0x06);
    wr8(TIMER0, fast ? TICK_PERIOD_FAST : TICK_PERIOD);
    wr8(CONTROL, 0x07);
}

/*
 * @routine SPC:0F9C ArmSongJump
 * WHAT IT DOES: Command $89: lets the song go on past the part it repeats, for music
 * that follows what happens in the game.
 * HOW: Every music voice takes its next conditional jump (sequence command $FC). Port 2
 * shows the voices that have still to do so.
 * WAITS: no.
 * Entry: nothing. Exit: nothing kept.
 */
void ArmSongJump(void)
{
    copy8(zJumpArmed, zMusicVoices);
    copy8(PORT2, zMusicVoices);
}

/*
 * @routine SPC:0FA3 SetDriverMode
 * WHAT IT DOES: Command $FF: sets one of the driver's modes, or gives the sound
 * processor back to the console.
 * HOW: The first parameter is 1 for the level report, 2 for holding the echo's
 * registers, each on when the second is not 0; $F0 switches the DSP to reset, muted,
 * with echo writes off, and jumps to the boot program.
 * WAITS: no.
 * Entry: zParam1, zParam2. Exit: nothing kept; never after $F0.
 */
void SetDriverMode(void)
{
    u8 mode = rd8(zParam1);

    if (mode == MODE_COMMAND_REPORT) {
        bool on = rd8(zParam2) != 0;

        put_bit(zModeFlags, MODE_REPORT, on);
    } else if (mode == MODE_COMMAND_NO_ECHO) {
        bool on = rd8(zParam2) != 0;

        put_bit(zModeFlags, MODE_NO_ECHO_WRITES, on);
    } else if (mode == MODE_COMMAND_RESET) {
        WriteDsp(DSP_FLAGS, 0xE0);
        wr8(CONTROL, 0x80);
        RunBootRom();
    }
}

/*
 * @routine SPC:0FD3 NoCommand
 * WHAT IT DOES: What a command number without a meaning does: nothing.
 * HOW: A RET. The sequence commands that end a slur and a roll come here too:
 * FindNextNote has done their work.
 * WAITS: no.
 * Entry: nothing. Exit: everything kept.
 */
void NoCommand(void)
{
}
