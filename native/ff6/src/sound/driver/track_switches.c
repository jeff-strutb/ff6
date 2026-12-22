/*
 * track_switches.c: the commands that switch something on for a track's voice
 * and do more than that.
 */
#include "sound/driver/driver.h"

/*
 * @routine SPC:14CB SetNoiseFrequency
 * WHAT IT DOES: Sets how high the noise is, 0 to 31: one rate for the song and one for the effects.
 */
void SetNoiseFrequency(const Track *track, u8 rate)
{
    if (track->of_effects) {
        effect_noise_rate = rate;
    } else {
        song.noise_rate = rate;
    }
}

/*
 * @routine SPC:15B4 SlurOn
 * WHAT IT DOES: Starts a slur: the notes run into each other and only the first is struck.
 */
void SlurOn(Track *track)
{
    track->slur = true;
    track->slurred = false;
    track->roll = false;
}

/*
 * @routine SPC:15DE RollOn
 * WHAT IT DOES: Starts a roll: every note is struck while the one before still sounds.
 */
void RollOn(Track *track)
{
    track->roll = true;
    track->slur = false;
}
