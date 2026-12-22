/* The routines that move the world map's pictures: which one is run, and the one that takes all away. */
#include "world/world_flight.h"
#include "world/world_ground.h"

WorldPictureRoutine world_picture_routine;

static void (*const routines[WORLD_PICTURE_ROUTINES])(void) = {
    [WORLD_PICTURE_KEPT] = NULL,
    [WORLD_PICTURE_AIRSHIP] = WorldPictureAirship,
    [WORLD_PICTURE_CHOCOBO] = WorldPictureChocobo,
    [WORLD_PICTURE_ON_FOOT] = WorldPictureOnFoot,
    [WORLD_PICTURE_ARROWS] = WorldPictureArrows,
    [WORLD_PICTURE_ON_FOOT_TWO_STEP] = WorldPictureOnFootTwoStep,
    [WORLD_PICTURE_AIRSHIP_RISE] = WorldPictureAirshipRise,
    [WORLD_PICTURE_AIRSHIP_DROP_IN] = WorldPictureAirshipDropIn,
    [WORLD_PICTURE_AIRSHIP_LIFT_OUT] = WorldPictureAirshipLiftOut,
    [WORLD_PICTURE_AIRSHIP_LAND] = WorldPictureAirshipLand,
    [WORLD_PICTURE_LEAP] = WorldPictureLeap,
    [WORLD_PICTURE_NONE] = WorldPictureNone,
    [WORLD_PICTURE_FLIER_START] = WorldPictureFlierStart,
    [WORLD_PICTURE_FLIER] = WorldPictureFlier,
    [WORLD_PICTURE_SPRAY_START] = WorldPictureSprayStart,
    [WORLD_PICTURE_SPRAY] = WorldPictureSpray,
    [WORLD_PICTURE_BREAKUP_START] = WorldBreakupStart,
    [WORLD_PICTURE_BREAKUP] = WorldBreakupStep,
    [WORLD_PICTURE_LONE_FLYER_START] = WorldLoneFlyerStart,
    [WORLD_PICTURE_LONE_FLYER] = WorldLoneFlyerStep,
    [WORLD_PICTURE_FLY_AWAY] = WorldPictureFlyAway,
    [WORLD_PICTURE_BEAM_PUFFS_START] = WorldBeamPuffsStart,
    [WORLD_PICTURE_BEAM_PUFFS] = WorldBeamPuffsStep,
    [WORLD_PICTURE_AIRSHIP_AWAY_START] = WorldAirshipAwayStart,
    [WORLD_PICTURE_AIRSHIP_AWAY] = WorldAirshipAwayStep
};

/*
 * @routine EE:43BD WorldPictureRoutinesRun
 * WHAT IT DOES: Runs the routine that chooses and places the world map's pictures for this frame.
 * HOW: The routine may set another one, which has its turn in the next frame.
 */
void WorldPictureRoutinesRun(void)
{
    if (world_picture_routine != WORLD_PICTURE_KEPT) {
        routines[world_picture_routine]();
    }
}

/*
 * @routine EE:4F16 WorldPictureNone
 * WHAT IT DOES: Keeps the first two pictures off the screen.
 */
void WorldPictureNone(void)
{
    world_pictures[0].shape = WORLD_NO_SHAPE;
    world_pictures[1].shape = WORLD_NO_SHAPE;
}
