/* Event commands for music and sounds, and the ones that wait for them. */
#include "ff6.h"

/* What the sound program is asked for: $1300 the command, $1301 and $1302 its operands. */
enum {
    SOUND_SONG = 0x10,
    SOUND_SONG_ELSEWHERE = 0x14,    /* the song from its other beginning */
    SOUND_EFFECT = 0x18,
    SOUND_SONG_VOLUME = 0x81,       /* over a time, to a volume */
    SOUND_EFFECT_PAN = 0x83,        /* over a time, to a side */
    SOUND_SONG_NEXT_PART = 0x89
};

enum { LOUDEST = 0xFF, PAN_MIDDLE = 0x80 };

/* On to the command after this one; acc gives only its high byte. */
static u16 next_command(u16 acc, u8 length)
{
    return EventNextCommand(W(HI(acc), length));
}

/* The song that $EB names is noted for the sound program and as the map's song. */
static void choose_song(void)
{
    u8 song = rd8(event_parameters) & 0x7F;

    wr8(sound_operand_1, song);
    wr8(song_now, song);
}

/* Starts the chosen song; the top bit of $EB picks its other beginning. */
static void start_song(u8 volume)
{
    wr8(sound_operand_2, volume);
    wr8(sound_command, (rd8(event_parameters) & 0x80) ? SOUND_SONG_ELSEWHERE : SOUND_SONG);
    SoundDoorRequest();
}

/* Has the song's volume go to the loudest within a time. */
static void fade_song_up(u32 time)
{
    wr8(sound_command, SOUND_SONG_VOLUME);
    wr8(sound_operand_1, rd8(time));
    wr8(sound_operand_2, LOUDEST);
    SoundDoorRequest();
}

static void wait_for_blank(void)
{
    while (!(rd8(RDNMI) & 0x80)) {
    }
}

/*
 * @routine C0:B780 EventPlaySong
 * WHAT IT DOES: Event command $F0: plays a song at full volume.
 * HOW: The low seven bits are the song, the top bit its other beginning. The song is noted
 * at $1F80 too, so that it can be taken up again.
 * WAITS: for the vertical blank flag.
 * Entry: acc, whose high byte goes on; the song in $EB. Exit: what the event loop hands back.
 */
u16 EventPlaySong(u16 acc)
{
    choose_song();
    start_song(LOUDEST);
    wait_for_blank();
    return next_command(acc, 2);
}

/*
 * @routine C0:B7AA EventPlaySongAtVolume
 * WHAT IT DOES: Event command $EF: plays a song at a given volume.
 * HOW: As the command for full volume, with the volume from the script.
 * WAITS: for the vertical blank flag.
 * Entry: acc, whose high byte goes on; the song in $EB, the volume in $EC.
 * Exit: what the event loop hands back.
 */
u16 EventPlaySongAtVolume(u16 acc)
{
    choose_song();
    start_song(rd8(event_parameters + 1));
    wait_for_blank();
    return next_command(acc, 3);
}

/*
 * @routine C0:B7D4 EventFadeInSong
 * WHAT IT DOES: Event command $F1: starts a song softly and brings it up to full volume.
 * HOW: Two requests: the song at volume $20, then the volume to $FF in the given time.
 * WAITS: for the vertical blank flag.
 * Entry: acc, whose high byte goes on; the song in $EB, the time in $EC.
 * Exit: what the event loop hands back.
 */
u16 EventFadeInSong(u16 acc)
{
    choose_song();
    start_song(0x20);
    fade_song_up(event_parameters + 1);
    wait_for_blank();
    return next_command(acc, 3);
}

/*
 * @routine C0:B811 EventFadeOutSong
 * WHAT IT DOES: Event command $F2: lets the song die away.
 * HOW: The song's volume to 0 in the given time.
 * WAITS: no.
 * Entry: acc, whose high byte goes on; the time in $EB. Exit: what the event loop hands back.
 */
u16 EventFadeOutSong(u16 acc)
{
    wr8(sound_command, SOUND_SONG_VOLUME);
    wr8(sound_operand_1, rd8(event_parameters));
    wr8(sound_operand_2, 0);
    SoundDoorRequest();
    return next_command(acc, 2);
}

/*
 * @routine C0:B827 EventFadeInLastSong
 * WHAT IT DOES: Event command $F3: takes up the song before this one and brings it up to
 * full volume.
 * HOW: The sound program keeps that song's number at $1309. It is started at volume 0, and
 * the volume then goes to $FF in the given time.
 * WAITS: no.
 * Entry: acc, whose high byte goes on; the time in $EB. Exit: what the event loop hands back.
 */
u16 EventFadeInLastSong(u16 acc)
{
    u8 song;

    wr8(sound_command, SOUND_SONG);
    song = rd8(sound_song_before);
    wr8(sound_operand_1, song);
    wr8(song_now, song);
    wr8(sound_operand_2, 0);
    SoundDoorRequest();
    fade_song_up(event_parameters);
    return next_command(acc, 2);
}

/*
 * @routine C0:B854 EventPlaySound
 * WHAT IT DOES: Event command $F4: plays a sound in the middle.
 * HOW: By the routine the field code has for its own sounds.
 * WAITS: no.
 * Entry: acc, whose high byte goes on; the sound in $EB. Exit: what the event loop hands back.
 */
u16 EventPlaySound(u16 acc)
{
    FieldPlayEffect(rd8(event_parameters));
    return next_command(acc, 2);
}

/*
 * @routine C0:B85E EventPlaySoundMoving
 * WHAT IT DOES: Event command $F5: plays a sound that moves from the middle to one side.
 * HOW: Two requests: the sound in the middle, then the move to a side in the given time.
 * WAITS: no.
 * Entry: acc, whose high byte goes on; the sound in $EB, the time in $EC, the side in $ED.
 * Exit: what the event loop hands back.
 */
u16 EventPlaySoundMoving(u16 acc)
{
    wr8(sound_command, SOUND_EFFECT);
    wr8(sound_operand_1, rd8(event_parameters));
    wr8(sound_operand_2, PAN_MIDDLE);
    SoundDoorRequest();
    wr8(sound_command, SOUND_EFFECT_PAN);
    wr8(sound_operand_1, rd8(event_parameters + 1));
    wr8(sound_operand_2, rd8(event_parameters + 2));
    SoundDoorRequest();
    return next_command(acc, 4);
}

/*
 * @routine C0:B889 EventSoundRequest
 * WHAT IT DOES: Event command $F6: hands the sound program any request a script likes.
 * HOW: The three operands are the request as it is.
 * WAITS: no.
 * Entry: acc, whose high byte goes on; the request at $EB. Exit: what the event loop hands back.
 */
u16 EventSoundRequest(u16 acc)
{
    wr8(sound_command, rd8(event_parameters));
    wr8(sound_operand_1, rd8(event_parameters + 1));
    wr8(sound_operand_2, rd8(event_parameters + 2));
    SoundDoorRequest();
    return next_command(acc, 4);
}

/*
 * @routine C0:B8A1 EventSongNextPart
 * WHAT IT DOES: Event command $F7: lets a song that is going round in a part go on to the next.
 * HOW: Request $89 to the sound program.
 * WAITS: no.
 * Entry: acc, whose high byte goes on. Exit: what the event loop hands back.
 */
u16 EventSongNextPart(u16 acc)
{
    wr8(sound_command, SOUND_SONG_NEXT_PART);
    SoundDoorRequest();
    return next_command(acc, 1);
}

/* The script stays on this command, which is tried again next frame. */
static u16 try_again(u16 acc, u8 heard)
{
    return W(HI(acc), heard);
}

/*
 * @routine C0:B8AF EventWaitForSoundEnd
 * WHAT IT DOES: Event command $F8: the script waits until no sound is playing.
 * HOW: The sound program shows 0 in its third port then. Until that is so the command is
 * left as the next one and the event's turn ends.
 * WAITS: no; asks once a frame.
 * Entry: acc goes on. Exit: what the event loop hands back, or acc with the port's
 * byte.
 */
u16 EventWaitForSoundEnd(u16 acc)
{
    u8 playing = rd8(APUIO2);

    if (playing != 0) {
        return try_again(acc, playing);
    }
    return next_command(acc, 1);
}

/*
 * @routine C0:B8BA EventWaitForSongPlace
 * WHAT IT DOES: Event command $F9: the script waits until the song reaches a given place.
 * HOW: Songs show marks in the sound program's second port; the command is tried again
 * each frame until the mark is the one asked for.
 * WAITS: no; asks once a frame.
 * Entry: acc goes on; the mark in $EB. Exit: what the event loop hands back, or acc
 * with the mark asked for.
 */
u16 EventWaitForSongPlace(u16 acc)
{
    u8 mark = rd8(event_parameters);

    if (mark != rd8(APUIO1)) {
        return try_again(acc, mark);
    }
    return next_command(acc, 2);
}

/*
 * @routine C0:B8C7 EventWaitForSongEnd
 * WHAT IT DOES: Event command $FA: the script waits until the song is over.
 * HOW: The sound program shows 0 in its fourth port then.
 * WAITS: no; asks once a frame.
 * Entry: acc goes on. Exit: what the event loop hands back, or acc with the port's
 * byte.
 */
u16 EventWaitForSongEnd(u16 acc)
{
    u8 playing = rd8(APUIO3);

    if (playing != 0) {
        return try_again(acc, playing);
    }
    return next_command(acc, 1);
}
