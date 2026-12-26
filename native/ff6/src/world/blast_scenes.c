/* Two scenes of the world map's scripts with light that is cut out by the windows: a ray that strikes the ground, and
   discs that grow. */
#include "sound/sound.h"
#include "world/world_flight.h"
#include "world/world_ground.h"
#include "world/world_rides.h"

/* The discs are drawn into it in one turn and shown in the next. */
static WindowTable light_windows;
static const WindowEdges NO_WINDOW = { 255, 0 };

/* The ground alone, seen straight from above, and `light` added to it inside the two windows. */
static void show_ground_with_windows(u16 light)
{
    world_view.ground_lines_level = SCREEN_LINES;
    world_view.ground = (WorldGroundView){ .lines = SCREEN_LINES, .scale = 0x7000, .distance_first = 0x3000,
                                           .distance_last = 0xFFFF };
    WorldGroundPerspective();
    for (unsigned layer = LAYER_1; layer <= LAYER_SPRITES; layer++) {
        picture.window_use[layer] = 0;
    }
    picture.window_use[LAYER_BACKDROP] = NSHVC_WIN1 | NSHVC_WIN2;
    picture.sub = 0;
    picture.window_sub = 0;
    picture.math_black = REGION_NEVER;
    picture.math_off = REGION_OUTSIDE;
    picture.math_with_sub = false;
    picture.fixed_colour = light;
    WorldGroundFromLine(0);
}

/* The ray is the space between two slanting edges: a point far off and a stretch of the ground. In 256ths of a dot. */
typedef struct Ray {
    u16 top_x, top_y, foot_x;
    u16 foot_width;
    u16 top_height;                     /* how far below the left edge's upper end the right one's is */
    s32 beside;                         /* how far right of its place it still is, coming in at a wide picture's side */
} Ray;

static void ray_draws(Ray *ray)
{
    enum { GROUND = 0xDF, SWEEP = 0x0FF0, SWEEP_END = 0x2000 };
    WindowPoint top, foot;

    if (ray->beside > 0) {
        ray->beside = ray->beside > SWEEP ? ray->beside - SWEEP : 0;
    } else if (ray->top_x - SWEEP >= SWEEP_END) {
        ray->top_x -= SWEEP;
        ray->top_y -= 0x0A00;
        ray->foot_x -= 0x0C80;
    }
    top = (WindowPoint){ (ray->top_x + ray->beside) >> 8, ray->top_y >> 8 };
    foot = (WindowPoint){ (ray->foot_x + ray->beside) >> 8, GROUND };
    WorldWindowLineDraw(&light_windows, 0, EDGE_LEFT, top, foot);
    top.y += ray->top_height >> 8;
    foot.x += ray->foot_width >> 8;
    WorldWindowLineDraw(&light_windows, 0, EDGE_RIGHT, top, foot);
    WorldWindowsShow(&light_windows);
}

/* Once the ray is near it narrows at the foot, and then widens at the far end. True when it is done. */
static bool ray_changes(Ray *ray)
{
    enum { NEAR = 0x8800, NARROWS = 0x0020, WIDENS = 0x0200, WIDEST = 0x4000 };

    if (ray->top_x >= NEAR) {
        return false;
    }
    if (ray->foot_width != 0) {
        ray->foot_width -= NARROWS;
        return false;
    }
    ray->top_height += WIDENS;
    return ray->top_height == WIDEST;
}

/* The row comes from the right, where the original's screen ended. In a wide picture it begins one blast sooner, by the
   distance between the first two. A further one would be below the picture. */
static const Blast blast_before = { .x = 292, .y = 224, .radius = 0x100, .growth = 0x200, .limit = 0x2200, .wait = 1 };
enum { BLASTS_SHOWN = BLASTS + 1 };

/* A turn of the row of blasts. They take the two windows by turns, so that on a line a later one covers an earlier
   one of its window. True when all of them have grown as far as they do. */
static bool blasts_grow(Blast blasts[BLASTS_SHOWN])
{
    bool grown = true;

    WorldGroundFromLine(0);
    WorldWindowsShow(&light_windows);
    WorldWindowsFill(&light_windows, NO_WINDOW);
    for (unsigned i = 0; i < BLASTS_SHOWN; i++) {
        Blast *blast = &blasts[i];

        if (blast->wait != 0) {
            blast->wait--;
            grown = false;
            continue;
        }
        if (blast->radius + blast->growth < blast->limit) {
            blast->radius += blast->growth;
            grown = false;
        }
        WorldCircleWidths(blast->radius);
        WorldCircleWindow(&light_windows, i % 2, blast->x, blast->y, blast->radius >> 8);
    }
    return grown;
}

/*
 * @routine EE:0EAB WorldSceneRayAndBlasts
 * WHAT IT DOES: A scene of the world map's scripts: a ray of light strikes down on the ground, and then a row of nine
 * blasts grows from far to near; then it goes dark, as after the two discs of the scene below.
 * HOW: The ray sweeps from the right to the left while its far end rises, narrows at the foot and then widens at the
 * far end. A turn of the blasts is two frames. In the original the loop of the blasts has no end.
 */
Flow WorldSceneRayAndBlasts(void)
{
    enum { START, RAY, RAY_SHOWN, BLASTS_GROW };
    enum { FRAMES_A_TURN = 2 };
    struct { Ray ray; Blast blasts[BLASTS_SHOWN]; u16 left; } *k;
    FlowStep *step = FLOW_ENTER(k);

    for (;;) {
        switch (step->at) {
        case START:
            picture.off = true;
            WorldSpriteRowsHide();
            WorldWindowsFill(&light_windows, NO_WINDOW);
            WorldWindowsShow(&light_windows);
            show_ground_with_windows(world_light(16, 16, 16));
            k->ray = (Ray){ .top_x = 0xFF00, .top_y = 0xC000, .foot_x = 0xF800, .foot_width = 0x0400,
                            .beside = view.margin * 256 };
            step->at = RAY;
            return flow_wait();
        case RAY:
            WorldGroundFromLine(0);
            ray_draws(&k->ray);
            step->at = RAY_SHOWN;
            return flow_wait();
        case RAY_SHOWN:
            WorldBrightnessStepNow();
            if (!ray_changes(&k->ray)) {
                step->at = RAY;
                break;
            }
            for (unsigned i = 0; i < BLASTS; i++) {
                k->blasts[i + 1] = blast_records[i];
            }
            k->blasts[0] = blast_before;
            picture.fixed_colour = world_light(31, 16, 0);
            WorldWindowsFill(&light_windows, NO_WINDOW);
            step->at = BLASTS_GROW;
            // fall through
        case BLASTS_GROW:
            if (flow_wait_frames(&k->left) == FLOW_WAITS) {
                return FLOW_WAITS;
            }
            WorldBrightnessStepNow();
            if (world_brightness == 0) {
                return flow_done();
            }
            if (blasts_grow(k->blasts)) {
                world_brightness_wanted = 0;
            }
            k->left = FRAMES_A_TURN;
            break;
        }
    }
}

/* What changes in the scene of the two discs. */
typedef struct TwoDiscs {
    u16 radius;                         /* in 256ths of a dot */
    u8 strength;                        /* of the picture's colours, in 256ths */
    u8 wait;                            /* turns before they begin */
    u16 frames_left;                    /* of the turn */
} TwoDiscs;

static void discs_grow(TwoDiscs *discs)
{
    enum { FADES = 0x0C, LEAST = 0x80, LEAST_SHOWN = 0x90, GROWS = 0x0200 };

    if (discs->strength - FADES >= LEAST) {
        discs->strength -= FADES;
    }
    if (discs->strength >= LEAST_SHOWN) {
        WorldPaletteDim(discs->strength);
    }
    WorldWindowsShow(&light_windows);
    WorldWindowsFill(&light_windows, NO_WINDOW);
    WorldCircleWindow(&light_windows, 0, 0x30, 0x90, discs->radius >> 8);
    WorldCircleWindow(&light_windows, 1, 0xA0, 0x60, discs->radius >> 8);
    discs->radius += GROWS;
    WorldCircleWidths(discs->radius);
}

static void discs_turn(TwoDiscs *discs)
{
    enum { EFFECT_BLAST = 0x74, FRAMES_A_TURN = 2 };

    WorldGroundFromLine(0);
    if (discs->wait != 0) {
        discs->wait--;
        if (discs->wait == 0) {
            SoundSendDirect(SOUND_EFFECT, EFFECT_BLAST, SOUND_MIDDLE, 0);
        }
    } else {
        discs_grow(discs);
    }
    discs->frames_left = FRAMES_A_TURN;
}

/*
 * @routine EE:1186 WorldSceneTwoBlasts
 * WHAT IT DOES: A scene of the world map's scripts: two discs of light grow at once, with a sound as they begin,
 * while the picture's colours lose strength; then it goes dark.
 * HOW: A turn is two frames. Nothing happens for the first 16. The discs have one radius, which grows by two dots a
 * turn; a turn draws that of the turn before. From radius 224 on the brightness wanted goes down with what is left up
 * to 255.
 */
Flow WorldSceneTwoBlasts(void)
{
    enum { START, FIRST, TURN };
    enum { DARKENS = 0xE0 };
    TwoDiscs *discs;
    FlowStep *step = FLOW_ENTER(discs);

    switch (step->at) {
    case START:
        picture.off = true;
        WorldSpriteRowsHide();
        WorldWindowsFill(&light_windows, NO_WINDOW);
        WorldWindowsShow(&light_windows);
        *discs = (TwoDiscs){ .strength = 0xF0, .wait = 16 };
        show_ground_with_windows(world_light(31, 20, 20));
        world_brightness = 3;
        WorldPaletteSplit();
        step->at = FIRST;
        return flow_wait();
    case FIRST:
        discs_turn(discs);
        step->at = TURN;
        // fall through
    case TURN:
        break;
    }
    for (;;) {
        if (flow_wait_frames(&discs->frames_left) == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        WorldBrightnessStepNow();
        if (discs->radius >> 8 >= DARKENS) {
            world_brightness_wanted = (u8)((0xFF - (discs->radius >> 8)) >> 1);
        }
        if (world_brightness == 0) {
            return flow_done();
        }
        discs_turn(discs);
    }
}
