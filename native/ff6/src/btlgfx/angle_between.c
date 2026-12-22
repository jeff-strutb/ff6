/* How far apart two places on the screen are and which way the one lies from the other. */
#include "btlgfx/btlgfx_anim_screen.h"

/*
 * @routine C1:6C8E BattleGfxMeasureLine
 * WHAT IT DOES: Finds the distance and the angle from one place to another.
 * HOW: Both differences, in steps of eight dots, look them up in two tables. The tables hold one quarter of the circle;
 * which way the differences go puts the angle into the right one.
 */
MeasuredLine BattleGfxMeasureLine(u8 x, u8 y, u8 to_x, u8 to_y)
{
    enum { STEP_DOTS = 8, HALF_CIRCLE = 0x80 };
    bool to_right = to_x > x;
    bool to_below = to_y > y;
    u8 across = to_right ? to_x - x : x - to_x;
    u8 down = to_below ? to_y - y : y - to_y;
    u8 angle = line_angles[down / STEP_DOTS][across / STEP_DOTS];

    if (to_right && !to_below) {
        angle = (u8)-angle;
    } else if (!to_right && to_below) {
        angle = (u8)(HALF_CIRCLE - angle);
    } else if (!to_right) {
        angle = (u8)(HALF_CIRCLE + angle);
    }
    return (MeasuredLine){
        .angle = angle,
        .length = line_distances[down / STEP_DOTS][across / STEP_DOTS],
        .across = across
    };
}
