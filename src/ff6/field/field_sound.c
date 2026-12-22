/* The field's two orders to the sound program: an effect, and the map's song. */
#include "ff6.h"

/* What $1300 to $1302 hold when the sound program is called: the order, then two values. */
enum { ORDER_SONG = 0x10, ORDER_EFFECT = 0x18, FULL_VOLUME = 0xFF, PAN_MIDDLE = 0x80 };

/*
 * @routine C0:02D3 FieldPlayEffect
 * WHAT IT DOES: Plays a sound effect in the middle of the stereo picture.
 * HOW: Leaves the order, the effect and the balance at $1300 and calls the sound program.
 * WAITS: as the sound program does.
 * Entry: the effect's number. Exit: nothing.
 */
void FieldPlayEffect(u8 effect)
{
    wr8(sound_operand_1, effect);
    wr8(sound_command, ORDER_EFFECT);
    wr8(sound_operand_2, PAN_MIDDLE);
    SoundDoorRequest();
}

/*
 * @routine C0:034E FieldPlayMapSong
 * WHAT IT DOES: Starts the song of the map just entered.
 * HOW: The map's own song, which is also remembered as the one that plays; a map without one
 * (0) leaves the music alone. While the event flag that holds the music is set, the remembered
 * song is played whatever the map says.
 * WAITS: as the sound program does.
 * Entry: nothing. Exit: nothing.
 */
void FieldPlayMapSong(void)
{
    enum { SONG_HELD = 0x10 };
    u8 song;

    if (rd8(event_flags + 57) & SONG_HELD) {
        song = rd8(song_now);
    } else {
        song = rd8(map_song);
        if (song == 0) {
            return;
        }
        wr8(song_now, song);
    }
    wr8(sound_operand_1, song);
    wr8(sound_command, ORDER_SONG);
    wr8(sound_operand_2, FULL_VOLUME);
    SoundDoorRequest();
}
