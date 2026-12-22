/*
 * song_fades.c: what a song sets for itself as a whole and fades in music
 * ticks: its tempo and the echo.
 */
#include "sound/driver/driver.h"

/*
 * @routine SPC:0395 StepSongFades
 * @routine SPC:11AF SetTempo
 * @routine SPC:11B8 FadeTempo
 * @routine SPC:1205 SetEchoVolume
 * @routine SPC:1212 FadeEchoVolume
 * @routine SPC:1279 FadeEchoFeedback
 * @routine SPC:11D0 SetSongVolume
 * WHAT IT DOES: One music tick of the song's fades: tempo, echo volume, echo feedback, echo filter.
 */
void StepSongFades(void)
{
    fade_tick(&song.tempo);
    fade_tick(&song.echo_volume);
    fade_tick(&song.echo_feedback);
    for (unsigned tap = 0; tap < ECHO_TAPS; tap++) {
        fade_tick(&song.echo_filter[tap]);
    }
}

/*
 * @routine SPC:129B FadeEchoFilter
 * WHAT IT DOES: Chooses one of the four echo filters, over some ticks from the one before, or at once for 0.
 */
void FadeEchoFilter(u8 ticks, u8 filter)
{
    for (unsigned tap = 0; tap < ECHO_TAPS; tap++) {
        fade_start(&song.echo_filter[tap], sound_echo_filters[filter][tap], ticks);
    }
}
