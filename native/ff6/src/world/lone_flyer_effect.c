/* World map effect: a figure of its own flies in the airship's place, without a shadow. */
#include <string.h>

#include "world/world_flight.h"
#include "world/world_ground.h"

enum { PICTURES = 4 };

static struct { u8 picture, frames_left; } flyer;

/*
 * @routine EE:5354 WorldLoneFlyerStart
 * WHAT IT DOES: Starts the effect in which another flying figure stands where the airship would be, and shows its first
 * frame.
 */
void WorldLoneFlyerStart(void)
{
    enum { COLOUR_SET = 4 };

    world_picture_routine = WORLD_PICTURE_LONE_FLYER;
    world_shadow_hide();
    memcpy(&picture.colours[WORLD_FLIER_COLOURS], object_colour_sets[COLOUR_SET], sizeof *object_colour_sets);
    flyer.picture = 0;
    flyer.frames_left = 1;
    WorldLoneFlyerStep();
}

/*
 * @routine EE:5394 WorldLoneFlyerStep
 * @routine EE:5396 WorldLoneFlyerFrame
 * WHAT IT DOES: One frame of the lone flying figure: its picture, which changes every third frame, and its place on the
 * screen, which goes by the height as the airship's does.
 */
void WorldLoneFlyerStep(void)
{
    enum { FRAMES = 3, MIDDLE = 0x80 };

    flyer.frames_left--;
    if (flyer.frames_left == 0) {
        flyer.picture = (u8)((flyer.picture + 1) % PICTURES);
        flyer.frames_left = FRAMES;
    }
    world_pictures[0] = (WorldPicture){
        .shape = lone_flyer_pictures[flyer.picture], .x = MIDDLE, .y = world_row_by_height()
    };
}
