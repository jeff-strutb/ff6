/* A scene of the world map's scripts: four beams of light swing to and fro over the ground. */
#include "ff6.h"

/* A beam is a left and a right edge, each with the place across and the line of its top and of
   its foot. The tops are on line 0, the feet on line $4E; where the tops are across is worked
   out as the beams swing. */
static const struct {
    u32 place;
    u8 value;
} beam_edges[] = {
    { tunnel_pictures + 19215, 0 }, { tunnel_pictures + 19219, 0 }, { tunnel_pictures + 19223, 0 }, { tunnel_pictures + 19227, 0 },
    { tunnel_pictures + 19231, 0 }, { tunnel_pictures + 19235, 0 }, { tunnel_pictures + 19239, 0 }, { tunnel_pictures + 19243, 0 },
    { tunnel_pictures + 19217, 0x4E }, { tunnel_pictures + 19221, 0x4E }, { tunnel_pictures + 19225, 0x4E }, { tunnel_pictures + 19229, 0x4E },
    { tunnel_pictures + 19233, 0x4E }, { tunnel_pictures + 19237, 0x4E }, { tunnel_pictures + 19241, 0x4E }, { tunnel_pictures + 19245, 0x4E },
    { tunnel_pictures + 19216, 0x65 }, { tunnel_pictures + 19220, 0x67 },
    { tunnel_pictures + 19224, 0x8A }, { tunnel_pictures + 19228, 0x8C },
    { tunnel_pictures + 19232, 0x9A }, { tunnel_pictures + 19236, 0x9B },
    { tunnel_pictures + 19240, 0x70 }, { tunnel_pictures + 19244, 0x71 }
};

/* How each beam swings: angle, middle, degrees at a time, half its width. */
static const struct {
    u32 place;
    u16 value;
} beam_swings[] = {
    { world_picture_records, 0x00 }, { world_picture_records + 2, 0x64 }, { world_picture_records + 4, 3 }, { world_picture_records + 6, 7 },
    { world_picture_records + 8, 0x1E }, { world_picture_records + 10, 0x8C }, { world_picture_records + 12, 2 }, { world_picture_records + 14, 7 },
    { world_picture_records + 16, 0x28 }, { world_picture_records + 18, 0xA0 }, { world_picture_records + 20, 4 }, { world_picture_records + 22, 4 },
    { world_picture_records + 24, 0x19 }, { world_picture_records + 26, 0x6E }, { world_picture_records + 28, 2 }, { world_picture_records + 30, 3 }
};

/* Until the vertical blank interrupt has raised $24. */
static void wait_frame(void)
{
    while (rd8(world_frames_passed) == 0) {
    }
    wr8(world_frames_passed, 0);
}

/* The brightness goes one step nearer to where it should be. */
static u8 step_light(void)
{
    u8 light = rd8(world_brightness);
    u8 goal = rd8(world_brightness_wanted);

    if (light > goal) {
        light--;
    } else if (light < goal) {
        light++;
    }
    wr8(world_brightness, light);
    return light;
}

/* Unpacks from the ROM place given to $7E:2000. */
static void unpack_pictures(u32 from)
{
    wr16(world_unpack_from, PTR(from));
    wr8(world_unpack_from + 2, BANK(from));
    wr16(world_unpack_to, 0x2000);
    wr8(world_unpack_to + 2, 0x7E);
    WorldUnpack();
}

/* One of the scene's tables of the added colour: dark for 78 lines, then fading downwards. */
static void build_glow(void)
{
    enum { DARK_BYTES = 0x9C, ALL_BYTES = 0x1C0, BLUE = 0x80, GREEN = 0x40, RED = 0x20 };
    u16 i, red, other;

    for (i = 0; i != DARK_BYTES; i += 2) {
        wr8(world_shade_colors + i, 0);
        wr8(world_shade_colors + 1 + i, 0);
    }
    red = 0x0700;
    other = 0x0A00;
    wr16(world_scratch_1, red);
    wr16(world_scratch_2, other);
    for (; i != ALL_BYTES; i += 2) {
        red -= 0x0007;
        wr16(world_scratch_1, red);
        other -= 0x000A;
        wr16(world_scratch_2, other);
        wr8(world_shade_colors + i, rd8(world_scratch_1 + 1) | RED);
        wr8(world_shade_colors + 1 + i, rd8(world_scratch_2 + 1) | BLUE | GREEN);
    }
}

/* Moves the top of a beam along its swing. */
static void swing_beam(void)
{
    enum { ROUND = 0x168, HALF_ROUND = 0xB4 };
    u16 beam = (u16)(rd16(world_pad_before) << 3);
    u16 angle;
    u8 off, middle, half;
    bool carry;

    wr16(world_scratch_5, 0);
    angle = rd16(world_picture_records + beam);
    angle = (u16)(angle + rd16(world_picture_records + 4 + beam));
    if (angle >= ROUND) {
        angle -= ROUND;
    }
    wr16(world_picture_records + beam, angle);
    if (angle >= HALF_ROUND) {
        angle -= HALF_ROUND;
        wr16(world_scratch_5, 0xFFFF);
    }
    off = rd8(world_sine_table + angle) >> 3;
    wr8(world_scratch_3, off);
    if (rd8(world_scratch_5) & 0x80) {
        off = (u8)-off;
        wr8(world_scratch_3, off);
    }
    middle = (u8)(rd8(world_picture_records + 2 + beam) + off);
    wr8(world_scratch_3 + 1, middle);
    /* The subtraction takes the sum's carry. It is 0 here, so the beam is one dot wider to the left. */
    carry = false;
    half = rd8(world_picture_records + 6 + beam);
    wr8(tunnel_pictures + 19218 + beam, add8(middle, half, &carry));
    half = rd8(world_picture_records + 6 + beam);
    wr8(tunnel_pictures + 19214 + beam, sub8(middle, half, &carry));
}

/*
 * @routine EE:07C3 WorldSceneSwingingBeams
 * WHAT IT DOES: A scene of the world map's scripts: the view goes forward over the ground while
 * four beams of light swing from the top of the picture, and at the end it goes dark.
 * HOW: Loads the scene's colours and two packed sets of pictures, and builds a table of added
 * colour that glows below the horizon. The picture is told to run for $980 frames. The screen
 * timer goes to the scene's own handler, which changes to the turned layer at line $4E. Each
 * frame lifts the sky's layer until it stands at $30, moves the ground, and redraws one of the
 * four beams as two slanting edges of a window: beams 0 and 2 have the first window, 1 and 3 the
 * second, so two are seen at a time and all four flicker. The beam's top then swings by the sine
 * table, 31 dots to either side at most. In the last 128 frames the brightness follows the count
 * down.
 * WAITS: for the vertical blank before the picture is switched on, and once a frame for $24.
 * Entry: the world map's memory. Exit: nothing.
 */
void WorldSceneSwingingBeams(void)
{
    enum { FRAMES = 0x0980, LAST_FRAMES = 0x80 };
    u32 colours;
    u32 place;
    u16 i, beam, side, sky, left;
    u8 light;
    bool carry;

    wr8(INIDISP, 0x8F);
    wr8(NMITIMEN, 0);
    wr8(HDMAEN, 0);

    wr8(world_unpack_from, rd8(beam_scene_colours_pointer));
    wr8(world_unpack_from + 1, rd8(beam_scene_colours_pointer + 1));
    wr8(world_unpack_from + 2, rd8(beam_scene_colours_pointer + 2));
    colours = rd24(world_unpack_from);
    for (i = 0; i != 0x20; i += 2) {
        wr16(world_colours + 224 + i, rd16(colours + i));
    }
    unpack_pictures(0xD8DFB8);
    WorldSendLayerGraphics();
    unpack_pictures(0xD8E5BF);
    WorldSendLayerMaps();
    wr8(VMAIN, 0x80);
    wr16(VMADDL, 0x4800);
    for (i = 0; i < 0x0400; i++) {
        wr16(VMDATAL, 0);
    }
    WorldSpriteRowsHide();
    build_glow();

    wr16(world_ground_lines_level, 0x0092);
    wr16(world_heading, 0x00B4);
    wr16(world_scale, 0x3000);
    wr16(world_scale_copy, 0x3000);
    wr16(world_distance_first, 0x1800);
    wr16(world_distance_last, 0xFEFF);
    wr16(world_height, 0x3300);
    wr16(beam_scene_frames_left, FRAMES);
    wr16(world_scratch_7, 0xF000);
    wr16(world_pad_before, 0);
    for (i = 0; i < sizeof beam_swings / sizeof beam_swings[0]; i++) {
        wr16(beam_swings[i].place, beam_swings[i].value);
    }
    for (i = 0; i < sizeof beam_edges / sizeof beam_edges[0]; i++) {
        wr8(beam_edges[i].place, beam_edges[i].value);
    }
    set8(world_scene_flags, 0x03);

    wr8(W12SEL, 0);
    wr8(W34SEL, 0);
    wr8(WOBJSEL, 0xA0);
    wr8(TS, 0x02);
    wr8(TSW, 0);
    do {
        (void)rd8(RDNMI);
    } while (!(rd8(HVBJOY) & 0x80));
    wr8(NMITIMEN, 0xB1);
    wr16(interrupt_jump_timer + 1, at_WorldLineWithColourSums);
    wr8(interrupt_jump_timer + 3, 0xEE);
    wait_frame();

    for (;;) {
        wr16(VTIMEL, 0x004E);
        wr16(HTIMEL, 0x00C8);
        wr8(CGWSEL, 0x12);
        wr8(BGMODE, 1);
        wr8(CGADSUB, 0x03);
        wr8(BG2VOFS, rd8(world_scratch_7 + 1));
        wr8(BG2VOFS, 0);
        sky = (u16)(rd16(world_scratch_7) + 7);
        if ((s16)(u16)(sky - 0x3000) < 0) {
            wr16(world_scratch_7, sky);
        }
        wr16(world_ground_lines, rd16(world_ground_lines_level));

        /* $37 is the fraction of the place at $38; the carry goes on into its high byte */
        carry = false;
        wr16(world_place_y_fraction, add16(rd16(world_place_y_fraction), 0x0060, &carry));
        wr16(world_place_y + 1, add16(rd16(world_place_y + 1), 0, &carry));
        wr16(world_place_y, rd16(world_place_y) & 0x0FFF);
        wr16(world_gone_y, (u16)(rd16(world_gone_y) + 0x0060));

        WorldGroundPerspective();
        WorldPictureRoutinesRun();
        WorldPicturesDrawMap();
        WorldGroundScrollLarge();

        beam = (rd16(world_pad_before) + 1) & 3;
        wr16(world_pad_before, beam);
        place = (u32)beam << 3;
        wr16(world_scratch_1, rd16(tunnel_pictures + 19214 + place));
        wr16(world_scratch_2, rd16(tunnel_pictures + 19216 + place));
        side = (u16)(rd16(world_pad_before) << 1) & 2;
        wr16(world_scratch_5, side);
        WorldWindowLineDraw();
        wr16(world_scratch_1, rd16(tunnel_pictures + 19218 + place));
        wr16(world_scratch_2, rd16(tunnel_pictures + 19220 + place));
        side = (u16)(((rd16(world_pad_before) << 1) & 2) + 1);
        wr16(world_scratch_5, side);
        WorldWindowLineDraw();
        swing_beam();

        wait_frame();
        light = step_light();
        wr8(INIDISP, light == 0 ? 0x80 : light);
        left = dec16(beam_scene_frames_left);
        if (left == 0) {
            break;
        }
        if (left < LAST_FRAMES) {
            wr8(world_brightness_wanted, (u8)(left >> 4));
        }
    }
    wr8(INIDISP, 0x8F);
    wr8(HDMAEN, 0);
}
