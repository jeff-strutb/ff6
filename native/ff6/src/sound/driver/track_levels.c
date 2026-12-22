/*
 * track_levels.c: the commands for a track's volume and where it stands
 * between left and right.
 */
#include "sound/driver/driver.h"

/*
 * @routine SPC:11E4 FadeTrackVolume
 * @routine SPC:11D3 SetTrackVolume
 * WHAT IT DOES: Brings a track's volume to a new one, 0 to 127, over some ticks, or at once for 0.
 */
void FadeTrackVolume(Track *track, u8 ticks, u8 value)
{
    fade_start(&track->volume, value, ticks);
    if (ticks == 0) {
        voices[track->voice].volume_changed = true;
    }
}

/*
 * @routine SPC:1246 FadeTrackPan
 * @routine SPC:1236 SetTrackPan
 * WHAT IT DOES: Moves a track to another place between left, 0, and right, 254, over some ticks, or at once for 0.
 */
void FadeTrackPan(Track *track, u8 ticks, u8 value)
{
    fade_start(&track->pan, value, ticks);
    if (ticks == 0) {
        voices[track->voice].volume_changed = true;
    }
}
