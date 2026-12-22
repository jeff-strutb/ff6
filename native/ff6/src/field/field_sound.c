/* The field's two orders to the sound program: an effect, and the map's song. */
#include "field/field_frame.h"
#include "field/field_map.h"
#include "sound/sound.h"

/*
 * @routine C0:02D3 FieldPlayEffect
 * WHAT IT DOES: Plays a sound effect in the middle between the speakers.
 */
void FieldPlayEffect(u8 effect)
{
    SoundRequest(SOUND_EFFECT, effect, SOUND_MIDDLE, 0);
}

/*
 * @routine C0:034E FieldPlayMapSong
 * WHAT IT DOES: Starts the song of the map just entered.
 * HOW: The map's own song, which is remembered as the one that plays; a map without one leaves the music alone. While
 * an event holds the song, the remembered one is asked for whatever the map says.
 */
void FieldPlayMapSong(void)
{
    if (!event_flag(FLAG_SONG_HELD)) {
        if (map_properties.song == 0) {
            return;
        }
        game.song = map_properties.song;
    }
    SoundRequest(SOUND_SONG, game.song, SOUND_FULL, 0);
}
