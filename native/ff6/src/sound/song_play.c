/* song_play.c: which song plays, which played before it, and starting another. */
#include "data/sound_tables.h"
#include "sound/message.h"

static u8 playing_song = SOUND_NO_SONG;
static u8 song_before;

u8 SoundSongBefore(void)
{
    return song_before;
}

void SoundForgetPlayingSong(void)
{
    playing_song = SOUND_NO_SONG;
}

void SoundForgetSongs(void)
{
    playing_song = SOUND_NO_SONG;
    song_before = 0;
}

void SoundSongStopped(void)
{
    if (playing_song != SOUND_NO_SONG) {
        song_before = playing_song;
    }
    playing_song = SOUND_NO_SONG;
}

/*
 * @routine C5:061F SoundKeepSongAside
 * WHAT IT DOES: Whether the song now playing is kept aside while a new one plays. A few songs always do that to the one
 * before them.
 */
static bool SoundKeepSongAside(u8 song)
{
    for (const u8 *interrupting = songs_that_interrupt; *interrupting != SOUND_NO_SONG; interrupting++) {
        if (*interrupting == song) {
            return true;
        }
    }
    return false;
}

/*
 * @routine C5:0180 SoundPlaySong
 * @routine C5:03EA SoundSendSong
 * WHAT IT DOES: Starts a song, unless it is playing already or there is none of that number. The one that played
 * becomes the song before.
 */
void SoundPlaySong(u8 song, u8 volume, bool second_part, bool keep_before)
{
    if (song == playing_song || song >= sound_song_count) {
        return;
    }
    SoundSend((SoundMessage){ .kind = MESSAGE_SONG, .sound = song, .value = volume, .second_part = second_part,
                              .keep_before = keep_before || SoundKeepSongAside(song) });
    SoundSongStopped();
    playing_song = song;
}
