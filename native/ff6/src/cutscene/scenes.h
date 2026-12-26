/*
 * scenes.h: what the files of the cutscenes share: how a scene runs, its small
 * tasks, its pictures. For other parts of the game there is cutscene.h.
 *
 * A scene is a list of steps. The step at work runs once a frame and goes on to
 * the next one when its time is up. Beside the steps run up to 128 tasks, small
 * routines that each do one thing: fade a palette, move a snowflake, shrink the
 * picture. What they write to `picture` is shown at the end of the same frame.
 * The march alone goes at half that pace: each of its turns lasts two frames.
 */
#ifndef FF6_CUTSCENE_SCENES_H
#define FF6_CUTSCENE_SCENES_H

#include "data/cutscene_tables.h"
#include "system/flow.h"
#include "system/system.h"
#include "system/types.h"
#include "video/picture.h"

/* ---- the scene (scene_control.c, cutscene_frame.c, cutscene_setup.c) ---- */

extern u16 cutscene_countdown;          /* $15: frames left of the step */
extern u8 cutscene_frame_count;         /* $18: goes up each frame and round */
extern u8 cutscene_step;                /* $19: the step at work, SCENE_OVER at the end */
enum { SCENE_OVER = 0xFF };

/* steps that tasks go by */
enum { SHRINK_FASTER = 3, SHRINK_FASTEST = 4 };

Flow CutsceneTitleRun(void);
Flow CutsceneMarchRun(void);
Flow CutsceneShrinkRun(void);
Flow CutsceneSplitScene(void);

void CutsceneScreenSetup(void);
void CutsceneVariablesClear(void);
void CutsceneFrameTurn(void);           /* a new frame has begun: time goes on, the pad is read */
bool CutsceneCutShort(void);            /* whether the A button ends the scene now; then menu_request says so */

/* ---- tasks (cutscene_tasks.c) ---- */

/* A list that is being played. */
typedef struct ScenePlay {
    const SceneListEntry *list;         /* $3500 */
    u8 at;                              /* $3B00: the entry that shows */
    u8 frames;                          /* $3B01: its frames left, or FRAMES_HOLD */
} ScenePlay;

typedef struct SceneTask SceneTask;
typedef bool (*SceneTaskRoutine)(SceneTask *task);      /* once a frame; false when the task is over */

struct SceneTask {
    SceneTaskRoutine run;               /* $3200: NULL for a free place */
    u8 state;                           /* $3A00: 0 at first */
    u16 x, y;                           /* $3300, $3400: place in 256ths of a dot, going round at 256 dots */
    s16 speed_x, speed_y;               /* $3700, $3800: 256ths of a dot a frame */
    u16 wait;                           /* $3600: frames */
    bool everywhere;                    /* its pictures come again every 256 dots beside, over and under the screen */
    bool in_whole_picture;              /* its place across is `across`, and its pictures do not go round */
    s16 across;                         /* in dots from the screen's first column, also beside the screen */
    ScenePlay play;
    u16 *fade_colours;                  /* of a fade, which goes by own.fade: pointers are in no union (system/state.h) */
    const u16 *fade_goal;
    union {                             /* what only one kind of task has ($3900, or the places above) */
        struct { u8 steps_left, wait_each; } fade;
        struct { u8 level; } darken;
        struct { u8 angle; } wave;
        struct { u8 height; } logo;
        struct { u8 cells; } reveal;
        struct { u8 row; } lightning;
        struct { u8 walker, length; } drift;
        struct { u8 walker; WalkerPiece place; } piece;
        struct { u8 shade; } glow;
        struct { u16 frames_until_rest; } half;
        struct { u8 place; } crack;
    } own;
};

extern u8 cutscene_task_count;          /* $1F */
extern bool cutscene_waves_over;        /* $33 bit 7: the title's waves are to end */
extern bool cutscene_pictures_over;     /* $33 bit 6: so are the tasks that only show pictures */

/* Tasks run in the order of their places, and those that run first draw in front. A group is where the search for a
   free place begins: 16 places on from the group before. */
enum { SCENE_TASKS = 128, GROUP_PLACES = 16 };
enum { GROUP_FRONT = 0, GROUP_CLOUDS = 1, GROUP_BEHIND = 2 };

void CutsceneTasksClear(void);          /* and hides the sprites */
SceneTask *CutsceneTaskStart(u8 group, SceneTaskRoutine run);   /* everything but `run` is 0 */
void CutsceneTasksRun(void);

/* ---- pictures of the tasks (cutscene_sprites.c) ---- */

/* Puts a task at a dot of the screen. */
static inline void task_place(SceneTask *task, u8 x, u8 y)
{
    task->x = (u16)(x << 8);
    task->y = (u16)(y << 8);
}

extern u8 cutscene_sprites_used;        /* $21, counted the other way */
void CutsceneSpritesClear(void);
void CutsceneSpritesHideRest(void);

void CutscenePicturesBegin(SceneTask *task, CutsceneList list);
u16 CutscenePicturesStep(SceneTask *task);      /* plays the list on by a frame; what it shows now */
void CutsceneTaskDraw(SceneTask *task);         /* and draws that picture at the task's place */

/* The plain task: moves by its speed and shows its pictures. The caller sets place and speed. */
SceneTask *CutscenePictureStart(CutsceneList list);

/* ---- colours (cutscene_colours.c): rows of 16 in picture.colours, the sprites' from SPRITE_ROW on ---- */

enum { SPRITE_ROW = 8, FLICKER_ROW = 7 };
void CutscenePaletteCopy(u8 row, CutscenePalette palette);
void CutsceneFadeStart(u8 wait_each, u8 row, CutscenePalette goal);     /* a shade every so many frames */

/* ---- art and maps (cutscene_graphics.c, mode7_pictures.c) ---- */

extern TileSet title_scene_tiles, title_far_tiles, title_near_tiles, title_sprite_tiles;
extern TileMap title_scene_map, title_far_map, title_near_map;
extern TileSet march_ground_tiles, march_sky_tiles, march_sprite_tiles, credits_tiles;
extern TileMap march_ground_map, march_sky_map, credits_map;
extern TileSet shrink_tiles, split_tiles, split_sprite_tiles;
extern TileMap shrink_map, split_map;

void CutsceneMapCopy(TileMap *map, u32 x, u32 y, u32 width, u32 height, const Cell *cells);

/* A wide picture shows what a map has beside the screen. The skies go on there with clouds and hills of their own
   (title_sides.c); the logo stands far from them, with its plain ground at both sides. */
enum { SKY_COLUMNS = 128, TITLE_COLUMNS = 256, TITLE_LOGO_COLUMN = 128 };
/* And a tall one what it has over the screen and under it: these rows, of which a picture takes few. */
enum { TALL_ROWS = 256 };
void CutsceneSkyCopy(TileMap *map, u32 y, u32 height, const Cell (*cells)[SCENE_MAP_SIDE]);
void CutsceneTitleGraphics(void);
void CutsceneMarchGraphics(void);
enum { TITLE_SIDE_COLUMNS = 28, TITLE_SIDE_TILES = 2304, MARCH_SIDE_TILES = 496 };
void title_sides_put(void);
void march_sides_put(void);
void CutsceneGroundLoad(void);
void CutsceneShrinkLoad(void);

/* ---- the title (title_steps.c, title_waves.c, title_lightning.c) ---- */

void CutsceneTitleSetUp(void);
void CutsceneTitleClouds(void);
void CutsceneTitleMusic(void);
void CutsceneTitleWavesOn(void);
void CutsceneTitleLogo(void);
void CutsceneTitleRest(void);
void CutsceneTitleTexts(void);
void CutsceneTitleFadeLogo(void);
void CutsceneTitleTextsOff(void);
void CutsceneTitleWavesOff(void);
void CutsceneTitleScrollOn(void);
void CutsceneTitleLastWait(void);
void CutsceneTitleEnd(void);

void CutsceneLineScrollOn(void);        /* cutscene_setup.c */
bool CutsceneMapRevealTask(SceneTask *task);
bool CutsceneWaveSideTask(SceneTask *task);
bool CutsceneWaveSlantTask(SceneTask *task);
bool CutsceneLogoGrowTask(SceneTask *task);
bool CutsceneCloudTask(SceneTask *task);
bool CutsceneLightningTask(SceneTask *task);

/* A byte of the random table, whose place is the frame count and the number of bytes taken so far together. */
u8 CutsceneRandom(void);
extern u8 cutscene_random_count;        /* $34: bytes taken, also in the scenes before */

/* ---- the march (march_scene.c, march_walkers.c, march_credits.c) ---- */

enum { WALKERS = 3 };
extern u8 march_walker_x[WALKERS], march_walker_y[WALKERS];     /* $39, $3C: in dots */

void CutsceneMarchSetUp(void);
void CutsceneMarchStart(void);
void CutsceneMarchCredits(void);
void CutsceneMarchWait(void);
void CutsceneMarchEnd(void);

void CutsceneWalkerPieces(u8 walker);
void CutsceneWalkerDriftStart(u8 walker, u8 wait, u8 length, s16 speed);
bool CutsceneWalkerBobTask(SceneTask *task);
bool CutsceneGroundTask(SceneTask *task);
bool CutsceneSnowTask(SceneTask *task);
bool CutsceneCreditsTask(SceneTask *task);
void CutsceneFlickerStart(void);

/* ---- the picture that shrinks (shrink_scene.c) ---- */

void CutsceneShrinkSetUp(void);
void CutsceneShrinkStart(void);
void CutsceneShrinkGlow(void);
void CutsceneShrinkFaster(void);
void CutsceneShrinkFastest(void);
void CutsceneShrinkLastWait(void);
void CutsceneShrinkEnd(void);

/* ---- the body that breaks in two (split_scene.c, split_scene_bursts.c) ---- */

void CutsceneSplitLoad(void);
void CutsceneSplitOpen(void);
void CutsceneSplitBurstsBegin(void);
void CutsceneSplitDarken(void);
void CutsceneSplitLastBursts(void);
void CutsceneSplitEnd(void);
bool CutsceneCrackTask(SceneTask *task);
void CutsceneBursts(void);              /* the chances of a frame for new flashes */

#endif
