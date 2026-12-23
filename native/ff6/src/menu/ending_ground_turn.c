/* ending_ground_turn.c: the ending's ground, turned and slanting away: a size and a turn for every two lines. */
#include "menu/ending_scenes.h"
#include "menu/menu_core.h"

/*
 * @routine C3:DE7A EndingSine
 * WHAT IT DOES: Gives the sine of an angle, 256 to a turn; 0x7FFF is the largest.
 */
s16 EndingSine(u8 angle)
{
    return ending_sines[angle];
}

/*
 * @routine C3:DE76 EndingCosine
 * WHAT IT DOES: Gives the cosine of an angle: the sine a quarter turn further on.
 */
s16 EndingCosine(u8 angle)
{
    return EndingSine((u8)(angle + 64));
}

/* A sine or cosine as the ground's matrix has it at a distance. No ground is nearer than a whole one. */
static s16 at_distance(s16 whole, s32 distance)
{
    enum { ONE = 256 };
    s32 wholes = distance > ONE ? distance / ONE : 1;

    return (s16)(whole / 2 / wholes);
}

/* The entries go in pairs from the picture's foot up. */
void ending_ground_lines(GroundLines *lines)
{
    const int AT_FOOT = VER(224, 225);
    s16 cosine = EndingCosine(ending_camera.angle), sine = EndingSine(ending_camera.angle);

    for (int entry = GROUND_ENTRY_FIRST; entry <= GROUND_ENTRY_LAST; entry++) {
        s32 distance = ending_camera.distance - ((AT_FOOT - entry) >> 1) * ending_camera.step;

        lines->entries[entry - GROUND_ENTRY_FIRST] = (GroundEntry){
            .cosine = at_distance(cosine, distance), .sine = at_distance(sine, distance)
        };
    }
}

/*
 * @routine C3:DDD2 EndingGroundTables
 * WHAT IT DOES: Shows the ground over the whole picture as the camera sees it: every two lines further up it is as much
 * nearer as the camera's step says.
 */
void EndingGroundTables(void)
{
    GroundLines lines;

    ending_ground_lines(&lines);
    EndingGroundWholeChannels(&lines);
}
