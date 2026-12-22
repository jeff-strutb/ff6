/* The scene of a beam of light that sweeps over the world: window lines, colors and the camera's flight. */
#include "ff6.h"

/* Waits until the vertical blank interrupt has marked a new frame. */
static void wait_frame(void)
{
    while (rd8(world_frames_passed) == 0) { }
    wr8(world_frames_passed, 0);
}

/* One step from a brightness toward the one that is wanted. */
static u8 toward_wanted(u8 brightness)
{
    u8 wanted = rd8(world_brightness_wanted);

    if (brightness == wanted) {
        return brightness;
    }
    return (u8)(brightness > wanted ? brightness - 1 : brightness + 1);
}

/* How far it is from one coordinate to another. The way there, 1 or -1, goes to `way`. */
static u8 distance_and_way(u8 from, u8 to, u32 way)
{
    wr8(way, 0xFF);
    if (from >= to) {
        return (u8)(from - to);
    }
    inc8(way);
    inc8(way);
    return (u8)(to - from);
}

/* The beam's two ends for this frame, before the camera sees them. */
static void move_beam_ends(void)
{
    if ((rd16(world_scene_flags) & 0x0008) == 0) {
        wr16(world_picture_work, (u16)(rd16(world_picture_work) + 0x0180));
        wr16(world_picture_work + 2, (u16)(rd16(world_picture_work + 2) - 0x0100));
        wr16(world_picture_work + 4, (u16)(rd16(world_picture_work + 4) + 0x00E0));
    } else {
        wr16(world_picture_work, (u16)(rd16(world_picture_work) - 0x0180));
        wr16(world_picture_work + 2, (u16)(rd16(world_picture_work + 2) - 0x0060));
        wr16(world_picture_work + 4, (u16)(rd16(world_picture_work + 4) - 0x0120));
    }
}

/*
 * @routine EE:1378 WorldBeamScene
 * WHAT IT DOES: Plays the scene in which a flickering beam of light sweeps over the world while
 * the view flies along, and fades it out at the end. It runs for 128 frames.
 * HOW: The beam is the color window. Its two edges are two lines drawn into the window table at
 * $7E:620E, four bytes to a screen line; the beam's upper end is at the high bytes of $B650 and
 * $B652, the lower one at those of $B654 and $B656, and a random width of 0 to 2 is taken off on
 * one side and added on the other (the lower end one more). Bit 3 of $E9 picks one of two sweeps,
 * each with a direction of flight of its own. The fixed color's red and green flicker by the random
 * table. In the last eight frames the wanted brightness goes down from 14 to 0, and the brightness
 * follows by up to two steps a frame. The width is kept in the high byte of the frame counter
 * $B658, which the count clears again.
 * WAITS: one vertical blank by the status register, then the interrupt's mark of each frame.
 * Entry: bit 3 of $E9, which sweep. Exit: the screen dark, interrupts and tables off.
 */
void WorldBeamScene(void)
{
    enum { FRAMES = 0x80, LAST_FRAMES = 8, TABLE_BYTES = 0x700 };
    u16 i;

    wr8(INIDISP, 0x8F);
    wr8(NMITIMEN, 0);
    wr8(HDMAEN, 0);
    wr8(field_random_index, 0x40);
    WorldSpriteRowsHide();

    for (i = 0; i != TABLE_BYTES; i += 2) {
        wr16(world_window_edges + i, 0x0001);
    }
    for (i = 0; i != 10; i += 2) {
        wr16(world_sprite_colors + 66 + i, rd16(world_sprite_colors + 214 + i));
    }

    /* The view: how high the ground reaches, and its scale at the top and at the bottom. */
    wr16(world_ground_lines_level, 0x00E0);
    wr16(world_ground_lines, 0x00E0);
    wr16(world_scale, 0x7370);
    wr16(world_distance_first, 0x3000);
    wr16(world_distance_last, 0xFFFF);
    WorldGroundPerspective();
    wr16(world_speed, 0x0400);

    if ((rd16(world_scene_flags) & 0x0008) == 0) {
        wr16(world_ground_heading, 310);
        wr16(world_picture_work, 0x2000);
        wr16(world_picture_work + 2, 0xA000);
        wr16(world_picture_work + 4, 0x2000);
        wr16(world_picture_work + 6, 0xE000);
    } else {
        wr16(world_ground_heading, 60);
        wr16(world_picture_work, 0xD000);
        wr16(world_picture_work + 2, 0x7000);
        wr16(world_picture_work + 4, 0xF000);
        wr16(world_picture_work + 6, 0xE000);
    }
    wr16(world_picture_work + 8, 0);
    wr16(world_picture_work + 10, FRAMES);

    wr8(W12SEL, 0);
    wr8(W34SEL, 0);
    wr8(WOBJSEL, 0x30);
    wr8(TS, 0);
    wr8(TMW, 0);
    wr8(TSW, 0);
    wr8(CGWSEL, 0x20);
    wr8(CGADSUB, 0x03);
    wr8(COLDATA, 0x68);
    wr8(COLDATA, 0x8F);
    wr8(BG2VOFS, 0x30);
    wr8(BG2VOFS, 0x00);
    wr8(world_picture_routines, 0x15);
    wr8(BGMODE, 0x07);

    wr8(APUIO2, 0x80);
    wr8(APUIO1, 0x51);
    wr8(APUIO0, 0x18);

    set8(world_flight_off, 0x20);
    set8(world_scene_flags, 0x02);

    do {
        (void)rd8(RDNMI);
    } while ((rd8(HVBJOY) & 0x80) == 0);
    wr8(NMITIMEN, 0x81);
    wait_frame();

    do {
        u8 flicker, width, top_x, bottom_x;
        u16 count, frames_left;

        flicker = rd8(field_random_index);
        wr8(COLDATA, (u8)((rd8(random_table + flicker) & 0x0F) | 0x60));

        move_beam_ends();

        /* The left edge: one side of the beam, a little further out than its middle. */
        wr16(world_scratch_5, 0);
        count = (u16)((rd16(world_picture_work + 8) + 1) & 0x00FF);
        wr16(world_picture_work + 8, count);
        width = rd8(random_table + count) & 0x03;
        if (width == 3) {
            width = 0;
        }
        wr8(world_picture_work + 9, width);

        top_x = rd8(world_picture_work + 1);
        wr8(world_scratch_1, (u8)(top_x - width));
        wr8(world_scratch_1 + 1, rd8(world_picture_work + 3));
        bottom_x = rd8(world_picture_work + 5);
        wr8(world_scratch_2, (u8)(bottom_x - width - 1));
        wr8(world_scratch_2 + 1, rd8(world_picture_work + 7));
        WorldWindowLineDraw();

        /* The right edge. */
        top_x = rd8(world_picture_work + 1);
        width = rd8(world_picture_work + 9);
        wr8(world_scratch_1, (u8)(top_x + width));
        wr8(world_scratch_1 + 1, rd8(world_picture_work + 3));
        bottom_x = rd8(world_picture_work + 5);
        wr8(world_scratch_2, (u8)(bottom_x + width + 1));
        wr8(world_scratch_2 + 1, rd8(world_picture_work + 7));
        wr8(world_scratch_5, 0x01);
        WorldWindowLineDraw();

        WorldPictureRoutinesRun();
        WorldPicturesDrawCut();
        WorldMoveSea();
        WorldMoveAhead();
        WorldGroundScrollLarge();

        frames_left = dec16(world_picture_work + 10);
        if (frames_left < LAST_FRAMES) {
            wr8(world_brightness_wanted, (u8)(frames_left * 2));
        }

        wait_frame();
        wr8(world_brightness, toward_wanted(toward_wanted(rd8(world_brightness))));
    } while (rd8(world_picture_work + 10) != 0);

    wr8(INIDISP, 0x80);
    wr8(HDMAEN, 0);
}

/*
 * @routine EE:165F WorldWindowLineDraw
 * WHAT IT DOES: Draws one edge of a window: a straight line from an upper point to a lower one,
 * as one position for each screen line. Above and below the line the window is shut.
 * HOW: Bresenham's line. The table at $7E:620E has four bytes to a screen line; $60 is 0 to draw
 * a left edge (first byte) and 1 for a right edge (second byte). When the line is wider than high
 * a position is written each time it comes down a screen line, else at every step. Then the lines
 * above the upper point and those after the lower one get $FF in a left edge and 0 in a right
 * edge, which is an empty window. Two ends at the very same point would count down from 0 and
 * go round 65536 times; the beam, always higher than nothing, never does.
 * WAITS: no.
 * Entry: upper point in $58 (across) and $59 (down), lower one in $5A and $5B, edge in $60.
 * Exit: nothing.
 */
void WorldWindowLineDraw(void)
{
    enum { LINE = 4, LAST_OF_TABLE = 0x037F };
    u8 across, down, top_y, bottom_y, error, position, step, fill;
    u16 place, steps, end;

    position = rd8(world_scratch_1);
    across = distance_and_way(position, rd8(world_scratch_2), world_scratch_3);
    wr8(world_scratch_4, across);
    top_y = rd8(world_scratch_1 + 1);
    bottom_y = rd8(world_scratch_2 + 1);
    down = distance_and_way(top_y, bottom_y, world_scratch_3 + 1);
    wr8(world_scratch_4 + 1, down);

    step = rd8(world_scratch_3);
    place = (u16)(rd8(world_scratch_1 + 1) * LINE);
    place = (u16)(place + rd16(world_scratch_5));

    if (down < across) {
        steps = across;
        error = across >> 1;
        do {
            if (error >= down) {
                error = (u8)(error - down);
            } else {
                error = (u8)(error - down + across);
                wr8(world_window_edges + place, position);
                place += LINE;
            }
            position = (u8)(position + step);
        } while (--steps != 0);
    } else {
        steps = down;
        error = down >> 1;
        do {
            if (error >= across) {
                error = (u8)(error - across);
            } else {
                error = (u8)(error - across + down);
                position = (u8)(position + step);
            }
            wr8(world_window_edges + place, position);
            place += LINE;
        } while (--steps != 0);
    }

    /* Shut the window above the line. */
    end = (u16)(rd8(world_scratch_1 + 1) * LINE);
    end = (u16)(end + rd16(world_scratch_5));
    wr16(world_scratch_6, end);
    fill = (rd8(world_scratch_5) & 0x01) != 0 ? 0x00 : 0xFF;
    for (place = rd16(world_scratch_5); place != end; place += LINE) {
        wr8(world_window_edges + place, fill);
    }

    /* And below it, down to the last of 224 lines. */
    place = (u16)((u8)(rd8(world_scratch_2 + 1) + 1) * LINE);
    place = (u16)(place + rd16(world_scratch_5));
    end = (u16)(place + LAST_OF_TABLE);
    wr16(world_scratch_6, end);
    do {
        wr8(world_window_edges + place, fill);
        place += LINE;
    } while (place < end);
}
