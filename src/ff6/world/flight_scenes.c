/* Three scenes of the world map's scripts in which something flies over the tilted ground. */
#include "ff6.h"

/* Picture off but at full light, interrupts and table channels off. */
static void screen_off(void)
{
    wr8(INIDISP, 0x8F);
    wr8(NMITIMEN, 0);
    wr8(HDMAEN, 0);
}

/* Until the screen is in its vertical blank. */
static void wait_vblank(void)
{
    do {
        (void)rd8(RDNMI);
    } while (!(rd8(HVBJOY) & 0x80));
}

/* Until the vertical blank interrupt has raised $24. */
static void wait_frame(void)
{
    while (rd8(world_frames_passed) == 0) {
    }
    wr8(world_frames_passed, 0);
}

/* The brightness goes one step nearer to where it should be. */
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
}

/* A view that fills the picture with ground, from high up. */
static void view_from_high(void)
{
    wr16(world_ground_lines_level, 0x00E0);
    wr16(world_ground_lines, 0x00E0);
    wr16(world_scale, 0x5370);
    wr16(world_distance_first, 0x22CD);
    wr16(world_distance_last, 0xFEFF);
}

/* No colour mathematics, the turned layer alone, and `object` as the first thing that moves. */
static void show_plain_ground(u8 object)
{
    wr8(TS, 0);
    wr8(TSW, 0);
    wr8(CGWSEL, 0);
    wr8(BG2VOFS, 0x30);
    wr8(BG2VOFS, 0);
    wr8(world_picture_routines, object);
    wr8(BGMODE, 7);
    set8(world_flight_off, 0x20);
    wait_vblank();
    wr8(NMITIMEN, 0x81);
    wait_frame();
}

static void set_screen_timer(void)
{
    wr16(VTIMEL, 0x0040);
    wr16(HTIMEL, 0x00DC);
}

/*
 * @routine EE:0B30 WorldSceneShakenFlight
 * WHAT IT DOES: A scene of the world map's scripts: the airship is shaken about while the ground
 * comes nearer and nearer, until the picture goes dark.
 * HOW: The ground's scale at the top of the picture starts at $8000 and shrinks by $42 a frame.
 * On even frames the heading goes a degree either way or stays, picked by the ROM's own bytes
 * from E0:0000 on; on odd ones it is shown a degree further on. The brightness is kept in
 * 1/256 steps at $B66A and moves by $40 a frame; when the scale would fall below $0300 its goal
 * becomes 0, and the scale shown is 0 from then on.
 * WAITS: for the vertical blank at the start, and once a frame for $24.
 * Entry: the airship as the first thing that moves. Exit: nothing.
 */
void WorldSceneShakenFlight(void)
{
    enum { ROUND = 0x168, SCALE_STEP = 0x42, SCALE_LEAST = 0x0300, LIGHT_STEP = 0x40 };
    u16 scale, frame, odd, heading, noise, light, goal;
    u8 shown;

    screen_off();
    wr8(TM, 0x01);
    wr8(TS, 0x01);
    wr16(world_picture_records, 0x8000);
    wr16(world_picture_records + 2, 0x5000);
    wr16(world_distance_last, 0xFEFF);
    wr16(world_ground_lines, 0x00E0);
    wr16(world_picture_records + 4, 0x0000);
    wr16(world_picture_records + 6, 0x0000);
    wr16(world_picture_records + 8, 0x0002);
    wr16(world_picture_records + 10, 0x0100);
    wr16(world_picture_records + 12, 0x0F00);
    wr16(world_centre_screen_y, 0x0100);
    wait_vblank();
    wr8(NMITIMEN, 0xB1);
    wr8(BGMODE, 7);
    wait_frame();

    do {
        wr16(world_speed, 0x0380);
        scale = (u16)(rd16(world_picture_records) - SCALE_STEP);
        if (scale < SCALE_LEAST) {
            scale = 0;
            wr16(world_picture_records + 12, 0);
        } else {
            wr16(world_picture_records, scale);
        }
        wr16(world_scale, scale);
        wr16(world_distance_first, rd16(world_picture_records + 2));

        frame = rd16(world_picture_records + 6);
        odd = frame & 1;
        wr16(world_scratch_1, odd);
        if (odd) {
            heading = rd16(world_picture_records + 4);
        } else {
            noise = rd16(flight_shake_noise + frame) & 3;
            if (noise == 3) {
                noise = 2;
            }
            heading = (u16)(noise - 1 + rd16(world_picture_records + 4));
            if (heading & 0x8000) {
                heading += ROUND;
            } else if (heading >= ROUND) {
                heading -= ROUND;
            }
            wr16(world_picture_records + 4, heading);
        }
        heading = (u16)(heading + rd16(world_scratch_1));
        if (heading >= ROUND) {
            heading -= ROUND;
        }
        wr16(world_heading, heading);
        wr16(world_picture_records + 6, (u16)(frame + 1));

        WorldGroundPerspective();
        WorldGroundScrollLarge();
        WorldMoveAhead();
        WorldMoveSea();
        wait_frame();

        light = rd16(world_picture_records + 10);
        goal = rd16(world_picture_records + 12);
        if (light > goal) {
            light -= LIGHT_STEP;
        } else if (light < goal) {
            light += LIGHT_STEP;
        }
        wr16(world_picture_records + 10, light);
        shown = HI(light);
        if (shown == 0) {
            shown = 0x80;
        }
        wr8(INIDISP, shown);
    } while (shown != 0x80);

    wr8(HDMAEN, 0);
    wr8(world_brightness_wanted, 0x0F);
    wr8(world_brightness, 0);
}

/*
 * @routine EE:0C71 WorldSceneFlightCrosses
 * WHAT IT DOES: A scene of the world map's scripts: the moving thing number $0E crosses the
 * picture over the ground, seen from high up; then it goes dark.
 * HOW: Two of the sprites' palettes are put where the thing looks for them. The view is set once
 * and does not change. Each frame moves the thing, the sprites, the ground under it and the next
 * strip of map. When its place across, in $B651, is below $60 the brightness goes down to 0.
 * WAITS: for the vertical blank at the start, and once a frame for $24.
 * Entry: the world map's memory. Exit: nothing.
 */
void WorldSceneFlightCrosses(void)
{
    enum { CROSSING = 0x0E, FAR_ENOUGH = 0x6000 };
    u16 i;

    screen_off();
    WorldSpriteRowsHide();
    for (i = 0; i != 0x20; i += 2) {
        wr16(world_sprite_colors + 64 + i, rd16(world_sprite_colors + 192 + i));
    }
    for (i = 0; i != 0x20; i += 4) {
        wr16(world_sprite_colors + 32 + i, rd16(world_sprite_colors + i));
        wr16(world_sprite_colors + 34 + i, rd16(world_sprite_colors + 2 + i));
    }
    view_from_high();
    WorldGroundPerspective();
    wr16(world_speed, 0x0400);
    show_plain_ground(CROSSING);

    do {
        set_screen_timer();
        WorldPictureRoutinesRun();
        WorldPicturesDrawCut();
        WorldMoveSea();
        WorldMoveAhead();
        WorldGroundScrollLarge();
        if (rd16(world_picture_work) < FAR_ENOUGH) {
            wr8(world_brightness_wanted, 0);
        }
        wait_frame();
        step_light();
    } while (rd8(world_brightness) != 0);

    wr8(HDMAEN, 0);
}

/*
 * @routine EE:0DBC WorldSceneFarFlight
 * WHAT IT DOES: The flight seen from afar, asked for by an event or by a world script: the moving
 * thing number $17 crosses the picture over the ground; then it goes dark.
 * HOW: Sets everything up by itself, channels, sprites, view and a shade that fades downwards,
 * as nothing of the world map need be running. The ground has its own heading of $64 degrees at
 * $75, which bit 5 of $1E chooses. When the thing's place across, in $B651, is below $38 the
 * brightness goes down to 0. At the end the low work RAM of the field comes back.
 * WAITS: for the vertical blank at the start, and once a frame for $24.
 * Entry: the scene's map and pictures loaded. Exit: nothing.
 */
void WorldSceneFarFlight(void)
{
    enum { CROSSING = 0x17, FAR_ENOUGH = 0x3800 };

    screen_off();
    WorldSetUpChannelsRide();
    WorldSpritesInit();
    WorldSpriteSizesFlight();
    WorldSpritePicturesLoad();
    WorldPicturesClear();
    wr16(world_row_to_send, 0x8000);
    wr16(world_column_to_send, 0x8000);
    wr16(world_heading, 0);
    view_from_high();
    WorldGroundPerspective();
    wr16(world_ground_heading, 0x0064);
    wr16(world_speed, 0x0400);
    WorldShadeTableBuild();
    set16(world_scene_flags, 0x0001);
    wr8(world_brightness_wanted, 0x0F);
    wr8(world_brightness, 0);
    wr8(W12SEL, 0);
    show_plain_ground(CROSSING);

    do {
        set_screen_timer();
        WorldPictureRoutinesRun();
        WorldPicturesDrawCut();
        WorldMoveAhead();
        if (rd16(world_picture_work) < FAR_ENOUGH) {
            wr8(world_brightness_wanted, 0);
        }
        wait_frame();
        step_light();
    } while (rd8(world_brightness) != 0);

    screen_off();
    WorldFieldStateBack();
}
