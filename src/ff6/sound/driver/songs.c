/*
 * songs.c: starting a song, and keeping one aside to go back to.
 */
#include "driver.h"

enum {
    FIRST_PART = 0x10, SECOND_PART = 0x20,      /* the end of each set in the song's header */
    SONG_NOT_KEPT = 0x2F, START_TEMPO = 0x01,
    SONG_NOISE = 0xE0,                          /* the bits of zDspFlags that are not the frequency */
    RESTORE_COMMAND = 0x81, RESTORE_FADE = 0x10, RESTORE_FROM = 0x20,
    TRACK_PAGES_END = SavedTracks >> 8, ZERO_PAGE_KEPT = 0x80, PAGE_ONE_KEPT = 0xA0
};

/*
 * @routine SPC:0A1B SaveAndPlaySong
 * WHAT IT DOES: Command $14: keeps the song now playing aside and starts another.
 * HOW: SaveSong, then falls into PlaySong.
 * WAITS: for the S-CPU's upload.
 * Entry: zParam1 the song, zParam2 its volume. Exit: to MainLoop.
 */
void SaveAndPlaySong(void)
{
    SaveSong();
    PlaySong();
}

/*
 * @routine SPC:0A1E PlaySong
 * WHAT IT DOES: Command $10: starts a song.
 * HOW: The first set of tracks in its header, then StartSong.
 * WAITS: for the S-CPU's upload.
 * Entry: zParam1 the song, zParam2 its volume. Exit: to MainLoop.
 */
void PlaySong(void)
{
    wr8(zSongPart, FIRST_PART);
    StartSong();
}

/*
 * @routine SPC:0A23 SaveAndPlaySongPart2
 * WHAT IT DOES: Command $15: keeps the song now playing aside and starts another from
 * its second set of tracks.
 * HOW: SaveSong, then falls into PlaySongPart2.
 * WAITS: for the S-CPU's upload.
 * Entry: zParam1 the song, zParam2 its volume. Exit: to MainLoop.
 */
void SaveAndPlaySongPart2(void)
{
    SaveSong();
    PlaySongPart2();
}

/*
 * @routine SPC:0A26 PlaySongPart2
 * WHAT IT DOES: Command $11: starts a song from its second set of tracks, another way
 * into the same music.
 * HOW: The second set in its header, then falls into StartSong.
 * WAITS: for the S-CPU's upload.
 * Entry: zParam1 the song, zParam2 its volume. Exit: to MainLoop.
 */
void PlaySongPart2(void)
{
    wr8(zSongPart, SECOND_PART);
    StartSong();
}

/* The kept song goes on where it was: its voices are silent until the volume
   fade that RestoreSong starts brings them back. */
static void resume_song(void)
{
    u8 track = 0;

    wr8(zDspFlags, rd8(zDspFlags) & SONG_NOISE);
    set_bits(zDspFlags, rd8(zMusicNoiseClock));
    wr8(zVoiceBit, 1);
    do {
        u8 dsp_register;

        (void)increase(zTrackWait + track);
        wr8(zTrack, track);
        WriteInstrument(track);
        dsp_register = (u8)(track << 4 | track >> 4) >> 1;
        WriteDsp(dsp_register + DSP_VOLUME_LEFT, 0);
        WriteDsp(dsp_register + DSP_VOLUME_RIGHT, 0);
        wr8(zTemp + 1, dsp_register + DSP_PITCH);
        WriteVoicePitch(track);
        track += 2;
    } while ((u8)(shift_up(zVoiceBit) << 1) != 0);
    wr8(zEffectEcho, 0);
    wr8(zEffectNoise, 0);
    wr8(zEffectPitchMod, 0);
    copy8(zKeyOn, zMusicStarted);
    wr8(zKeyOff, 0);
}

/* A song from its beginning: the tracks its header names, all else cleared. */
static void begin_song(void)
{
    u8 track, at;
    u16 no_track;

    wr8(zMusicVoices, 0);
    wr16(zMusicEcho, 0);
    wr16(zMusicNoise, 0);
    wr16(zMusicPitchMod, 0);
    wr8(zKeyOn, 0);
    wr8(zKeyOff, 0);
    wr8(zMusicStarted, 0);
    wr8(zMusicHold, 0);
    wr8(zMusicSlur, 0);
    wr8(zMusicRoll, 0);
    wr8(zFullVolume, 0);
    wr8(zTempo + 1, START_TEMPO);
    wr8(zMusicClock, 0xFF);
    wr8(zSongVolume, 0xFF);
    wr8(zSongMark, 0);

    at = rd8(zSongPart);
    for (track = 16; track != 0; track--, at--)
        copy8(zTrackPos - 1 + track, SongTracks - 1 + at);
    copy8(zSongOffset, SongHeader);
    copy8(zSongOffset + 1, SongHeader + 1);
    wr16(zSongOffset, (u16)(SongData - rd16(zSongOffset)));

    track = FIRST_EFFECT_TRACK - 2;
    wr8(zVoiceBit, 0x80);
    no_track = rd16(SongHeader + 2);
    wr16(zTemp, no_track);
    do {
        u16 start = rd16(zTrackPos + track);

        if (start != rd16(zTemp)) {
            set_bits(zMusicVoices, rd8(zVoiceBit));
            start += rd16(zSongOffset);
            wr16(zTrackPos + track, start);
            ResetTrack(track);
        }
        track -= 2;
    } while (shift_down(zVoiceBit) >> 1 != 0);
}

/*
 * @routine SPC:0A29 StartSong
 * WHAT IT DOES: Silences everything, takes the song the S-CPU sends, and starts it, or
 * goes on with the song kept aside when that is the one asked for.
 * HOW: Keys every voice off, waits in ReceiveTransfer for the samples and the
 * sequences, and drops effects, pause, fast forward and fade. A kept song comes back
 * through RestoreSong: its noise frequency, instruments and pitches are written again,
 * its volumes start at 0, every wait is one tick longer, since the song was kept inside
 * a tick, and the voices that sounded are keyed on again. If it had no voice left, and
 * for any other song, everything starts fresh: eight track addresses from the header's
 * chosen set, each moved by where the data lies less where it was written for; an
 * address equal to the header's end stands for no track. The echo, noise and pitch
 * modulation switches follow, the stack is emptied, and MainLoop starts again.
 * WAITS: for the S-CPU's upload.
 * Entry: zSongPart, zParam1 the song, zParam2 its volume. Exit: to MainLoop.
 */
void StartSong(void)
{
    u8 song;

    WriteDsp(DSP_KEY_OFF, ALL);
    (void)rd8(zEchoFeedback + 1);
    copy8(zSong, zParam1);
    copy8(zMusicVolume + 1, zParam2);
    wr8(zMusicVolumeFadeTime, 0);
    ReceiveTransfer();

    wr16(zEffectVoices, 0);
    clear_bits(zModeFlags, MODE_FAST);
    clear_bits(zSoundFlags, SOUND_FADING_OUT);
    wr16(zPausedMusic, 0);
    wr8(zJumpArmed, 0);

    song = rd8(zSong);
    if (rd8(zSavedSong) == song) {
        RestoreSong();
        if (rd8(zMusicVoices) != 0)
            resume_song();
        else
            begin_song();
    } else {
        begin_song();
    }
    copy8(zEchoOn, zMusicEcho);
    copy8(zNoiseOn, zMusicNoise);
    copy8(zPitchModOn, zMusicPitchMod);
    wr16(zVolumeChanged, 0);
    (void)rd8(COUNTER0);
}

/*
 * @routine SPC:0B12 ResetTrack
 * WHAT IT DOES: Makes a track ready for a new sequence: no loops, slides, vibrato,
 * tremolo or pan loop, no detune or transposition.
 * HOW: The loop slot before its first, zeros, and a wait of one tick, so the next tick
 * reads the sequence.
 * WAITS: no.
 * Entry: X the track. Exit: X and Y kept.
 */
void ResetTrack(u8 track)
{
    wr8(zLoopDepth + track, (u8)(track << 1));
    wr8(vSlideInterval + track, 0);
    wr16(vSlideStep + track, 0);
    wr8(vSlideStepLow + track, 0);
    wr8(vVibratoDepth + track, 0);
    wr8(vTremoloDepth + track, 0);
    wr8(vPanLoopDepth + track, 0);
    wr16(vPanLoopLevel + track, 0);
    wr8(vDetune + track, 0);
    wr8(vTranspose + track, 0);
    wr8(zTrackWait + track, 1);
}

/* Copies the 1 KB of per-track words, page by page: the source pointer is at
   from, the other at to. */
static void copy_tracks(u16 to, u16 from)
{
    do {
        u8 at = 0;

        do {
            u8 value = rd8((u16)(rd16(from) + at));

            wr8((u16)(rd16(to) + at), value);
        } while (++at != 0);
        (void)increase(zPointer + 1);
        (void)increase(zPointer2 + 1);
    } while (rd8(zPointer + 1) != TRACK_PAGES_END);
}

/*
 * @routine SPC:1054 SaveSong
 * WHAT IT DOES: Keeps the song now playing aside, so the one that is about to start (a
 * battle's) can give way to it again.
 * HOW: Copies the driver's per-track words, the first 128 bytes of the zero page and
 * the first 160 of page one to the top of memory. Song $2F is not kept, so that a song
 * kept before it stays.
 * WAITS: no.
 * Entry: zSong the song. Exit: nothing kept.
 */
void SaveSong(void)
{
    u8 at;

    if (rd8(zSong) == SONG_NOT_KEPT)
        return;
    copy8(zSavedSong, zSong);
    wr8(zPointer, 0);
    wr8(zPointer + 1, vOctave >> 8);
    wr8(zPointer2, 0);
    wr8(zPointer2 + 1, SavedTracks >> 8);
    copy_tracks(zPointer2, zPointer);

    (void)decrease16(zPointer2);
    for (at = ZERO_PAGE_KEPT; at != 0; at--) {
        u8 value = rd8((u16)(zSongOffset - 1 + at));

        wr8((u16)(rd16(zPointer2) + at), value);
    }
    (void)increase(zPointer2 + 1);
    for (at = PAGE_ONE_KEPT; at != 0; at--) {
        u8 value = rd8(vEchoFilterStep - 1 + at);

        wr8((u16)(rd16(zPointer2) + at), value);
    }
}

/*
 * @routine SPC:1095 RestoreSong
 * WHAT IT DOES: Brings back the song SaveSong kept, and fades it in.
 * HOW: Copies everything back, then runs command $81 itself: the music's volume from
 * $20 to full in 16 steps, by a jump to SetVolumes. No song is kept from here on.
 * WAITS: no.
 * Entry: nothing. Exit: nothing kept.
 */
void RestoreSong(void)
{
    u8 at;

    wr8(zSavedSong, NO_SONG);
    wr8(zPointer, 0);
    wr8(zPointer + 1, vOctave >> 8);
    wr8(zPointer2, 0);
    wr8(zPointer2 + 1, SavedTracks >> 8);
    copy_tracks(zPointer, zPointer2);

    (void)decrease16(zPointer2);
    for (at = ZERO_PAGE_KEPT; at != 0; at--) {
        u8 value = rd8((u16)(rd16(zPointer2) + at));

        wr8((u16)(zSongOffset - 1 + at), value);
    }
    (void)increase(zPointer2 + 1);
    for (at = PAGE_ONE_KEPT; at != 0; at--) {
        u8 value = rd8((u16)(rd16(zPointer2) + at));

        wr8(vEchoFilterStep - 1 + at, value);
    }

    wr8(zCommand, RESTORE_COMMAND);
    wr8(zParam1, RESTORE_FADE);
    wr8(zParam2, ALL);
    wr8(zMusicVolume + 1, RESTORE_FROM);
    SetVolumes();
}
