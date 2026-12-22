/* World map effect: a figure of its own flies in the airship's place, without a shadow. */
#include "ff6.h"

/*
 * @routine EE:5354 WorldLoneFlyerStart
 * WHAT IT DOES: Starts the effect in which another flying figure stands where the airship would be,
 * and shows its first frame.
 * HOW: Changes the effect's number to that of the running one ($13), puts the two sprites of the
 * shadow off the screen, copies the fifth palette of the table at E6:8000 to $7E:E140 and starts
 * the picture counters at 0 and 1.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void WorldLoneFlyerStart(void)
{
    enum { PALETTE = 0x0080, PALETTE_SIZE = 0x20 };
    u16 i;

    wr8(world_picture_routines, 0x13);
    wr8(world_sprites + 9, 0xE0);
    wr8(world_sprites + 13, 0xE0);
    for (i = 0; i != PALETTE_SIZE; i = (u16)(i + 2)) {
        wr16(world_sprite_colors + 64 + i, rd16(object_colour_sets + PALETTE + i));
    }
    wr16(world_picture_records, 0);
    wr16(world_picture_records + 2, 1);
    WorldLoneFlyerFrame();
}

/*
 * @routine EE:5394 WorldLoneFlyerStep
 * WHAT IT DOES: The running effect's door in the table of effects.
 * HOW: Saves the data bank and the flags and runs on into the frame's work.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void WorldLoneFlyerStep(void)
{
    WorldLoneFlyerFrame();
}

/*
 * @routine EE:5396 WorldLoneFlyerFrame
 * WHAT IT DOES: One frame of the lone flying figure: its picture and its place on the screen.
 * HOW: The picture changes every third frame through the four of the table at EE:5350 ($5F, $60,
 * $61, $60). The figure is sprite object 0, in the middle of the screen, and stands higher by
 * $51/256 of the altitude's high byte, as the airship does.
 * WAITS: no.
 * Entry: $B660 picture turn, $B662 frames left, $30 altitude. Exit: nothing.
 */
void WorldLoneFlyerFrame(void)
{
    u8 left = (u8)(rd8(world_picture_records + 2) - 1);

    if (left == 0) {
        wr8(world_picture_records, (u8)((rd8(world_picture_records) + 1) & 3));
        left = 3;
    }
    wr8(world_picture_records + 2, left);
    wr8(world_picture_list, rd8(lone_flyer_pictures + rd8(world_picture_records)));

    wr8(WRMPYA, rd8(world_height + 1));
    wr8(WRMPYB, 0x51);
    wr8(world_picture_list + 2, 0x80);
    wr8(world_picture_list + 4, (u8)(0x80 - rd8(RDMPYH)));
}
