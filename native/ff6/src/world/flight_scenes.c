/* Three scenes of the world map's scripts in which something flies over the tilted ground. */
#include <string.h>

#include "system/system.h"
#include "world/world_flight.h"
#include "world/world_ground.h"

/* The screen goes black, and the frame work rests for the frame in which it stays so. */
static const FrameWork *screen_off(void)
{
    picture.off = true;
    return system_frame_work(NULL);
}

/* A view that fills the picture with ground, from high up. */
static void view_from_high(void)
{
    world_view.ground_lines_level = SCREEN_LINES;
    world_view.ground = (WorldGroundView){
        .lines = SCREEN_LINES, .scale = 0x5370, .distance_first = 0x22CD, .distance_last = 0xFEFF
    };
}

/* Far over the screen, where the ground of that view would come to its horizon, there is a pale sky. */
static void show_sky_above(void)
{
    enum { HORIZON = -26, PALE = 23 | 27 << 5 | 31 << 10 };
    s32 *ground = picture_lines_tall(NSHVC_LINE_MAIN + LAYER_1);
    s32 *layers = picture_lines_tall(NSHVC_LINE_BLEND_LAYERS);
    s32 *colour = picture_lines_tall(NSHVC_LINE_FIXED);

    for (int line = LINES_FIRST; line < HORIZON; line++) {
        ground[line] = 0;
        layers[line] = SHOW_BACKDROP;
        colour[line] = PALE;
    }
}

static void hide_sky_above(void)
{
    picture_lines_off(NSHVC_LINE_MAIN + LAYER_1);
    picture_lines_off(NSHVC_LINE_BLEND_LAYERS);
    picture_lines_off(NSHVC_LINE_FIXED);
}

/* The ground on every line, whatever stood above the horizon before, and nothing of the other screen added to it. What
   flies is moved by `routine`, and the ground goes by along its own heading. */
static void show_plain_ground(WorldPictureRoutine routine)
{
    static const nshvc_line_field fields[] = {
        NSHVC_LINE_MODE, NSHVC_LINE_HALF, NSHVC_LINE_SUBTRACT, NSHVC_LINE_BLEND_LAYERS, NSHVC_LINE_PREVENT
    };

    picture.mode = 7;
    for (unsigned i = 0; i < COUNT(fields); i++) {
        picture_lines_off(fields[i]);
    }
    picture.sub = 0;
    picture.window_sub = 0;
    picture.math_with_sub = false;
    picture.math_black = REGION_NEVER;
    picture.math_off = REGION_NEVER;
    world_picture_routine = routine;
    world_flight.off |= FLIGHT_GROUND_HEADING;
}

/*
 * @routine EE:0B30 WorldSceneShakenFlight
 * WHAT IT DOES: A scene of the world map's scripts: the airship is shaken about while the ground comes nearer and
 * nearer, until the picture goes dark.
 * HOW: The ground's scale shrinks a little each frame. On even frames the heading goes a degree either way or stays,
 * by chance; on odd ones it is shown a degree further on. The brightness has steps of its own, a quarter as large as
 * other scenes'. When the scale has come to its least it stays there, and the picture darkens.
 */
Flow WorldSceneShakenFlight(void)
{
    enum { START, BLACK, FRAME, SEEN };
    enum { SPEED = 0x380, SCALE_FIRST = 0x8000, SCALE_STEP = 0x42, SCALE_LEAST = 0x300 };
    enum { LIGHT = 256, LIGHT_STEP = LIGHT / 4 };
    struct {
        const FrameWork *frame_work;
        u16 scale;
        u16 frame;
        u16 heading;                    /* that the shaking goes from */
        u16 light, light_wanted;        /* the brightness, in 256ths of a step */
    } *k;
    FlowStep *step = FLOW_ENTER(k);

    switch (step->at) {
    case START:
        k->frame_work = screen_off();
        picture.main = SHOW_1;
        picture.sub = SHOW_1;
        k->scale = SCALE_FIRST;
        k->light = LIGHT;
        k->light_wanted = WORLD_FULL_LIGHT * LIGHT;
        world_view.ground = (WorldGroundView){
            .lines = SCREEN_LINES, .scale = world_view.ground.scale, .distance_first = 0x5000, .distance_last = 0xFEFF
        };
        world_view.centre_y = 0x100;
        step->at = BLACK;
        return flow_wait();
    case BLACK:
        system_frame_work(k->frame_work);
        WorldGroundFromLine(0);
        step->at = FRAME;
        return flow_wait();
    case SEEN:
        if (k->light > k->light_wanted) {
            k->light -= LIGHT_STEP;
        } else if (k->light < k->light_wanted) {
            k->light += LIGHT_STEP;
        }
        picture.brightness = (u8)(k->light / LIGHT);
        picture.off = picture.brightness == 0;
        if (picture.off) {
            world_brightness_wanted = WORLD_FULL_LIGHT;
            world_brightness = 0;
            return flow_done();
        }
        break;
    }

    world_flight.speed = SPEED;
    if (k->scale - SCALE_STEP < SCALE_LEAST) {
        k->light_wanted = 0;
    } else {
        k->scale -= SCALE_STEP;
    }
    world_view.ground.scale = k->scale;

    if (k->frame % 2 == 0) {
        k->heading = (u16)((k->heading + WORLD_WHOLE_TURN + flight_shakes[k->frame / 2]) % WORLD_WHOLE_TURN);
        world_heading_set(k->heading);
    } else {
        world_heading_set((u16)((k->heading + 1) % WORLD_WHOLE_TURN));
    }
    k->frame++;

    WorldGroundPerspective();
    WorldGroundScrollLarge();
    WorldMoveAhead();
    WorldMoveSea();
    step->at = SEEN;
    return flow_wait();
}

/* What the two flights across the picture have in common: the frames until it is dark. It darkens once what flies has
   come to `darkens_at` on its way to the left. */
static Flow fly_across(s32 darkens_at, bool new_ground)
{
    enum { FRAME, SEEN };
    FlowStep *step = FLOW_ENTER_PLAIN();

    if (step->at == SEEN) {
        WorldBrightnessStep();
        if (world_brightness == 0) {
            return flow_done();
        }
    }
    WorldPictureRoutinesRun();
    WorldPicturesDrawCut();
    if (new_ground) {
        WorldMoveSea();
    }
    WorldMoveAhead();
    if (new_ground) {
        WorldGroundScrollLarge();
    }
    if (world_far_airship.x < darkens_at) {
        world_brightness_wanted = 0;
    }
    step->at = SEEN;
    return flow_wait();
}

/*
 * @routine EE:0C71 WorldSceneFlightCrosses
 * WHAT IT DOES: A scene of the world map's scripts: the airship climbs out of its spray and crosses the picture over
 * the ground, seen from high up; then it goes dark.
 * HOW: Two of the sprites' palettes are put where its pictures look for them. The view is set once and does not
 * change; the ground goes by under it.
 */
Flow WorldSceneFlightCrosses(void)
{
    enum { START, BLACK, FLIES };
    enum { PALETTE = 16, DARKENS_AT = 0x60 * 256 };
    struct { const FrameWork *frame_work; } *k;
    FlowStep *step = FLOW_ENTER(k);

    switch (step->at) {
    case START: {
        u16 *sprites = &picture.colours[WORLD_SPRITE_COLOURS];

        k->frame_work = screen_off();
        WorldSpriteRowsHide();
        memcpy(&sprites[2 * PALETTE], &sprites[6 * PALETTE], PALETTE * sizeof *sprites);
        memcpy(&sprites[1 * PALETTE], &sprites[0], PALETTE * sizeof *sprites);
        view_from_high();
        WorldGroundPerspective();
        world_flight.speed = 0x400;
        show_plain_ground(WORLD_PICTURE_SPRAY_START);
        show_sky_above();
        step->at = BLACK;
        return flow_wait();
    }
    case BLACK:
        system_frame_work(k->frame_work);
        step->at = FLIES;
        return flow_wait();
    }
    if (fly_across(DARKENS_AT, true) == FLOW_WAITS) {
        return FLOW_WAITS;
    }
    hide_sky_above();
    return flow_done();
}

/*
 * @routine EE:0DBC WorldSceneFarFlight
 * WHAT IT DOES: The flight seen from afar, asked for by an event or by a world script: the airship crosses the
 * picture over the ground; then it goes dark.
 * HOW: Sets everything up by itself, sprites, view and a shade that fades downwards, as nothing of the world map need
 * be running. The ground goes by along a heading of its own.
 */
Flow WorldSceneFarFlight(void)
{
    enum { START, BLACK, FLIES };
    enum { GROUND_HEADING = 100, DARKENS_AT = 0x38 * 256 };
    struct { const FrameWork *frame_work; } *k;
    FlowStep *step = FLOW_ENTER(k);

    switch (step->at) {
    case START:
        k->frame_work = screen_off();
        WorldSpritesInit();
        WorldSpriteSizesFlight();
        WorldPicturesClear();
        world_heading_set(0);
        view_from_high();
        WorldGroundPerspective();
        world_ground_heading = GROUND_HEADING;
        world_flight.speed = 0x400;
        WorldShadeTableBuild();
        world_brightness_wanted = WORLD_FULL_LIGHT;
        world_brightness = 0;
        picture.window_use[LAYER_1] = 0;
        picture.window_use[LAYER_2] = 0;
        show_plain_ground(WORLD_PICTURE_AIRSHIP_AWAY_START);
        show_sky_above();
        step->at = BLACK;
        return flow_wait();
    case BLACK:
        system_frame_work(k->frame_work);
        step->at = FLIES;
        return flow_wait();
    }
    if (fly_across(DARKENS_AT, false) == FLOW_WAITS) {
        return FLOW_WAITS;
    }
    hide_sky_above();
    WorldScreenOff();
    return flow_done();
}
