/* The round window with edges that run in waves. */
#include "btlgfx/btlgfx_anim_screen.h"

/*
 * @routine C2:DA15 BattleGfxBendWindowLines
 * @routine C2:D81E BattleGfxRoundAroundZero
 * WHAT IT DOES: Makes a circle whose lines are moved sideways in waves.
 * HOW: The angle goes on by one step for each time the window is made and by another for each line of the shape; its
 * sine moves the line's middle.
 */
void BattleGfxBendWindowLines(const CircleLines *circle, WindowWaves waves)
{
    round_window.angle += waves.frame_turn;
    for (int line = SHAPE_MIDDLE - circle->count; line < SHAPE_MIDDLE + circle->count; line++) {
        int out = line < SHAPE_MIDDLE ? SHAPE_MIDDLE - 1 - line : line - SHAPE_MIDDLE;
        u8 angle = (u8)(round_window.angle + waves.line_turn * (line + 1));

        window_shape_line(line, round_window.middle_x + BattleGfxSineTimesByte(angle, waves.size), circle->half[out]);
    }
}
