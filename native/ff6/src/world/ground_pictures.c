/* The pictures of travel on the ground: on foot, on a chocobo, and the airship that stands by. */
#include "data/world_flight_tables.h"
#include "sound/sound.h"
#include "system/game.h"
#include "world/world_flight.h"
#include "world/world_ground.h"

u8 world_leader_pose;
WorldLeap world_leap;

enum { CENTRE = 0x80 };                 /* across and down, where the party is shown */
enum { CHOCOBO_RUNS = 0x13, CHOCOBO_RUNS_END = 0x19, CHOCOBO_STANDS = 0x25 };
enum { PARTY_PICTURE, AIRSHIP_PICTURE };                /* places in world_pictures */
enum { LEAP_MOUNT_PICTURE, LEAP_LEADER_PICTURE };       /* the same for WorldPictureLeap */

/* The leader's walk. */
static struct {
    u8 step;                            /* 0 to 3, or to 1 for a figure of two pictures */
    u8 way;                             /* gone since the last step; at 128 the next one comes */
} walk;

/* The chocobo's run. */
static struct {
    u8 shape;                           /* the picture for going straight on */
    s8 frames_left;                     /* until the next one; below 0 it comes in every frame */
    s8 frames_each;
} run;

void ground_pictures_forget(void)
{
    walk.step = 0;
    walk.way = 0;
    run.shape = CHOCOBO_STANDS;
    run.frames_left = 0;
    run.frames_each = 0;
}

/* Each half of a walking figure can be drawn in two ways, which its pose tells. The four mixtures are pictures of their
   own. */
static u8 figure_shape(u8 pose)
{
    enum { FIRST = 0x26 };
    WorldPoseHalves halves = world_pose_halves[pose];

    return (u8)(FIRST + (halves.first_flipped ? 2 : 0) + (halves.second_flipped ? 1 : 0));
}

/* Moves the walk on by its speed. There are 2 or 4 steps, one after the other. */
static void walk_on(u8 steps)
{
    enum { STEP_DONE = 128 };
    unsigned way = walk.way + world_walk_speed;

    if (way >= STEP_DONE) {
        walk.step = (u8)((walk.step + 1) % steps);
        way = 0;
    }
    walk.way = (u8)way;
}

/* The figure's sixteen colours, for the sprites' first palette and, if asked, for the fifth. */
static void load_figure_colours(u8 set, bool both)
{
    enum { FIFTH = 4 * SET_COLOURS };

    for (unsigned i = 0; i < SET_COLOURS; i++) {
        u16 colour = object_colour_sets[set][i];

        picture.colours[WORLD_SPRITE_COLOURS + i] = colour;
        if (both) {
            picture.colours[WORLD_SPRITE_COLOURS + FIFTH + i] = colour;
        }
    }
}

static u8 leader_colour_set(void)
{
    return map_change.leader_colours & 7;
}

/*
 * @routine EE:4606 WorldPictureChocobo
 * WHAT IT DOES: Shows the party riding a chocobo, seen from behind.
 * HOW: While it runs six pictures go round, each shown longer the slower it goes; there is one more for standing. For
 * turning one way or the other the same pictures are there again. While it turns the speed counts as 0.
 */
void WorldPictureChocobo(void)
{
    enum { DOWN = 0xB8, SHAPES = 6 };
    enum { TURNS_FROM = 0xAA };         /* the least turning that is shown, in 256ths of a degree */
    u8 turned = 0;
    bool changed = true;

    if (world_flight.turn_speed >= TURNS_FROM) {
        turned = SHAPES;
    } else if (world_flight.turn_speed < -TURNS_FROM) {
        turned = 2 * SHAPES;
    }

    if (world_flight.turn_speed == 0 && world_flight.speed == 0) {
        run.shape = CHOCOBO_STANDS;
    } else {
        u16 speed = world_flight.turn_speed == 0 ? world_flight.speed : 0;

        run.frames_each = (s8)(7 - speed * 4 / 256);
        run.frames_left--;
        changed = run.frames_left < 0;
        if (changed) {
            run.shape++;
            if (run.shape >= CHOCOBO_RUNS_END) {
                run.shape = CHOCOBO_RUNS;
            }
        }
    }
    if (changed) {
        world_pictures[PARTY_PICTURE].shape = (u8)(run.shape + turned);
        run.frames_left = run.frames_each;
    }
    world_pictures[PARTY_PICTURE].x = CENTRE;
    world_pictures[PARTY_PICTURE].y = DOWN;
}

/* A distance in dots on the map, taken the shorter way: the map goes round at its edges. */
static s32 shorter_way(s32 distance)
{
    enum { MAP_ROUND = WORLD_ROUND / WORLD_DOT, HALF = MAP_ROUND / 2 };

    return ((distance + HALF) & (MAP_ROUND - 1)) - HALF;
}

/* The line of the picture for a place so many dots down from the party. The table has those of the original's screen;
   in a tall picture, and for what only reaches into the picture, they go on as at its ends. */
static int line_of_distance(int down)
{
    enum { LAST = DISTANCES_SEEN - 1, LAST_LINES_A_DOT = 3 };
    int at = down + FARTHEST_SEEN;

    if (at < 0) {
        return at * 3 / 4;
    }
    return at <= LAST ? world_line_of_distance[at] : world_line_of_distance[LAST] + (at - LAST) * LAST_LINES_A_DOT;
}

/* Puts the airship where it stands on the ground, if it is there and in sight. Where it is seen across is spread by the
   line it is on, and one of a few sizes is chosen by that line too. */
static bool place_parked_airship(void)
{
    enum { MAP_DOTS = 16, HALF_WIDTH = 0x20, FIRST_SIZE = 0x45, LINES_A_SIZE = 60, RUINS_AIRSHIP = 0x1D };
    enum { ABOVE_LINE = 8, HEIGHT = 0x28, LAST_LINE = 235 };
    s32 down = shorter_way(game.airship_place.y * MAP_DOTS - world_place_dot_y());
    s32 across = shorter_way(game.airship_place.x * MAP_DOTS - world_place_dot_x());
    s32 seen;
    int line = line_of_distance(down), of_size;

    if (!event_flag(FLAG_AIRSHIP_THERE) || line - ABOVE_LINE < -view.margin_rows - HEIGHT
        || line - ABOVE_LINE >= SCREEN_LINES + view.margin_rows + HEIGHT) {
        return false;
    }

    across -= 8;                        /* from the middle of the party's square */
    seen = across < 0 ? -across : across;
    seen += seen * 199 * line / 256 / 235;              /* a line further down spreads the ground more */
    if (seen >= CENTRE + view.margin + HALF_WIDTH) {
        return false;
    }

    of_size = line < 0 ? 0 : line > LAST_LINE ? LAST_LINE : line;
    world_pictures[AIRSHIP_PICTURE] = (WorldPicture){
        .shape = (u8)(FIRST_SIZE + of_size / LINES_A_SIZE + (game.map != WORLD_OF_BALANCE ? RUINS_AIRSHIP : 0)),
        .x = (s16)(CENTRE + (across < 0 ? -seen : seen)),
        .y = (s16)(line - ABOVE_LINE)
    };
    return true;
}

/*
 * @routine EE:468E WorldPictureOnFoot
 * WHAT IT DOES: Shows the party's leader on foot, and the airship where it was left, if near.
 * HOW: While the party moves the walk goes on and the pose is chosen anew; else the last pose stays. The airship of the
 * second world has pictures of its own.
 */
void WorldPictureOnFoot(void)
{
    if (world_party_state.moves) {
        walk_on(4);
        WorldFigurePose();
    } else {
        WorldFigureShow();
    }
    if (!place_parked_airship()) {
        world_pictures[AIRSHIP_PICTURE].shape = WORLD_NO_SHAPE;
    }
    load_figure_colours(leader_colour_set(), true);
}

/*
 * @routine EE:47E3 WorldFigurePose
 * WHAT IT DOES: Chooses the leader's pose from the way he faces and the step of his walk, and shows it.
 */
void WorldFigurePose(void)
{
    world_leader_pose = world_walk_poses[world_party_facing][walk.step];
    WorldFigureShow();
}

/*
 * @routine EE:47F3 WorldFigureShow
 * WHAT IT DOES: Puts the leader's figure in the middle of the screen in his present pose.
 * HOW: Overgrown ground, which hides the lower half, has four pictures of its own. A hidden party stands below the
 * screen.
 */
void WorldFigureShow(void)
{
    enum { HALF_HIDDEN = 4 };
    u8 shape = figure_shape(world_leader_pose);

    world_pictures[PARTY_PICTURE] = (WorldPicture){
        .shape = (u8)(world_party_state.half_hidden ? shape + HALF_HIDDEN : shape),
        .x = CENTRE,
        .y = world_party_state.hidden ? WORLD_OUT_OF_SIGHT : CENTRE
    };
}

/*
 * @routine EE:4B57 WorldPictureOnFootTwoStep
 * WHAT IT DOES: Shows a figure that walks with two pictures for each way it faces, in the middle of the screen.
 */
void WorldPictureOnFootTwoStep(void)
{
    enum { FIRST = 0x37, COLOURS = 4 };

    walk_on(2);
    world_pictures[PARTY_PICTURE] = (WorldPicture){
        .shape = (u8)(FIRST + world_party_facing * 2 + walk.step), .x = CENTRE, .y = CENTRE
    };
    load_figure_colours(COLOURS, true);
}

/*
 * @routine EE:4DE8 WorldPictureLeap
 * WHAT IT DOES: Shows the leader leap off to the left while his mount stands, then the mount start and leave the
 * screen to the right; the end hands over to the routine that shows nothing.
 * HOW: The leader falls a line faster each frame and goes left by one, until he is on the ground; he has three poses,
 * one after the other. Then the mount has a picture of its own for a while, and from then on four in turn as it goes
 * away.
 */
void WorldPictureLeap(void)
{
    enum { SOUND_LEAVES = 0xD9, SOUND_AT = 40, STARTS_AT = 32, LEAVES_AT = 48, BENDS_AT = 9, STANDS_AT = 16 };
    enum { GROUND = 0xB8, OFF_SCREEN = 0xF0, LAST_PICTURE = 4 };
    enum { POSE_LEAPS = 0x0F, POSE_LANDS = 0x09, POSE_STANDS = 0x01 };

    if (world_leap.frame == SOUND_AT) {
        SoundSendDirect(SOUND_EFFECT, SOUND_LEAVES, SOUND_MIDDLE, 0);
    }

    if (world_leap.frame >= LEAVES_AT) {
        world_leap.mount_picture = (world_leap.mount_picture + 1) % 4;
        world_leap.mount_across += 0x60;
        world_leap.mount_down += 2;
        if (world_leap.mount_down >= OFF_SCREEN + view.margin_rows) {
            world_picture_routine = WORLD_PICTURE_NONE;
        }
    } else if (world_leap.frame >= STARTS_AT) {
        world_leap.mount_picture = LAST_PICTURE;
    }

    if (world_leap.leader_down < GROUND) {
        world_leap.leader_down = (u16)(world_leap.leader_down + world_leap.fall_speed);
        world_leap.fall_speed++;
        world_leap.leader_across--;
    }
    if (world_leap.frame < BENDS_AT) {
        world_leader_pose = POSE_LEAPS;
    } else if (world_leap.frame < STANDS_AT) {
        world_leader_pose = POSE_LANDS;
    } else {
        world_leader_pose = POSE_STANDS;
    }

    world_pictures[LEAP_MOUNT_PICTURE] = (WorldPicture){
        .shape = world_leap_airship_pictures[world_leap.mount_picture],
        .x = (s16)(world_leap.mount_across / 256), .y = world_leap.mount_down
    };
    world_pictures[LEAP_LEADER_PICTURE] = (WorldPicture){
        .shape = figure_shape(world_leader_pose),
        .x = (u8)world_leap.leader_across, .y = (s16)world_leap.leader_down
    };
    world_leap.frame++;
    load_figure_colours(leader_colour_set(), false);
}
