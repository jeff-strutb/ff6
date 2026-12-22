/* What the ride through the trench does in each frame. Its picture is a map of single dots. */
#include "menu/menu.h"
#include "world/world_flight.h"
#include "world/world_rides.h"

/*
 * @routine EE:A94D WorldPictureVblank
 * @routine EE:AA35 WorldPictureLines
 * WHAT IT DOES: The frame work of the ride through the trench: the play time goes on, and the picture has its
 * brightness. The original showed it between lines 16 and 207; here those fill the picture.
 */
void WorldPictureVblank(void)
{
    MenuDoorPlayTime();
    picture.off = false;
    picture.brightness = world_brightness;
}
