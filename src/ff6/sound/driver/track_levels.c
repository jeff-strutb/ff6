/*
 * track_levels.c: the sequence commands for a track's volume and pan.
 */
#include "driver.h"

enum { VOLUME_BITS = 0x7F };

/* The step from the level now to the target, or the fade dropped when that is
   where it stands. */
static void start_fade(u16 time, u16 level, u16 step, u8 target)
{
    u8 now = rd8((u16)(level + 1));
    u16 each;

    if (target == now) {
        wr8(time, 0);
        return;
    }
    each = FadeStep((u8)(target - now), target > now);
    (void)rd8(zTrack);
    wr16(step, each);
}

/*
 * @routine SPC:11D3 SetTrackVolume
 * WHAT IT DOES: Sequence command $C4: sets a track's volume.
 * HOW: Seven bits; a fade under way ends and the voice is marked.
 * WAITS: no.
 * Entry: X the track, A the volume. Exit: X kept.
 */
void SetTrackVolume(u8 track, u8 param)
{
    wr8(vVolume + 1 + track, param & VOLUME_BITS);
    wr8(vVolume + track, 0);
    set_bits(zVolumeChanged, rd8(zVoiceBit));
    wr8(vVolumeFadeTime + track, 0);
}

/*
 * @routine SPC:11E4 FadeTrackVolume
 * WHAT IT DOES: Sequence command $C5: fades a track's volume to a new one.
 * HOW: The step comes from FadeStep. 0 ticks sets the volume; a fade to where it is
 * already is dropped.
 * WAITS: no.
 * Entry: X the track, also in zTrack; A the ticks. Exit: X kept.
 */
void FadeTrackVolume(u8 track, u8 param)
{
    u8 target = read_fade(track, vVolumeFadeTime + track, param) & VOLUME_BITS;

    if (rd8(zParam1) == 0)
        SetTrackVolume(track, target);
    else
        start_fade(vVolumeFadeTime + track, vVolume + track, vVolumeStep + track, target);
}

/*
 * @routine SPC:1236 SetTrackPan
 * WHAT IT DOES: Sequence command $C6: sets where a track stands between left and right.
 * HOW: The byte doubled, so $40 is the middle; a fade under way ends and the voice is
 * marked.
 * WAITS: no.
 * Entry: X the track, A the pan, 0 left to $7F right. Exit: X kept.
 */
void SetTrackPan(u8 track, u8 param)
{
    wr8(vPan + 1 + track, (u8)(param << 1));
    wr8(vPan + track, 0);
    set_bits(zVolumeChanged, rd8(zVoiceBit));
    wr8(vPanFadeTime + track, 0);
}

/*
 * @routine SPC:1246 FadeTrackPan
 * WHAT IT DOES: Sequence command $C7: moves a track to another place between left and
 * right.
 * HOW: As FadeTrackVolume.
 * WAITS: no.
 * Entry: X the track, also in zTrack; A the ticks. Exit: X kept.
 */
void FadeTrackPan(u8 track, u8 param)
{
    u8 target = read_fade(track, vPanFadeTime + track, param);

    if (rd8(zParam1) == 0)
        SetTrackPan(track, target);
    else
        start_fade(vPanFadeTime + track, vPan + track, vPanStep + track, (u8)(target << 1));
}
