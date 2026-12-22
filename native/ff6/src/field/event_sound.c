/* event_sound.c: event commands for music and sounds, and the ones that wait for them. */
#include "data/field_events_tables.h"
#include "field/field_events.h"
#include "field/field_frame.h"
#include "sound/sound.h"

/* Requests beside those that sound.h names. */
enum {
    SONG_VOLUME = 0x81,                 /* operands: over a time, to a volume */
    EFFECT_SIDE = 0x83,                 /* over a time, to a side */
    SONG_NEXT_PART = 0x89
};

/* Starts the song that a command names, which is also noted as the map's. The top bit is for one that goes on from
   where it was kept, the song now playing being kept in its turn. */
static void start_song(u8 named, u8 volume)
{
    enum { FROM_MARK = 0x80, SONG = 0x7F };

    game.song = named & SONG;
    SoundRequest((named & FROM_MARK) ? SOUND_SONG_FROM_MARK : SOUND_SONG, game.song, volume, 0);
}

/*
 * @routine C0:B780 EventPlaySong
 * WHAT IT DOES: Event command 0xF0: plays a song at full volume.
 */
EventTurn EventPlaySong(const u8 *operand)
{
    start_song(operand[0], SOUND_FULL);
    return EventNextCommand(2);
}

/*
 * @routine C0:B7AA EventPlaySongAtVolume
 * WHAT IT DOES: Event command 0xEF: plays a song at a given volume.
 */
EventTurn EventPlaySongAtVolume(const u8 *operand)
{
    start_song(operand[0], operand[1]);
    return EventNextCommand(3);
}

/*
 * @routine C0:B7D4 EventFadeInSong
 * WHAT IT DOES: Event command 0xF1: starts a song softly and brings it up to full volume in a given time.
 */
EventTurn EventFadeInSong(const u8 *operand)
{
    enum { SOFT = 0x20 };

    start_song(operand[0], SOFT);
    SoundRequest(SONG_VOLUME, operand[1], SOUND_FULL, 0);
    return EventNextCommand(3);
}

/*
 * @routine C0:B811 EventFadeOutSong
 * WHAT IT DOES: Event command 0xF2: lets the song die away in a given time.
 */
EventTurn EventFadeOutSong(const u8 *operand)
{
    SoundRequest(SONG_VOLUME, operand[0], 0, 0);
    return EventNextCommand(2);
}

/*
 * @routine C0:B827 EventFadeInLastSong
 * WHAT IT DOES: Event command 0xF3: takes up the song before this one and brings it up from silence to full volume in a
 * given time.
 */
EventTurn EventFadeInLastSong(const u8 *operand)
{
    game.song = SoundSongBefore();
    SoundRequest(SOUND_SONG, game.song, 0, 0);
    SoundRequest(SONG_VOLUME, operand[0], SOUND_FULL, 0);
    return EventNextCommand(2);
}

/*
 * @routine C0:B854 EventPlaySound
 * WHAT IT DOES: Event command 0xF4: plays a sound in the middle.
 */
EventTurn EventPlaySound(const u8 *operand)
{
    FieldPlayEffect(operand[0]);
    return EventNextCommand(2);
}

/*
 * @routine C0:B85E EventPlaySoundMoving
 * WHAT IT DOES: Event command 0xF5: plays a sound that moves from the middle to one side in a given time.
 */
EventTurn EventPlaySoundMoving(const u8 *operand)
{
    SoundRequest(SOUND_EFFECT, operand[0], SOUND_MIDDLE, 0);
    SoundRequest(EFFECT_SIDE, operand[1], operand[2], 0);
    return EventNextCommand(4);
}

/*
 * @routine C0:B889 EventSoundRequest
 * WHAT IT DOES: Event command 0xF6: hands the sound program any request a script likes.
 */
EventTurn EventSoundRequest(const u8 *operand)
{
    SoundRequest(operand[0], operand[1], operand[2], 0);
    return EventNextCommand(4);
}

/*
 * @routine C0:B8A1 EventSongNextPart
 * WHAT IT DOES: Event command 0xF7: lets a song that is going round in a part go on to the next.
 */
EventTurn EventSongNextPart(const u8 *operand)
{
    (void)operand;
    SoundRequest(SONG_NEXT_PART, 0, 0, 0);
    return EventNextCommand(1);
}

/*
 * @routine C0:B8AF EventWaitForSoundEnd
 * WHAT IT DOES: Event command 0xF8: the script waits until the song has gone on to the part that command 0xF7 asked
 * for.
 */
EventTurn EventWaitForSoundEnd(const u8 *operand)
{
    (void)operand;
    return SoundJumpArmed() == 0 ? EventNextCommand(1) : EVENT_TURN_OVER;
}

/*
 * @routine C0:B8BA EventWaitForSongPlace
 * WHAT IT DOES: Event command 0xF9: the script waits until the song reaches a given mark.
 */
EventTurn EventWaitForSongPlace(const u8 *operand)
{
    return SoundSongMark() == operand[0] ? EventNextCommand(2) : EVENT_TURN_OVER;
}

/*
 * @routine C0:B8C7 EventWaitForSongEnd
 * WHAT IT DOES: Event command 0xFA: the script waits until the song is over.
 */
EventTurn EventWaitForSongEnd(const u8 *operand)
{
    (void)operand;
    return SoundSongVoices() == 0 ? EventNextCommand(1) : EVENT_TURN_OVER;
}
