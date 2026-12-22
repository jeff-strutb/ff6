/* Two scenes of the world map's scripts with light that is cut out by the windows: a ray that
   strikes the ground, and discs that grow. */
#include "ff6.h"

enum {
    TABLE_BYTES = 0x0700,  /* two window tables, four edges for each of 224 lines */
    SECOND_TABLE = 0x0380
};

/* Picture off but at full light, interrupts and table channels off. */
static void screen_off(void)
{
    wr8(INIDISP, 0x8F);
    wr8(NMITIMEN, 0);
    wr8(HDMAEN, 0);
}

/* Until the vertical blank interrupt has raised $24. */
static void wait_frame(void)
{
    while (rd8(world_frames_passed) == 0) {
    }
    wr8(world_frames_passed, 0);
}

/* The same, but two frames. */
static void wait_two_frames(void)
{
    while (rd8(world_frames_passed) < 2) {
    }
    wr8(world_frames_passed, 0);
}

/* Switches the vertical blank interrupt on, once the screen is in the blank, and lets it come. */
static void start_frames(void)
{
    do {
        (void)rd8(RDNMI);
    } while (!(rd8(HVBJOY) & 0x80));
    wr8(NMITIMEN, 0x81);
    wait_frame();
}

/* The brightness goes one step nearer to where it should be, and is shown. */
static void step_light(void)
{
    u8 light = rd8(world_brightness);
    u8 goal = rd8(world_brightness_wanted);

    if (light > goal) {
        light--;
    } else if (light < goal) {
        light++;
    }
    wr8(world_brightness, light);
    wr8(INIDISP, light == 0 ? 0x80 : light);
}

/* The same word for every pair of edges in both tables. */
static void fill_both_tables(u16 edges)
{
    u16 i;

    for (i = 0; i != TABLE_BYTES; i += 2) {
        wr16(world_window_edges + i, edges);
    }
}

/* Straight down on the ground. */
static void view_from_above(void)
{
    wr16(world_ground_lines_level, 0x00E0);
    wr16(world_ground_lines, 0x00E0);
    wr16(world_scale, 0x7000);
    wr16(world_distance_first, 0x3000);
    wr16(world_distance_last, 0xFFFF);
}

/* The turned layer, with the added colour let in by the two windows of the colour mathematics. */
static void show_ground_with_windows(void)
{
    wr8(BGMODE, 7);
    wr8(W12SEL, 0);
    wr8(W34SEL, 0);
    wr8(WOBJSEL, 0xA0);
    wr8(TS, 0);
    wr8(TSW, 0);
    wr8(CGWSEL, 0x10);
}

/* Counts the frame at `count` and shows the table drawn last time. The other one, whose offset
   is handed back, is to be drawn now. */
static u16 swap_tables(u32 count)
{
    if (inc16(count) & 1) {
        wr16(world_window_table + 1, 0x658E);
        wr16(world_window_table + 4, 0x677E);
    } else {
        wr16(world_window_table + 1, 0x620E);
        wr16(world_window_table + 4, 0x63FE);
    }
    return (rd16(count) & 1) ? 0 : SECOND_TABLE;
}

/* Fills one table, eight blocks of 28 lines side by side. The Japanese version has the second
   block 12 lines too far down, so that lines 28 to 39 are never cleared. */
static void fill_table(u16 table, u16 edges)
{
    u16 i, at;

    for (i = 0; i < 0x38; i++) {
        at = (u16)(table + i * 2);
        wr16(world_window_edges + at, edges);
        wr16(VER(world_window_edges + 112, world_window_edges + 112) + at, edges);
        wr16(world_window_edges + 224 + at, edges);
        wr16(world_window_edges + 336 + at, edges);
        wr16(world_window_edges + 448 + at, edges);
        wr16(world_window_edges + 560 + at, edges);
        wr16(world_window_edges + 672 + at, edges);
        wr16(world_window_edges + 784 + at, edges);
    }
}

/* Draws a disc into the table: its middle, its first edge in the table, its radius in dots. */
static void draw_disc(u16 across, u16 down, u16 edge, u16 radius)
{
    wr16(world_scratch_1, across);
    wr16(world_scratch_2, down);
    wr16(world_scratch_3, edge);
    wr16(world_scratch_4, radius);
    WorldCircleWindow();
}

/* The ray sweeps from the right edge to the left while its far end rises. Then it narrows at the
   foot, and at last widens at the far end. */
static void ray_strikes(void)
{
    enum { GROUND_LINE = 0xDF, NEAR = 0x8800 };
    u16 v;

    for (;;) {
        v = (u16)(rd16(world_picture_records) - 0x0FF0);
        if (v >= 0x2000) {
            wr16(world_picture_records, v);
            wr16(world_picture_records + 2, (u16)(rd16(world_picture_records + 2) - 0x0A00));
            wr16(world_picture_records + 4, (u16)(rd16(world_picture_records + 4) - 0x0C80));
        }

        wr16(world_scratch_5, 0);
        wr8(world_scratch_1, rd8(world_picture_records + 1));
        wr8(world_scratch_1 + 1, rd8(world_picture_records + 3));
        wr8(world_scratch_2, rd8(world_picture_records + 5));
        wr8(world_scratch_2 + 1, GROUND_LINE);
        WorldWindowLineDraw();
        wr8(world_scratch_1, rd8(world_picture_records + 1));
        v = rd8(world_picture_records + 3);
        wr8(world_scratch_1 + 1, (u8)(v + rd8(world_picture_records + 9)));
        v = rd8(world_picture_records + 5);
        wr8(world_scratch_2, (u8)(v + rd8(world_picture_records + 7)));
        wr8(world_scratch_2 + 1, GROUND_LINE);
        wr8(world_scratch_5, 1);
        WorldWindowLineDraw();

        wait_frame();
        step_light();
        if (rd16(world_picture_records) >= NEAR) {
            continue;
        }
        v = rd16(world_picture_records + 6);
        if (v != 0) {
            wr16(world_picture_records + 6, (u16)(v - 0x0020));
            continue;
        }
        v = (u16)(rd16(world_picture_records + 8) + 0x0200);
        wr16(world_picture_records + 8, v);
        if (v == 0x4000) {
            return;
        }
    }
}

/*
 * @routine EE:0EAB WorldSceneRayAndBlasts
 * WHAT IT DOES: A scene of the world map's scripts: a ray of light strikes down on the ground,
 * and then a row of nine blasts grows from far to near. It never comes back.
 * HOW: The ray is the space between two slanting edges of a window, drawn line by line into the
 * table of the window channel. It sweeps from the right to the left while its far end rises,
 * narrows at the foot and then widens at the far end. For the blasts nine records of six words
 * come from ROM: middle across and down, radius, its growth, its limit, and the frames to wait
 * first. Each frame draws every blast that has begun as a disc, in turn into the first and the
 * second window, so that a later one covers an earlier one's lines. Two tables take turns: one is
 * shown while the other is drawn. In the Japanese version lines 28 to 39 are not cleared in
 * between, so old edges stay there.
 * WAITS: for the vertical blank at the start, once a frame for $24, and for two frames a turn
 * while the blasts grow, for ever.
 * Entry: the world map's memory. Exit: none; the loop has no end.
 */
void WorldSceneRayAndBlasts(void)
{
    enum { BLASTS_BYTES = 0x6C, BLAST_BYTES = 0x0C };
    u16 i, table, v;

    screen_off();
    WorldSpriteRowsHide();
    fill_both_tables(0);
    view_from_above();
    wr16(world_picture_records, 0xFF00);
    wr16(world_picture_records + 2, 0xC000);
    wr16(world_picture_records + 4, 0xF800);
    wr16(world_picture_records + 6, 0x0400);
    wr16(world_picture_records + 8, 0x0000);
    show_ground_with_windows();
    wr8(COLDATA, 0xF0);
    set8(world_scene_flags, 0x02);
    start_frames();
    WorldGroundPerspective();
    ray_strikes();

    for (i = 0; i != BLASTS_BYTES; i += 2) {
        wr16(world_picture_records + i, rd16(blast_records + i));
    }
    wr16(world_picture_work, 0);
    wr8(COLDATA, 0x3F);
    wr8(COLDATA, 0x50);
    wr8(COLDATA, 0x80);

    for (;;) {
        table = swap_tables(world_picture_work);
        wr16(world_scratch_7, table);
        fill_table(table, 0);
        wr16(world_picture_work + 2, 0);
        for (i = 0; i != BLASTS_BYTES; i += BLAST_BYTES) {
            v = rd16(world_picture_records + 10 + i);
            if (v != 0) {
                wr16(world_picture_records + 10 + i, (u16)(v - 1));
            } else {
                u16 across, down, edge;

                v = rd16(world_picture_records + 4 + i);
                v = (u16)(v + rd16(world_picture_records + 6 + i));
                if (v < rd16(world_picture_records + 8 + i)) {
                    wr16(world_picture_records + 4 + i, v);
                }
                v = rd16(world_picture_records + 4 + i);
                wr16(world_scratch_1, v);
                WorldCircleWidths();
                across = rd16(world_picture_records + i);
                down = rd16(world_picture_records + 2 + i);
                edge = (rd16(world_picture_work + 2) & 1) ? 2 : 0;
                edge = (u16)(edge + rd16(world_scratch_7));
                draw_disc(across, down, edge, rd16(world_picture_records + 5 + i) & 0x00FF);
            }
            (void)inc16(world_picture_work + 2);
        }
        wait_two_frames();
    }
}

/*
 * @routine EE:1186 WorldSceneTwoBlasts
 * WHAT IT DOES: A scene of the world map's scripts: two discs of light grow at once, with a sound
 * as they begin, while the picture's colours lose strength; then it goes dark.
 * HOW: The colours are taken apart into their three parts beforehand, so that each turn can mix
 * them anew with the strength at $B658, which falls from $F0 by $0C and is used while it is $90
 * or more. The discs stand at ($30, $90) and ($A0, $60), one for each window, with one radius at
 * $B650 that grows by two dots a turn; a turn draws the radius of the turn before. Nothing
 * happens for the first 16 turns. When the radius is $E0 or more the brightness' goal goes down
 * with what is left up to $FF. Window tables take turns as in WorldSceneRayAndBlasts, with the
 * same fault in the Japanese version.
 * WAITS: for the vertical blank at the start, once for $24, then for two frames a turn.
 * Entry: the world map's memory. Exit: nothing.
 */
void WorldSceneTwoBlasts(void)
{
    enum { NO_LIGHT = 0x00FF, STRENGTH_STEP = 0x0C, STRENGTH_LEAST = 0x80, GROWS = 0x0200 };
    u16 table, v;
    u8 wait, radius;

    screen_off();
    WorldSpriteRowsHide();
    fill_both_tables(NO_LIGHT);
    wr16(world_picture_work, 0);
    wr16(world_picture_work + 2, 0);
    wr16(world_picture_work + 4, 0);
    wr16(world_picture_work + 8, 0x00F0);
    wr16(world_picture_work + 10, 0x0010);
    view_from_above();
    WorldGroundPerspective();
    show_ground_with_windows();
    wr8(COLDATA, 0x3F);
    wr8(COLDATA, 0xD4);
    set8(world_scene_flags, 0x02);
    wr8(world_brightness, 3);
    (void)WorldPaletteSplit();
    start_frames();

    do {
        wait = rd8(world_picture_work + 10);
        if (wait != 0) {
            wait--;
            if (wait == 0) {
                wr8(APUIO2, 0x80);
                wr8(APUIO1, 0x74);
                wr8(APUIO0, 0x18);
            }
            wr8(world_picture_work + 10, wait);
        } else {
            v = (u16)(rd16(world_picture_work + 8) - STRENGTH_STEP);
            if (v >= STRENGTH_LEAST) {
                wr16(world_picture_work + 8, v);
            }
            v = rd16(world_picture_work + 8);
            if (v >= 0x0090) {
                wr16(world_scratch_1, v);
                WorldPaletteDim();
            }
            table = swap_tables(world_picture_work + 4);
            fill_table(table, NO_LIGHT);
            wr16(world_scratch_7, table);

            v = rd16(world_scratch_7);
            draw_disc(0x0030, 0x0090, v, rd16(world_picture_work + 1));
            v = (u16)(2 + rd16(world_scratch_7));
            draw_disc(0x00A0, 0x0060, v, rd16(world_picture_work + 1));
            v = (u16)(rd16(world_picture_work) + GROWS);
            wr16(world_picture_work, v);
            wr16(world_scratch_1, v);
            WorldCircleWidths();
        }

        wait_two_frames();
        step_light();
        radius = rd8(world_picture_work + 1);
        if (radius >= 0xE0) {
            wr8(world_brightness_wanted, (u8)(0xFF - rd8(world_picture_work + 1)) >> 1);
        }
    } while (rd8(world_brightness) != 0);

    wr8(HDMAEN, 0);
}
