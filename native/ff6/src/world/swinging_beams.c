/* A scene of the world map's scripts: four beams of light swing to and fro over the ground. */
#include "world/world_flight.h"
#include "world/world_ground.h"
#include "world/world_rides.h"

enum { BEAMS = 4, HORIZON = 0x4E };

/* How a beam swings, and where it meets the horizon: its first and last column there. */
static const struct SwingingBeam {
    u16 angle;                          /* degrees at the start */
    u8 middle;                          /* of the swing, across */
    u8 pace;                            /* degrees a time */
    u8 half_width;                      /* at the top */
    u8 foot_left, foot_right;
} swinging_beams[BEAMS] = {
    { 0, 100, 3, 7, 0x65, 0x67 },
    { 30, 140, 2, 7, 0x8A, 0x8C },
    { 40, 160, 4, 4, 0x9A, 0x9B },
    { 25, 110, 2, 3, 0x70, 0x71 }
};

typedef struct SwingingScene {
    u16 frames_left;
    s16 sky;                            /* how far down the sky is scrolled, in 256ths of a line */
    u8 beam;                            /* the one drawn last */
    u16 angle[BEAMS];
    WindowEdges top[BEAMS];             /* where the beam's top is across when it is next drawn */
} SwingingScene;

static WindowTable swinging_windows;

/* The light that goes with the picture line by line: dark above the horizon, strongest on it, and fading downwards. */
static void build_glow(void)
{
    enum { RED = 0x0700, RED_FADES = 0x07, OTHERS = 0x0A00, OTHERS_FADE = 0x0A };
    s32 *light = picture_lines(NSHVC_LINE_FIXED);

    for (int line = HORIZON; line < SCREEN_LINES; line++) {
        int below = line - HORIZON + 1;
        u8 red = (u8)((RED - RED_FADES * below) >> 8);
        u8 others = (u8)((OTHERS - OTHERS_FADE * below) >> 8);

        light[line] = world_light(red, others, others);
    }
    for (int line = 0; line < HORIZON; line++) {
        light[line] = 0;
    }
    picture_shade_smooth(HORIZON, SCREEN_LINES);
}

/* The top of a beam at the present place in its swing, 31 dots to either side at most. */
static WindowEdges beam_top(const struct SwingingBeam *beam, u16 angle)
{
    enum { HALF_TURN = WORLD_WHOLE_TURN / 2 };
    int off = world_sine_table[angle % HALF_TURN] >> 3;
    int middle = beam->middle + (angle < HALF_TURN ? off : -off);

    return (WindowEdges){ (u8)(middle - beam->half_width), (u8)(middle + beam->half_width) };
}

static void scene_begins(SwingingScene *scene)
{
    enum { FRAMES = 0x0980, SCENE_COLOURS_AT = 112 };

    picture.off = true;
    for (unsigned i = 0; i < BEAM_SCENE_COLOURS; i++) {
        picture.colours[SCENE_COLOURS_AT + i] = beam_scene_colours[i];
    }
    WorldSendLayerGraphics(&(WorldArt){ beam_scene_tiles, BEAM_SCENE_TILES });
    for (unsigned y = 0; y < BEAM_SCENE_MAP; y++) {
        for (unsigned x = 0; x < BEAM_SCENE_MAP; x++) {
            Cell cell = beam_scene_map[y][x];

            map_put(&world_sky_map, x, y, cell);
            map_put(&world_tall_sky_map, x, y, cell);
            cell.hflip = !cell.hflip;           /* beside the original's screen it goes on as in a mirror */
            map_put(&world_sky_map, 2 * BEAM_SCENE_MAP - 1 - x, y, cell);
            map_put(&world_tall_sky_map, 2 * BEAM_SCENE_MAP - 1 - x, y, cell);
        }
    }
    map_fill(&world_tall_sky_map, 0, BEAM_SCENE_MAP, 2 * BEAM_SCENE_MAP, BEAM_SCENE_MAP, beam_scene_map[0][0]);
    WorldSpriteRowsHide();
    build_glow();
    WorldWindowsFill(&swinging_windows, (WindowEdges){ 255, 0 });
    WorldWindowsShow(&swinging_windows);

    world_view.ground_lines_level = SCREEN_LINES - HORIZON;
    world_view.ground.scale = 0x3000;
    world_view.ground.distance_first = 0x1800;
    world_view.ground.distance_last = 0xFEFF;
    world_heading_set(180);
    world_flight.height = 0x3300;

    scene->frames_left = FRAMES;
    scene->sky = -0x1000;
    for (unsigned i = 0; i < BEAMS; i++) {
        scene->angle[i] = swinging_beams[i].angle;
        scene->top[i] = beam_top(&swinging_beams[i], scene->angle[i]);
    }

    for (unsigned layer = LAYER_1; layer <= LAYER_SPRITES; layer++) {
        picture.window_use[layer] = 0;
    }
    picture.window_use[LAYER_BACKDROP] = NSHVC_WIN1 | NSHVC_WIN2;
    picture.sub = SHOW_2;
    picture.window_sub = 0;
    world_lines = LINES_BEAMS;
}

/* Above the horizon the sky, brighter inside the beams; from there on the turned ground. Over the sky's first row that
   row goes on. */
static void show_sky_and_ground(SwingingScene *scene)
{
    enum { SKY_RISES = 7, SKY_TOP = 0x3000 };
    s32 *down = picture_lines_tall(NSHVC_LINE_SCROLL_Y + LAYER_2);

    picture.mode = 1;
    picture.math_black = REGION_NEVER;
    picture.math_off = REGION_OUTSIDE;
    picture.math_with_sub = true;
    picture.math_subtract = false;
    picture.math_half = false;
    picture.math_layers = SHOW_1 | SHOW_2;
    for (int line = LINES_FIRST; line <= LINES_LAST; line++) {
        s32 scroll = scene->sky >> 8;

        down[line] = scroll + line + 1 > 0 ? scroll : -line - 1;
    }
    if (scene->sky + SKY_RISES < SKY_TOP) {
        scene->sky += SKY_RISES;
    }
    WorldGroundFromLine(HORIZON);
}

/* The view goes forward over the ground. */
static void move_view(void)
{
    enum { PACE = 0x60 };

    world_view.ground.lines = world_view.ground_lines_level;
    world_place_y = (world_place_y + PACE) % WORLD_ROUND;
}

static void draw_beam(const SwingingScene *scene)
{
    const struct SwingingBeam *beam = &swinging_beams[scene->beam];
    WindowEdges top = scene->top[scene->beam];
    unsigned window = scene->beam % 2;

    WorldWindowLineDraw(&swinging_windows, window, EDGE_LEFT, (WindowPoint){ top.left, 0 },
                        (WindowPoint){ beam->foot_left, HORIZON });
    WorldWindowLineDraw(&swinging_windows, window, EDGE_RIGHT, (WindowPoint){ top.right, 0 },
                        (WindowPoint){ beam->foot_right, HORIZON });
    WorldWindowsShow(&swinging_windows);
}

/* Moves the top of a beam along its swing. */
static void swing_beam(SwingingScene *scene)
{
    const struct SwingingBeam *beam = &swinging_beams[scene->beam];
    u16 angle = (u16)((scene->angle[scene->beam] + beam->pace) % WORLD_WHOLE_TURN);

    scene->angle[scene->beam] = angle;
    scene->top[scene->beam] = beam_top(beam, angle);
}

/*
 * @routine EE:07C3 WorldSceneSwingingBeams
 * WHAT IT DOES: A scene of the world map's scripts: the view goes forward over the ground while four beams of light
 * swing from the top of the picture, and at the end it goes dark.
 * HOW: Each frame lifts the sky until it stands, moves the ground, and draws one of the four beams anew, as two
 * slanting edges of a window: the first and the third have the first window, the others the second, so two are seen
 * at a time and all four flicker. In the last 128 frames the brightness follows their count down.
 */
Flow WorldSceneSwingingBeams(void)
{
    enum { START, FIRST, SHOWN };
    enum { LAST_FRAMES = 0x80, FRAMES_A_STEP = 16 };
    SwingingScene *scene;
    FlowStep *step = FLOW_ENTER(scene);

    switch (step->at) {
    case START:
        scene_begins(scene);
        step->at = FIRST;
        return flow_wait();
    case SHOWN:
        WorldBrightnessStepNow();
        scene->frames_left--;
        if (scene->frames_left == 0) {
            picture.off = true;
            picture_lines_off(NSHVC_LINE_SCROLL_Y + LAYER_2);
            return flow_done();
        }
        if (scene->frames_left < LAST_FRAMES) {
            world_brightness_wanted = (u8)(scene->frames_left / FRAMES_A_STEP);
        }
        break;
    }

    show_sky_and_ground(scene);
    move_view();
    WorldGroundPerspective();
    WorldPictureRoutinesRun();
    WorldPicturesDrawMap();
    WorldGroundScrollLarge();
    scene->beam = (scene->beam + 1) % BEAMS;
    draw_beam(scene);
    swing_beam(scene);
    step->at = SHOWN;
    return flow_wait();
}
