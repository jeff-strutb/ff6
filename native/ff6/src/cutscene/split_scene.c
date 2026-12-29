/* split_scene.c: the scene of the body that breaks in two: its picture, its steps and its two halves. */
#include "cutscene/cutscene.h"
#include "cutscene/scenes.h"
#include "system/game.h"

TileSet split_tiles = TILES(16, SPLIT_TILES);
TileMap split_map = SCENE_MAP(SKY_COLUMNS, TALL_ROWS, ALL_PALETTES);       /* empty beside the picture and over it */
TileSet split_sprite_tiles = TILES(16, 512);

/* rows of colours */
enum { ROW_BACK = 0, ROW_HALVES = SPRITE_ROW + 4, ROW_BURSTS = SPRITE_ROW + 5 };

/*
 * @routine F0:6D22 CutsceneSplitScreenSettings
 * WHAT IT DOES: The scene's own settings of the picture: small sprites, which are mixed half and half with the first
 * layer.
 */
static void CutsceneSplitScreenSettings(void)
{
    picture.sprite_small = 8;
    picture.sprite_large = 16;
    picture.math_with_sub = true;
    picture.math_half = true;
    picture.math_layers = SHOW_SPRITES;
    picture.main = SHOW_1 | SHOW_2 | SHOW_3 | SHOW_SPRITES;
    picture.sub = SHOW_1;
    picture.at_foot = true;
}

/*
 * @routine F0:6FFB CutsceneSplitGraphics
 * WHAT IT DOES: Puts up the scene's background and its sprites. The other two layers are empty.
 */
static void CutsceneSplitGraphics(void)
{
    tiles_write(&split_tiles, 0, split_art, SPLIT_TILES);
    CutsceneMapCopy(&split_map, 0, 0, SCENE_MAP_SIDE, SPLIT_ROWS, split_cells[0]);
    tiles_write(&split_sprite_tiles, 0, split_sprite_art, SPLIT_SPRITE_TILES);
    picture.layer[LAYER_1].tiles = &split_tiles;
    picture.layer[LAYER_1].map = &split_map;
    picture.sprite_tiles = &split_sprite_tiles;
}

/*
 * @routine F0:6D0F CutsceneSplitLoad
 * WHAT IT DOES: Prepares the scene.
 */
void CutsceneSplitLoad(void)
{
    CutsceneScreenSetup();
    CutsceneSplitScreenSettings();
    CutsceneVariablesClear();
    CutsceneTasksClear();
    CutsceneSplitGraphics();
}

/*
 * @routine F0:6EFD CutsceneHalfTask
 * @routine F0:6F05 CutsceneHalfBegin
 * @routine F0:6F15 CutsceneHalfDrift
 * WHAT IT DOES: The task of one half of the body: it stands still for six seconds, drifts slowly away from the other
 * for five, then rests.
 */
static bool CutsceneHalfTask(SceneTask *task)
{
    if (task->own.half.frames_until_rest != 0) {
        task->own.half.frames_until_rest--;
        if (task->wait == 0) {
            task->x = (u16)(task->x + task->speed_x);
            task->y = (u16)(task->y + task->speed_y);
        } else {
            task->wait--;
        }
    }
    CutsceneTaskDraw(task);
    return true;
}

/* Starts the task of a half. The speeds are in 256ths of a dot a frame. */
static void start_half(CutsceneList list, s16 speed_x, s16 speed_y, u8 x, u8 y)
{
    enum { FRAMES_BEFORE_DRIFT = 360, DRIFT_FRAMES = 300 };
    SceneTask *half = CutsceneTaskStart(GROUP_BEHIND, CutsceneHalfTask);

    CutscenePicturesBegin(half, list);
    half->speed_x = speed_x;
    half->speed_y = speed_y;
    half->wait = FRAMES_BEFORE_DRIFT;
    half->own.half.frames_until_rest = FRAMES_BEFORE_DRIFT + DRIFT_FRAMES;
    task_place(half, x, y);
}

/*
 * @routine F0:6D7D CutsceneSplitOpen
 * WHAT IT DOES: First step: the colours come up out of the dark, and the two halves are put up, still as one body.
 * Later one drifts up and to the right, the other down and to the left.
 */
void CutsceneSplitOpen(void)
{
    enum { FRAMES_A_SHADE = 4 };

    cutscene_random_count = 0;
    CutscenePaletteCopy(ROW_BACK, COLOURS_BLACK);
    CutscenePaletteCopy(ROW_HALVES, COLOURS_BLACK);
    CutscenePaletteCopy(ROW_BURSTS, COLOURS_BLACK);
    CutsceneFadeStart(FRAMES_A_SHADE, ROW_BACK, COLOURS_SPLIT_BACK);
    CutsceneFadeStart(FRAMES_A_SHADE, ROW_HALVES, COLOURS_HALVES);
    CutsceneFadeStart(FRAMES_A_SHADE, ROW_BURSTS, COLOURS_BURSTS);
    start_half(LIST_HALF_1, 4, -4, 114, 128);
    start_half(LIST_HALF_2, -2, 4, 80, 160);
    cutscene_step++;
    picture.off = false;
    picture.brightness = 15;
    cutscene_countdown = 180;
}

/*
 * @routine F0:6E27 CutsceneSplitBurstsBegin
 * WHAT IT DOES: Second step: flashes burst out at random; when its time is over the crack begins to run, and there
 * are 18 seconds more.
 */
void CutsceneSplitBurstsBegin(void)
{
    if (cutscene_countdown == 0) {
        cutscene_step++;
        cutscene_countdown = 1080;
        CutsceneTaskStart(GROUP_FRONT, CutsceneCrackTask);
    }
    CutsceneBursts();
}

/*
 * @routine F0:6E41 CutsceneSplitDarken
 * WHAT IT DOES: Third step: the flashes go on; when its time is over all colours begin to fade to black.
 */
void CutsceneSplitDarken(void)
{
    enum { FRAMES_A_SHADE = 8 };

    if (cutscene_countdown == 0) {
        cutscene_step++;
        cutscene_countdown = 180;
        CutsceneFadeStart(FRAMES_A_SHADE, ROW_BACK, COLOURS_BLACK);
        CutsceneFadeStart(FRAMES_A_SHADE, ROW_HALVES, COLOURS_BLACK);
        CutsceneFadeStart(FRAMES_A_SHADE, ROW_BURSTS, COLOURS_BLACK);
    }
    CutsceneBursts();
}

/*
 * @routine F0:6E74 CutsceneSplitLastBursts
 * WHAT IT DOES: Fourth step: the flashes go on while the colours fade. The time is up before black is reached.
 */
void CutsceneSplitLastBursts(void)
{
    if (cutscene_countdown == 0) {
        cutscene_step++;
    }
    CutsceneBursts();
}

/*
 * @routine F0:6E81 CutsceneSplitEnd
 * WHAT IT DOES: Last step: ends the scene.
 */
void CutsceneSplitEnd(void)
{
    cutscene_step = SCENE_OVER;
    menu_request.which = SCENE_RAN_TO_ITS_END;
}
