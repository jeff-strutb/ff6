/* title_waves.c: the title's moving layers: the clouds, two waving layers and the logo that grows. */
#include "cutscene/scenes.h"
#include "data/field_frame_tables.h"

/* The waves are on these lines, the rows of the title that layers 2 and 3 have a picture in. */
enum { WAVE_FIRST_LINE = 64, WAVE_LINES = 48, ANGLE_A_LINE = 4 };

/* The size of a wave at an angle, 256 to a turn: up to half its height each way. */
static s16 wave_offset(u8 angle, u8 height)
{
    return (s16)((height * sine_table[angle]) >> 8);
}

#if JP
/*
 * @routine F0:53C5 CutsceneWaveSideTask
 * @routine F0:53CD CutsceneWaveSideStart
 * @routine_jp F0:535D CutsceneMapRevealStep
 * WHAT IT DOES: The task that shows the row under the logo from left to right, a cell more each frame.
 */
bool CutsceneMapRevealTask(SceneTask *task)
{
    enum { LEFT = 32, ROW = 13 };
    u8 cell = task->own.reveal.cells;

    if (cell == SCENE_MAP_SIDE) {
        return false;
    }
    map_put(&title_scene_map, LEFT + cell, ROW, title_revealed_cells[cell]);
    task->own.reveal.cells++;
    return true;
}

/*
 * @routine_jp F0:5379 CutsceneWaveSideTaskJp
 * @routine_jp F0:5381 CutsceneWaveSideStartJp
 * @routine F0:53D5 CutsceneWaveSideStep
 * WHAT IT DOES: The task that waves layer 2 from side to side, up to four dots each way. Each line is a little
 * further in the wave than the one above, and the whole wave turns a little each frame.
 */
#else
/*
 * @routine F0:53C5 CutsceneWaveSideTask
 * @routine F0:53CD CutsceneWaveSideStart
 * @routine F0:53D5 CutsceneWaveSideStep
 * WHAT IT DOES: The task that waves layer 2 from side to side, up to four dots each way. Each line is a little
 * further in the wave than the one above, and the whole wave turns a little each frame.
 */
#endif
bool CutsceneWaveSideTask(SceneTask *task)
{
    enum { HEIGHT = 8 };
    s32 *across;

    if (cutscene_waves_over) {
        return false;
    }
    across = picture_lines(NSHVC_LINE_SCROLL_X + LAYER_2);
    for (unsigned i = 0; i < WAVE_LINES; i++) {
        across[WAVE_FIRST_LINE + i] = wave_offset((u8)(task->own.wave.angle + i * ANGLE_A_LINE), HEIGHT);
    }
    task->own.wave.angle++;
    return true;
}

/*
 * @routine F0:5431 CutsceneWaveSlantTask
 * @routine F0:5439 CutsceneWaveSlantStart
 * @routine F0:5441 CutsceneWaveSlantStep
 * WHAT IT DOES: The task that waves layer 3 across and down at once, up to five dots each way: a little higher than
 * layer 2's wave and a little ahead of it.
 */
bool CutsceneWaveSlantTask(SceneTask *task)
{
    enum { HEIGHT = 10, AHEAD = 16 };
    s32 *across, *down;

    if (cutscene_waves_over) {
        return false;
    }
    across = picture_lines(NSHVC_LINE_SCROLL_X + LAYER_3);
    down = picture_lines(NSHVC_LINE_SCROLL_Y + LAYER_3);
    for (unsigned i = 0; i < WAVE_LINES; i++) {
        s16 offset = wave_offset((u8)(task->own.wave.angle + AHEAD + i * ANGLE_A_LINE), HEIGHT);

        across[WAVE_FIRST_LINE + i] = offset;
        down[WAVE_FIRST_LINE + i] = offset;
    }
    task->own.wave.angle++;
    return true;
}

/*
 * @routine F0:54DA CutsceneLogoPress
 * @routine_jp F0:548E CutsceneLogoPressJp
 * WHAT IT DOES: Draws the logo pressed to a height, its foot in place: lines above the height show an empty part of
 * the map, the others skip as many of the picture's lines as it takes.
 */
static void CutsceneLogoPress(u8 height, u8 full_height)
{
    enum { TOP_LINE = 63, FOOT_LINE = VER(126, 102), EMPTY_PART = 256 };
    s32 *down = picture_lines(NSHVC_LINE_SCROLL_Y + LAYER_1);
    unsigned lines_each = full_height * 256u / height;  /* of the picture, in 256ths, for a line of the screen */

    for (unsigned n = 0; n <= FOOT_LINE - TOP_LINE; n++) {
        down[FOOT_LINE - n] = height >= n ? (s32)n - (s32)(n * lines_each / 256) : EMPTY_PART;
    }
}

/*
 * @routine F0:54AF CutsceneLogoGrowTask
 * @routine F0:54B7 CutsceneLogoGrowStart
 * @routine F0:54C1 CutsceneLogoGrowStep
 * WHAT IT DOES: The task that lets the logo grow up from its foot, a line every other frame.
 * HOW: It is over when the full height is due, and that one is not drawn: at a line less every
 * line of the picture is there already.
 */
bool CutsceneLogoGrowTask(SceneTask *task)
{
    enum { FULL_HEIGHT = VER(64, 42) };

    if (task->state == 0) {
        task->state = 1;
        task->own.logo.height = 1;
    }
    if (cutscene_frame_count % 2 == 0) {
        return true;
    }
    if (task->own.logo.height == FULL_HEIGHT) {
        return false;
    }
    CutsceneLogoPress(task->own.logo.height, FULL_HEIGHT);
    task->own.logo.height++;
    return true;
}

/*
 * @routine F0:5539 CutsceneCloudTask
 * @routine F0:5541 CutsceneCloudStart
 * @routine F0:5559 CutsceneCloudStep
 * WHAT IT DOES: The task that rolls the clouds by, a line every fourth frame, until the scroll stands at line 287.
 * HOW: Every eight lines the row that has just left the screen at the top is written over with the sky that will be
 * there when the scroll goes round to it, late in the scene.
 */
bool CutsceneCloudTask(SceneTask *task)
{
    enum { LAST_LINE = 287, FIRST_SCREEN_LINES = 256 };
    Layer *layer = &picture.layer[LAYER_1];

    if (task->state == 0) {
        task->state = 1;
        layer->scroll_y = 1;
    }
    if (cutscene_frame_count % 4 != 0) {
        return true;
    }
    if (layer->scroll_y == LAST_LINE) {
        return false;
    }
    if (layer->scroll_y < FIRST_SCREEN_LINES && layer->scroll_y % 8 == 0) {
        u32 row = (u32)layer->scroll_y / 8 - 1;

        CutsceneMapCopy(&title_scene_map, 0, row, SCENE_MAP_SIDE, 1, title_next_rows[row]);
    }
    layer->scroll_y++;
    return true;
}
