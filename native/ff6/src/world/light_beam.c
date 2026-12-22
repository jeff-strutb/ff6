/* The scene of a beam of light that sweeps over the world, and what the scenes with light share: the windows line by
   line and the brightness. */
#include "sound/sound.h"
#include "world/world_flight.h"
#include "world/world_ground.h"
#include "world/world_rides.h"

WorldBeamEnd world_beam_end;

/*
 * A step of the loops of the scenes and of the ride through the trench
 * WHAT IT DOES: The brightness goes one step nearer to where it should be.
 */
void WorldBrightnessStep(void)
{
    if (world_brightness > world_brightness_wanted) {
        world_brightness--;
    } else if (world_brightness < world_brightness_wanted) {
        world_brightness++;
    }
}

void WorldBrightnessStepNow(void)
{
    WorldBrightnessStep();
    picture.brightness = world_brightness;
    picture.off = world_brightness == 0;
}

void WorldWindowsFill(WindowTable *table, WindowEdges edges)
{
    for (int line = LINES_FIRST; line <= LINES_LAST; line++) {
        window_line(table, line)[0] = edges;
        window_line(table, line)[1] = edges;
    }
}

void WorldWindowsShow(WindowTable *table)
{
    s32 *left_1 = picture_lines_tall(NSHVC_LINE_WIN1_LEFT), *right_1 = picture_lines_tall(NSHVC_LINE_WIN1_RIGHT);
    s32 *left_2 = picture_lines_tall(NSHVC_LINE_WIN2_LEFT), *right_2 = picture_lines_tall(NSHVC_LINE_WIN2_RIGHT);

    for (int line = picture_first_line(); line <= picture_last_line(); line++) {
        const WindowEdges *edges = window_line(table, line);

        left_1[line] = edges[0].left;
        right_1[line] = edges[0].right;
        left_2[line] = edges[1].left;
        right_2[line] = edges[1].right;
    }
}

static void set_edge(WindowTable *table, unsigned window, EdgeSide side, int line, int column)
{
    if (line >= LINES_FIRST && line <= LINES_LAST) {
        WindowEdges *edges = &window_line(table, line)[window];

        *(side == EDGE_LEFT ? &edges->left : &edges->right) = (s16)column;
    }
}

/* Where an edge is that goes on past one of its points. */
static int along_edge(WindowPoint top, WindowPoint foot, int line)
{
    return top.x + (foot.x - top.x) * (line - top.y) / (foot.y - top.y);
}

/*
 * @routine EE:165F WorldWindowLineDraw
 * WHAT IT DOES: Draws one edge of a window: a straight line from an upper point to a lower one, as one column for
 * each line of the screen, both points included. Above and below it the window is shut.
 * HOW: The line goes a dot at a time along its longer side and carries the shorter one over. Where it is wider than
 * high, a line of the screen gets the column at which the edge leaves it. The lower point's own line comes last.
 */
void WorldWindowLineDraw(WindowTable *table, unsigned window, EdgeSide side, WindowPoint top, WindowPoint foot)
{
    int step = top.x < foot.x ? 1 : -1;
    int across = top.x < foot.x ? foot.x - top.x : top.x - foot.x;
    int down = foot.y - top.y;
    int shut = side == EDGE_LEFT ? PICTURE_RIGHT : PICTURE_LEFT;
    int column = top.x;
    int line = top.y;

    if (down < across) {
        int rest = across / 2;

        for (int n = 0; n < across; n++) {
            rest -= down;
            if (rest < 0) {
                rest += across;
                set_edge(table, window, side, line, column);
                line++;
            }
            column += step;
        }
    } else {
        int rest = down / 2;

        for (int n = 0; n < down; n++) {
            rest -= across;
            if (rest < 0) {
                rest += down;
                column += step;
            }
            set_edge(table, window, side, line, column);
            line++;
        }
    }

    set_edge(table, window, side, foot.y, foot.x);
    for (line = picture_first_line(); line < top.y; line++) {
        set_edge(table, window, side, line, top.y > 0 || down == 0 ? shut : along_edge(top, foot, line));
    }
    for (line = foot.y + 1; line <= picture_last_line(); line++) {
        set_edge(table, window, side, line,
                 foot.y < SCREEN_LINES - 1 || down == 0 ? shut : along_edge(top, foot, line));
    }
}

/* ---- the scene ---- */

/* The beam: a place of its upper end, across and down, and one of its foot, across, all in 256ths of a dot. */
typedef struct Beam {
    u16 top_x, top_y, foot_x;
    u8 chance;                          /* place in random_table for its width */
    u8 frames_left;
    u8 random_before;                   /* game.field_random as the scene found it */
} Beam;

static WindowTable beam_windows;

static void beam_begins(Beam *beam)
{
    enum { FRAMES = 128, EFFECT_BEAM = 0x51 };
    enum { PUFF_COLOURS_FROM = 107, PUFF_COLOURS_TO = 33, PUFF_COLOURS = 5 };
    u16 *sprites = &picture.colours[WORLD_SPRITE_COLOURS];
    u8 random_before = game.field_random;

    picture.off = true;
    game.field_random = 0x40;
    WorldSpriteRowsHide();
    WorldWindowsFill(&beam_windows, (WindowEdges){ 1, 0 });
    for (unsigned i = 0; i < PUFF_COLOURS; i++) {
        sprites[PUFF_COLOURS_TO + i] = sprites[PUFF_COLOURS_FROM + i];
    }

    world_view.ground_lines_level = SCREEN_LINES;
    world_view.ground = (WorldGroundView){ .lines = SCREEN_LINES, .scale = 0x7370, .distance_first = 0x3000,
                                           .distance_last = 0xFFFF };
    WorldGroundPerspective();
    world_flight.speed = 0x0400;
    if (world_beam_to_left) {
        world_ground_heading = 60;
        *beam = (Beam){ .top_x = 0xD000, .top_y = 0x7000, .foot_x = 0xF000 };
    } else {
        world_ground_heading = 310;
        *beam = (Beam){ .top_x = 0x2000, .top_y = 0xA000, .foot_x = 0x2000 };
    }
    beam->frames_left = FRAMES;
    beam->random_before = random_before;

    /* The ground alone, and bluish light on it where the first window is, whose inside is the beam. */
    for (unsigned layer = LAYER_1; layer <= LAYER_SPRITES; layer++) {
        picture.window_use[layer] = 0;
    }
    picture.window_use[LAYER_BACKDROP] = NSHVC_WIN1 | NSHVC_WIN1_INVERT;
    picture.sub = 0;
    picture.window_main = 0;
    picture.window_sub = 0;
    picture.math_black = REGION_NEVER;
    picture.math_off = REGION_INSIDE;
    picture.math_with_sub = false;
    picture.math_subtract = false;
    picture.math_half = false;
    picture.math_layers = SHOW_1 | SHOW_2;
    picture.fixed_colour = world_light(8, 8, 15);
    picture.layer[LAYER_2].scroll_y = 0x30;
    WorldGroundFromLine(0);

    world_picture_routine = WORLD_PICTURE_BEAM_PUFFS_START;
    SoundSendDirect(SOUND_EFFECT, EFFECT_BEAM, SOUND_MIDDLE, 0);
    world_flight.off |= FLIGHT_GROUND_HEADING;
}

static void beam_moves(Beam *beam)
{
    if (world_beam_to_left) {
        beam->top_x -= 0x0180;
        beam->top_y -= 0x0060;
        beam->foot_x -= 0x0120;
    } else {
        beam->top_x += 0x0180;
        beam->top_y -= 0x0100;
        beam->foot_x += 0x00E0;
    }
    world_beam_end = (WorldBeamEnd){ (u8)(beam->top_x >> 8), (u8)(beam->top_y >> 8) };
}

/* The two edges of the beam, 0 to 2 dots out from its middle by chance, and at the foot one more. */
static void beam_draws(Beam *beam)
{
    enum { GROUND = SCREEN_LINES };
    WindowPoint top = { world_beam_end.x, world_beam_end.y };
    int foot_x = beam->foot_x >> 8;
    int width;

    beam->chance++;
    width = random_table[beam->chance] & 3;
    if (width == 3) {
        width = 0;
    }
    WorldWindowLineDraw(&beam_windows, 0, EDGE_LEFT, (WindowPoint){ top.x - width, top.y },
                        (WindowPoint){ foot_x - width - 1, GROUND });
    WorldWindowLineDraw(&beam_windows, 0, EDGE_RIGHT, (WindowPoint){ top.x + width, top.y },
                        (WindowPoint){ foot_x + width + 1, GROUND });
    WorldWindowsShow(&beam_windows);
}

static void beam_frame(Beam *beam)
{
    enum { LAST_FRAMES = 8 };
    u8 flicker = random_table[game.field_random] & 0x0F;

    WorldGroundFromLine(0);
    picture.fixed_colour = world_light(flicker, flicker, 15);
    beam_moves(beam);
    beam_draws(beam);

    WorldPictureRoutinesRun();
    WorldPicturesDrawCut();
    WorldMoveSea();
    WorldMoveAhead();
    WorldGroundScrollLarge();

    beam->frames_left--;
    if (beam->frames_left < LAST_FRAMES) {
        world_brightness_wanted = beam->frames_left * 2;
    }
}

/*
 * @routine EE:1378 WorldBeamScene
 * WHAT IT DOES: Plays the scene in which a flickering beam of light sweeps over the world while the view flies along,
 * and fades it out at the end. It runs for 128 frames; world_beam_to_left picks one of two sweeps, each with a
 * direction of flight of its own.
 * HOW: In the last eight frames the brightness wanted goes down from 14 to 0, and the brightness follows by up to two
 * steps a frame. The flicker is always the same: the scene begins at a place of its own among the random numbers, and
 * the game's comes back at the end.
 */
Flow WorldBeamScene(void)
{
    enum { START, FIRST, SHOWN };
    Beam *beam;
    FlowStep *step = FLOW_ENTER(beam);

    switch (step->at) {
    case START:
        beam_begins(beam);
        step->at = FIRST;
        return flow_wait();
    case SHOWN:
        WorldBrightnessStep();
        WorldBrightnessStep();
        if (beam->frames_left == 0) {
            picture.off = true;
            game.field_random = beam->random_before;
            return flow_done();
        }
        break;
    }
    beam_frame(beam);
    step->at = SHOWN;
    return flow_wait();
}
