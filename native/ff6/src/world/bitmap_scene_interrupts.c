/* What the ride through the trench does in each frame. Its picture is a map of single dots. */
#include "menu/menu.h"
#include "world/world_flight.h"
#include "world/world_rides.h"

/*
 * @routine EE:A94D WorldPictureVblank
 * @routine EE:AA35 WorldPictureLines
 * WHAT IT DOES: The frame work of the ride through the trench: the play time goes on, and the picture has its
 * brightness. It is seen between lines 16 and 207; those above and below are dark.
 */
void WorldPictureVblank(void)
{
    enum { TOP = 16, BOTTOM = 208 };
    s32 *dark = picture_lines(NSHVC_LINE_BLANK);

    MenuDoorPlayTime();
    for (int line = 0; line < SCREEN_LINES; line++) {
        dark[line] = line < TOP || line >= BOTTOM;
    }
    picture.off = false;
    picture.brightness = world_brightness;
}
