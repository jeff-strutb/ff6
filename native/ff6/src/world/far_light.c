/* far_light.c: a scene of the world map's scripts for The Day the World Fell (tools/convert/kefka_worldfall.py): what is
 * to be seen from the top of the wreckage. The land lies still under the evening sky; a thin line of light goes down a
 * very long way off, and after a while something glows on the edge of the world.
 */
#include "world/world_flight.h"
#include "world/world_ground.h"
#include "world/world_rides.h"

enum { HORIZON = 0x4E, WHERE = 150 };   /* its line, and the column in which the light comes down */

/* What happens when, in frames. */
enum { LIGHT_FALLS = 150, LIGHT_IS_DOWN = 174, LIGHT_THINS = 216, LIGHT_GONE = 228, GLOW_BEGINS = 420, GLOW_WHOLE = 600,
       GOES_DARK = 840, SCENE_ENDS = 904 };

typedef struct FarScene { u16 frame; } FarScene;

static WindowTable light_windows;

static void scene_begins(void)
{
    enum { SCENE_COLOURS_AT = 112, SKY_AT_REST = 0x1C };
    s32 *down;

    picture.off = true;
    for (unsigned i = 0; i < BEAM_SCENE_COLOURS; i++) {
        picture.colours[SCENE_COLOURS_AT + i] = beam_scene_colours[i];
    }
    WorldSendLayerGraphics(&(WorldArt){ beam_scene_tiles, BEAM_SCENE_TILES });
    /* Vector's towers stand in the middle of that sky, and Vector is no more: all of it is the plain sky at its edge. */
    for (unsigned y = 0; y < BEAM_SCENE_MAP; y++) {
        map_fill(&world_sky_map, 0, y, 2 * BEAM_SCENE_MAP, 1, beam_scene_map[y][0]);
        map_fill(&world_tall_sky_map, 0, y, 2 * BEAM_SCENE_MAP, 1, beam_scene_map[y][0]);
    }
    map_fill(&world_tall_sky_map, 0, BEAM_SCENE_MAP, 2 * BEAM_SCENE_MAP, BEAM_SCENE_MAP, beam_scene_map[0][0]);
    WorldSpriteRowsHide();
    down = picture_lines_tall(NSHVC_LINE_SCROLL_Y + LAYER_2);
    for (int line = LINES_FIRST; line <= LINES_LAST; line++) {
        down[line] = SKY_AT_REST + line + 1 > 0 ? SKY_AT_REST : -line - 1;
    }

    world_view.ground_lines_level = SCREEN_LINES - HORIZON;
    world_view.ground.scale = 0x3000;
    world_view.ground.distance_first = 0x1800;
    world_view.ground.distance_last = 0xFEFF;
    world_heading_set(180);
    world_flight.height = 0x3300;

    for (unsigned layer = LAYER_1; layer <= LAYER_SPRITES; layer++) {
        picture.window_use[layer] = 0;
    }
    picture.window_use[LAYER_BACKDROP] = NSHVC_WIN1;
    picture.sub = SHOW_2;
    picture.window_sub = 0;
    world_lines = LINES_BEAMS;
    world_brightness_wanted = 15;
}

/* The light is as thin as can be, and thinner before it goes. */
static void set_light(unsigned frame)
{
    enum { PALE = 27, FAINT = 9 };
    unsigned foot = frame >= LIGHT_IS_DOWN ? HORIZON : (frame - LIGHT_FALLS) * HORIZON / (LIGHT_IS_DOWN - LIGHT_FALLS);
    u8 bright = frame < LIGHT_THINS ? PALE : FAINT;
    s32 *light = picture_lines(NSHVC_LINE_FIXED);

    for (int line = LINES_FIRST; line <= LINES_LAST; line++) {
        if (line <= (int)foot) {
            window_line(&light_windows, line)[0] = (WindowEdges){ WHERE, WHERE + (frame < LIGHT_THINS) };
        }
    }
    for (int line = 0; line < SCREEN_LINES; line++) {
        light[line] = world_light(bright, bright, (u8)(bright * 3 / 4));
    }
}

/* Low and wide, for most of it is behind the edge; it is never still. */
static void set_glow(unsigned frame)
{
    enum { HIGH = 7, BELOW = 2, HALF_WIDTH = 15 };
    static const u8 flicker[8] = { 0, 2, 1, 3, 1, 2, 0, 1 };
    unsigned grown = frame < GLOW_WHOLE ? (frame - GLOW_BEGINS) * 64 / (GLOW_WHOLE - GLOW_BEGINS) : 64;
    s32 *light = picture_lines(NSHVC_LINE_FIXED);

    for (int up = -BELOW; up <= HIGH; up++) {
        int line = HORIZON - up, off = up > 0 ? up : -2 * up, high = 1 + HIGH * (int)grown / 64;
        int half = off < high ? HALF_WIDTH * (int)grown / 64 * (high * high - off * off) / (high * high) : -1;
        int bright = 8 + 18 * (int)grown / 64 * (HIGH + 1 - off) / (HIGH + 1) + flicker[frame / 5 % 8];

        if (half >= 0) {
            window_line(&light_windows, line)[0] = (WindowEdges){ (s16)(WHERE - half), (s16)(WHERE + half) };
        }
        light[line] = world_light((u8)(bright < 31 ? bright : 31), (u8)(bright * 3 / 8), (u8)(bright / 10));
    }
}

static void show_picture(unsigned frame)
{
    picture.mode = 1;
    picture.math_black = REGION_NEVER;
    picture.math_off = REGION_OUTSIDE;
    picture.math_with_sub = false;
    picture.math_subtract = false;
    picture.math_half = false;
    picture.math_layers = SHOW_1 | SHOW_2;
    WorldWindowsFill(&light_windows, (WindowEdges){ 255, 0 });
    if (frame >= LIGHT_FALLS && frame < LIGHT_GONE) {
        set_light(frame);
    } else if (frame >= GLOW_BEGINS) {
        set_glow(frame);
    }
    WorldWindowsShow(&light_windows);
    WorldGroundFromLine(HORIZON);
}

/* Command E1 of the world map's scripts, which none of the original's has. It leaves the picture dark. */
Flow WorldSceneFarLight(void)
{
    enum { START, FIRST, SHOWN };
    enum { FRAMES_A_STEP = 4 };
    FarScene *scene;
    FlowStep *step = FLOW_ENTER(scene);

    switch (step->at) {
    case START:
        scene_begins();
        scene->frame = 0;
        step->at = FIRST;
        return flow_wait();
    case SHOWN:
        WorldBrightnessStepNow();
        scene->frame++;
        if (scene->frame == SCENE_ENDS) {
            picture.off = true;
            picture_lines_off(NSHVC_LINE_SCROLL_Y + LAYER_2);
            return flow_done();
        }
        if (scene->frame > GOES_DARK) {
            world_brightness_wanted = (u8)((SCENE_ENDS - scene->frame) / FRAMES_A_STEP);
        }
        break;
    }

    show_picture(scene->frame);
    world_view.ground.lines = world_view.ground_lines_level;
    WorldGroundPerspective();
    WorldPictureRoutinesRun();
    WorldPicturesDrawMap();
    WorldGroundScrollLarge();
    step->at = SHOWN;
    return flow_wait();
}
