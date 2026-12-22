/* The short scenes of the airship leaving the ground and coming down, and of getting off a chocobo. */
#include "ff6.h"

enum {
    LINES = 0xE0,
    CHANGE_SCENE = 0x10, /* $11F6 */

    /* What moves the sprites, in $CA. Each step sets the next one when it is done. */
    STEP_AIRSHIP_LIFTS = 6,
    STEP_AIRSHIP_ARRIVES = 7,
    STEP_AIRSHIP_LEAVES = 8,
    STEP_AIRSHIP_LANDS = 9,
    STEP_CHOCOBO_LEAVES = 10,
    STEP_CHOCOBO_GONE = 11,
    STEP_WALKING = 3,

    /* A row of the table of the view's movement at EE:98F1. */
    VIEW_ROW = 7,
    VIEW_ROWS = 32
};

/* Until the vertical blank interrupt has raised $24. */
static void wait_frame(void)
{
    while (rd8(world_frames_passed) == 0) {
    }
    wr8(world_frames_passed, 0);
}

/* The same with $24 and $25 looked at together. */
static void wait_frame_word(void)
{
    while (rd16(world_frames_passed) == 0) {
    }
    wr16(world_frames_passed, 0);
}

/* The brightness goes one step nearer to where it should be, and to the screen; at 0 the screen
   is switched off. */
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

/* One frame of ground, horizon and sprites. As long as the horizon is on the screen, the screen
   timer is set to it and the picture starts in mode 2 for the sky; else mode 7 from the top. */
static void draw_view(void)
{
    u8 mode;

    if (rd8(world_scratch_6) < LINES) {
        wr8(VTIMEL, (u8)(LINES - rd8(world_ground_lines)));
        mode = 2;
    } else {
        wr8(VTIMEL, 1);
        mode = 7;
    }
    wr8(BGMODE, mode);
    wr8(CGADSUB, 0x23);
    WorldSkyLeanColumns();
    WorldSkyLeanLines();
    wr16(world_ground_lines, rd16(world_ground_lines_level));
    WorldHorizonLeanSprites();
    WorldGroundPerspective();
    WorldPictureRoutinesRun();
    WorldPicturesDrawMap();
    WorldMoveSea();
}

/* The view as it is seen from the ground. */
static void view_from_ground(void)
{
    wr16(world_scale, 0x9000);
    wr16(world_distance_first, 0x8FFF);
    wr16(world_distance_last, 0xFFFF);
    wr16(world_scratch_6, 0x00F2);
    wr16(world_centre_screen_y, 0x0070);
    wr16(world_ground_lines_level, LINES);
    wr16(world_ground_lines, LINES);
}

/* The view as it is seen from the air, with the horizon at line $92 from below. */
static void view_from_air(void)
{
    wr16(world_scale, 0x3000);
    wr16(world_distance_first, 0x1800);
    wr16(world_distance_last, 0xFEFF);
    wr16(world_scratch_6, 0x0092);
    wr16(world_centre_screen_y, 0x00D0);
    wr16(world_ground_lines_level, 0x0092);
    wr16(world_ground_lines, 0x0092);
}

static void lower_by(u32 place, u16 step)
{
    wr16(world_scratch_1, step);
    wr16(place, (u16)(rd16(place) - rd16(world_scratch_1)));
}

static void raise_by(u32 place, u16 step)
{
    wr16(world_scratch_1, step);
    wr16(place, (u16)(rd16(place) + rd16(world_scratch_1)));
}

/* The ground takes as many lines as $62 says, but never more than the screen has. */
static void set_ground_lines(void)
{
    u16 lines = rd16(world_scratch_6);

    wr16(world_ground_lines_level, lines < LINES ? lines : LINES);
}

/* The scene has been shown: its mark goes off. */
static void scene_done(void)
{
    clear8(world_flags, CHANGE_SCENE);
}

/*
 * @routine EE:94D4 WorldAirshipLiftOff
 * WHAT IT DOES: The party on foot has gone on board: the airship starts its propellers, rises
 * straight up out of the picture, and the picture fades out.
 * HOW: Sets the sprite step at $CA and its numbers at $7E:B660 and on, then runs frames that move
 * and draw only the sprites. Once the airship's speed at $B662 has come to $03C0 the brightness is
 * to go to 0; the scene ends when it is there. The Japanese version leaves out the call that keeps
 * the water moving, so its sea stands still here.
 * WAITS: once a frame for $24.
 * Entry: the walking view on the screen. Exit: nothing.
 */
void WorldAirshipLiftOff(void)
{
    wr16(world_picture_routines, STEP_AIRSHIP_LIFTS);
    wr16(world_picture_records, 0x0078);
    wr16(world_picture_records + 2, 0x0100);
    wr16(world_picture_records + 4, 1);
    wr16(world_picture_records + 8, 0x000A);
    wr16(world_picture_records + 6, 0);
    wr16(world_picture_list + 8, 0);
    do {
        WorldPictureRoutinesRun();
        WorldPicturesDrawCut();
#if !JP
        WorldMoveSea();
#endif
        if (rd16(world_picture_records + 2) == 0x03C0) {
            wr8(world_brightness_wanted, 0);
        }
        wait_frame();
        step_light();
    } while (rd8(world_brightness) != 0);
}

/*
 * @routine EE:9543 WorldAirshipClimb
 * WHAT IT DOES: The start of a flight after the airship has lifted off: the view climbs from the
 * ground into the air while the airship, seen from behind, comes down into its place.
 * HOW: Starts with the view from the ground and goes through the 32 rows of the table at EE:98F1,
 * one a frame, taking each row's steps off the three numbers of the view at $8B, $8D and $8F and
 * off the ground's lines at $62; the last step also goes to $7D. The rows are small at both ends
 * and large in the middle, so the movement eases in and out.
 * WAITS: once a frame for $24.
 * Entry: the flight set up, picture dark. Exit: nothing; bit 4 of $11F6 cleared.
 */
void WorldAirshipClimb(void)
{
    u16 row;

    view_from_ground();
    wr16(world_picture_routines, STEP_AIRSHIP_ARRIVES);
    wr16(world_picture_records + 2, 0x0640);
    wr16(world_picture_records + 4, 1);
    wait_frame();
    for (row = 0; row != VIEW_ROWS * VIEW_ROW; row += VIEW_ROW) {
        draw_view();
        lower_by(world_scale, rd16(boarding_view_steps + row));
        lower_by(world_distance_first, rd16(boarding_view_steps + 2 + row));
        lower_by(world_distance_last, rd16(boarding_view_steps + 4 + row) & 0x00FF);
        lower_by(world_scratch_6, rd16(boarding_view_steps + 5 + row) & 0x00FF);
        set_ground_lines();
        raise_by(world_centre_screen_y, rd16(boarding_view_steps + 5 + row) & 0x00FF);
        wait_frame();
        step_light();
    }
    scene_done();
}

/*
 * @routine EE:9653 WorldAirshipDescend
 * WHAT IT DOES: The end of a flight: the view sinks to the ground, the airship rises out of the
 * picture, and the picture fades out.
 * HOW: The table of WorldAirshipClimb read from its last row to its first, its steps added; here
 * the step for $7D is the row's last byte. After the first row the view stays, and the offset
 * stands at $FFF9. The brightness is told to go to 0 when row 15 comes up, and the scene ends when
 * the picture is dark. Two sprites are put below the screen first. Bit 4 of $11F6 stays for the
 * walking view's half of the scene.
 * WAITS: once a frame for $24.
 * Entry: the flight's view on the screen. Exit: nothing.
 */
void WorldAirshipDescend(void)
{
    enum { FADE_ROW = 15 };
    u16 row;

    WorldSmallMapHide();
    WorldSmallMapMarksHide();
    view_from_air();
    wr16(world_picture_routines, STEP_AIRSHIP_LEAVES);
    wr16(world_picture_records, 0x0080);
    wr16(world_picture_records + 2, 0x0100);
    wr16(world_sprites + 9, LINES);
    wr16(world_sprites + 13, LINES);
    wait_frame_word();
    row = (VIEW_ROWS - 1) * VIEW_ROW;
    do {
        draw_view();
        if (!(row & 0x8000)) {
            raise_by(world_scale, rd16(boarding_view_steps + row));
            raise_by(world_distance_first, rd16(boarding_view_steps + 2 + row));
            raise_by(world_distance_last, rd16(boarding_view_steps + 4 + row) & 0x00FF);
            raise_by(world_scratch_6, rd16(boarding_view_steps + 5 + row) & 0x00FF);
            set_ground_lines();
            lower_by(world_centre_screen_y, rd16(boarding_view_steps + 6 + row) & 0x00FF);
            row -= VIEW_ROW;
        }
        wait_frame();
        step_light();
        if (row == FADE_ROW * VIEW_ROW) {
            wr8(world_brightness_wanted, 0);
        }
    } while (rd8(world_brightness) != 0);
}

/*
 * @routine EE:9776 WorldAirshipTouchDown
 * WHAT IT DOES: The start of walking after a flight: the airship comes down from above onto the
 * map, and the party is on foot.
 * HOW: The view from the ground, full brightness as the goal, and frames that work out the level
 * ground and move the sprites until the sprite step at $CA has made itself the walking one, 3.
 * WAITS: once a frame for $24.
 * Entry: the walking view set up, picture dark. Exit: nothing; bit 4 of $11F6 cleared.
 */
void WorldAirshipTouchDown(void)
{
    view_from_ground();
    wr16(world_picture_routines, STEP_AIRSHIP_LANDS);
    wr16(world_picture_records, 0xFDA0);
    wr16(world_picture_records + 2, 0x02C8);
    wr16(world_picture_records + 4, 1);
    wr8(world_brightness_wanted, 0x0F);
    wait_frame();
    do {
        WorldGroundMatrixLevel();
        WorldPictureRoutinesRun();
        WorldPicturesDrawCut();
        WorldMoveSea();
        wait_frame();
        step_light();
    } while (rd8(world_picture_routines) != STEP_WALKING);
    scene_done();
}

/*
 * @routine EE:97FE WorldChocoboLeaves
 * WHAT IT DOES: The party gets off its chocobo: the leader jumps down to the left, and the chocobo
 * runs away out of the picture.
 * HOW: The view from the air stays as it is; the sprite step at $CA moves leader and chocobo by the
 * numbers set here at $7E:B660 to $B66F and counts its frames at $B66C. At frame $3C the
 * brightness is told to go to 0. The scene ends when the step has made itself 11, whether the
 * picture is dark or not.
 * WAITS: once a frame for $24.
 * Entry: the chocobo's view on the screen. Exit: nothing; bit 4 of $11F6 cleared.
 */
void WorldChocoboLeaves(void)
{
    view_from_air();
    wr16(world_picture_routines, STEP_CHOCOBO_LEAVES);
    wr16(world_picture_records, 0x00B8);
    wr16(world_picture_records + 14, 0x8000);
    wr16(world_picture_records + 2, 0);
    wr16(world_picture_records + 4, 1);
    wr16(world_picture_records + 6, 0xFFFD);
    wr16(world_picture_records + 8, 0x00A8);
    wr16(world_picture_records + 10, 0x0078);
    wr16(world_picture_records + 12, 0);
    wr16(world_sprites + 9, LINES);
    wr16(world_sprites + 13, LINES);
    wait_frame_word();
    do {
        draw_view();
        wait_frame();
        step_light();
        if (rd8(world_picture_records + 12) == 0x3C) {
            wr8(world_brightness_wanted, 0);
        }
    } while (rd8(world_picture_routines) != STEP_CHOCOBO_GONE);
    scene_done();
}
