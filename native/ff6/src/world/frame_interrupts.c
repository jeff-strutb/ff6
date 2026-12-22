/* What the world map shows in each frame, and where on the screen the sky ends and the ground begins. */
#include "field/field.h"
#include "menu/menu.h"
#include "system/system.h"
#include "world/world_flight.h"
#include "world/world_ground.h"

#include <string.h>

/* The leader's picture in his present pose, among the sprites' tiles. */
static void show_leader(void)
{
    FieldDoorLeaderPicture(world_leader_pose, &world_sprite_tiles, WORLD_LEADER_TILE);
}

/* The sprites; and all of a wide picture is shown, but of the original's screen all but 8 dots at each side. */
static void show_sprites(void)
{
    enum { CUT_OFF = 8 };

    picture.window[0] = (nshvc_window){ CUT_OFF, SCREEN_WIDTH - 1 - CUT_OFF };
    if (view.margin != 0) {
        picture.window[0] = (nshvc_window){ PICTURE_LEFT, PICTURE_RIGHT };
    }
    memcpy(picture.sprites, world_sprites, sizeof picture.sprites);
    picture.side_sprites = world_side_haze;
    picture.side_sprite_count = world_side_haze_count;
}

/* The turned layer with the dot (x, y) of the map at the place of the screen where the view's centre lies, and turned
   about it by each line's matrix. */
static void show_ground(s32 x, s32 y)
{
    s32 *a = picture_lines(NSHVC_LINE_M7_A), *b = picture_lines(NSHVC_LINE_M7_B);
    s32 *c = picture_lines(NSHVC_LINE_M7_C), *d = picture_lines(NSHVC_LINE_M7_D);

    picture.mode7.centre_x = (s16)x;
    picture.mode7.centre_y = (s16)y;
    picture.mode7.scroll_x = (s16)(x - world_centre_screen_x);
    picture.mode7.scroll_y = (s16)(y - world_view.centre_y);
    for (unsigned line = 0; line < SCREEN_LINES; line++) {
        a[line] = world_matrix[line].a;
        b[line] = world_matrix[line].b;
        c[line] = world_matrix[line].c;
        d[line] = world_matrix[line].d;
    }
}

/* From a vehicle the view is centred on the place itself. */
static void show_vehicle_view(void)
{
    show_ground(world_place_dot_x(), world_place_dot_y());
}

/* On foot it is centred on the middle of the party's square, and a little above it. */
static void show_walking_view(void)
{
    show_ground(world_place_dot_x() + 8, world_place_dot_y() - 2);
}

static void show_brightness(void)
{
    picture.brightness = world_brightness;
    picture.off = world_brightness == 0;
}

/*
 * @routine EE:A509 WorldVehicleVblank
 * WHAT IT DOES: The world map's frame work while a vehicle is ridden: shows the frame that was made ready.
 */
void WorldVehicleVblank(void)
{
    MenuDoorPlayTime();
    show_leader();
    ground_lay_seen();
    show_vehicle_view();
    show_sprites();
    show_brightness();
}

/*
 * @routine EE:A728 WorldWalkVblank
 * WHAT IT DOES: The world map's frame work while the party is on foot. Once a battle is met only the view goes on.
 */
void WorldWalkVblank(void)
{
    MenuDoorPlayTime();
    show_walking_view();
    if (!world_requests.battle_met) {
        show_leader();
        ground_lay_seen();
        show_sprites();
        show_brightness();
    }
}

/*
 * @routine EE:AB4D WorldPlainVblank
 * WHAT IT DOES: The frame work of a scene seen from a vehicle in which the map and the figures' pictures stay as they
 * are: the view, the sprites and the brightness.
 */
void WorldPlainVblank(void)
{
    show_vehicle_view();
    show_sprites();
    show_brightness();
}

/*
 * @routine EE:A6B7 WorldVehicleLine
 * @routine EE:A6CF WorldTwoLines
 * @routine EE:A707 WorldLineWithColourSums
 * WHAT IT DOES: Has the ground shown from `line` of the screen on, and above it the sky.
 * HOW: The lines of the ground are the turned layer's; those above keep the picture's own mode and mathematics. What
 * the ground changes in the mathematics is the choice of world_lines. For a chocobo it is changed further down, where
 * the ground is near, and the horizon always lies above that. A ground that would begin above the screen fills it.
 */
void WorldGroundFromLine(int line)
{
    enum { NEAR_GROUND = 0x9C };
    s32 *mode = picture_lines(NSHVC_LINE_MODE);

    if (line < 0) {
        line = 0;
    }
    for (int i = 0; i < SCREEN_LINES; i++) {
        mode[i] = i < line ? picture.mode : 7;
    }

    picture_lines_off(NSHVC_LINE_HALF);
    picture_lines_off(NSHVC_LINE_SUBTRACT);
    picture_lines_off(NSHVC_LINE_BLEND_LAYERS);
    picture_lines_off(NSHVC_LINE_PREVENT);
    if (world_lines == LINES_CHOCOBO) {
        s32 *half = picture_lines(NSHVC_LINE_HALF);
        s32 *layers = picture_lines(NSHVC_LINE_BLEND_LAYERS);

        for (unsigned i = NEAR_GROUND; i < SCREEN_LINES; i++) {
            half[i] = true;
            layers[i] = SHOW_1 | SHOW_2 | SHOW_BACKDROP;
        }
    } else if (world_lines == LINES_BEAMS) {
        s32 *subtract = picture_lines(NSHVC_LINE_SUBTRACT);
        s32 *layers = picture_lines(NSHVC_LINE_BLEND_LAYERS);
        s32 *prevent = picture_lines(NSHVC_LINE_PREVENT);

        for (int i = line; i < SCREEN_LINES; i++) {
            subtract[i] = true;
            layers[i] = SHOW_1 | SHOW_2 | SHOW_BACKDROP;
            prevent[i] = REGION_NEVER;
        }
    }
}

void WorldScreenOff(void)
{
    picture.off = true;
    picture_lines_off_all();
    system_frame_work(NULL);
}
