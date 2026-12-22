/* anim_triangle.c: the three cornered window that moves, turns and grows. */
#include "btlgfx/btlgfx_anim_screen.h"
#include "btlgfx/btlgfx_anim_slots.h"

u8 triangle_size, triangle_angle;

/*
 * @routine C1:E3B3 BattleGfxAnimTriangleChange
 * WHAT IT DOES: Script command: moves, sizes and turns the triangle by four amounts: across, down, size, angle. Across
 * is turned round for a slot whose ways are turned.
 */
void BattleGfxAnimTriangleChange(void)
{
    u8 across = anim_script[0];

    if ((anim_slot->facing & FACING_TURNED) != 0) {
        across = (u8)-across;
    }
    anim_mark_x = (u8)(anim_mark_x + across);
    anim_mark_y = (u8)(anim_mark_y + anim_script[1]);
    triangle_size = (u8)(triangle_size + anim_script[2]);
    triangle_angle = (u8)(triangle_angle + anim_script[3]);
    anim_script += 3;
}

/*
 * @routine C1:E3FF BattleGfxAnimTriangleToTarget
 * WHAT IT DOES: Script command: puts the triangle's middle at the slot's target.
 */
void BattleGfxAnimTriangleToTarget(void)
{
    anim_mark_x = seen_place(anim_slot->end_x);
    anim_mark_y = seen_place(anim_slot->end_y);
    anim_script--;
}

/*
 * @routine C1:E414 BattleGfxAnimTriangleToOwner
 * WHAT IT DOES: Script command: puts the triangle's middle at the slot's owner.
 */
void BattleGfxAnimTriangleToOwner(void)
{
    anim_mark_x = seen_place(anim_slot->start_x);
    anim_mark_y = seen_place(anim_slot->start_y);
    anim_script--;
}

/*
 * @routine C1:E429 BattleGfxAnimTriangleSet
 * WHAT IT DOES: Script command: gives the triangle a place, across and down, a size and an angle.
 */
void BattleGfxAnimTriangleSet(void)
{
    anim_mark_x = anim_script[0];
    anim_mark_y = anim_script[1];
    triangle_size = anim_script[2];
    triangle_angle = anim_script[3];
    anim_script += 3;
}

/* The sine of an angle times the triangle's size, counted from the middle. */
static u8 corner_at(int angle)
{
    return (u8)(TRIANGLE_MIDDLE + BattleGfxSineTimesByte((u8)angle, triangle_size));
}

/*
 * @routine C1:E44D BattleGfxAnimTriangleDraw
 * WHAT IT DOES: Script command: works out the triangle's corners and makes the window of it.
 * HOW: Each corner is sine and cosine of an angle, a third of a turn on from the one before.
 */
void BattleGfxAnimTriangleDraw(void)
{
    u8 angle = triangle_angle;

    triangle_corners[0] = (TriangleCorner){ corner_at(angle), corner_at(angle + 0x40) };
    triangle_corners[1] = (TriangleCorner){ corner_at(angle + 0x55), corner_at(angle + 0x95) };
    triangle_corners[2] = (TriangleCorner){ corner_at(angle + 0xAA), corner_at(angle + 0xEA) };
    BattleGfxTriangleWindow();
    anim_script--;
}

/*
 * @routine C1:E4B5 BattleGfxAnimTriangleDrawSkewed
 * WHAT IT DOES: Script command: the same for a triangle that turns the other way and has unequal sides.
 * HOW: The second corner is 0x50 further on than the first; the third takes its two parts at angles that do not belong
 * together, so that it is not on the circle.
 */
void BattleGfxAnimTriangleDrawSkewed(void)
{
    u8 angle = (u8)~triangle_angle;

    triangle_corners[0] = (TriangleCorner){ corner_at(angle), corner_at(angle + 0x40) };
    triangle_corners[1] = (TriangleCorner){ corner_at(angle + 0x50), corner_at(angle + 0x90) };
    triangle_corners[2] = (TriangleCorner){ corner_at(angle + 0x90), corner_at(angle + 0x4A) };
    BattleGfxTriangleWindow();
    anim_script--;
}
