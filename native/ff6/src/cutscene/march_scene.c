/* march_scene.c: the march through the snow under the credits: its preparation and its steps. */
#include "cutscene/cutscene.h"
#include "cutscene/scenes.h"
#include "sound/sound.h"
#include "system/game.h"
#include "world/world.h"

enum { SKY_LINES = 84 };                /* the screen's lines above the ground */

/*
 * @routine F0:583C CutsceneMarchPicture
 * WHAT IT DOES: The march's own settings of the picture: small sprites, and a ground that goes round at its map's
 * edges.
 */
static void CutsceneMarchPicture(void)
{
    picture.mode = 7;
    picture.sprite_small = 8;
    picture.sprite_large = 16;
}

/*
 * @routine F0:5813 CutsceneMarchSetUp
 * WHAT IT DOES: Prepares the march.
 */
void CutsceneMarchSetUp(void)
{
    enum { MARCH_SONG = 4 };

    CutsceneScreenSetup();
    CutsceneMarchPicture();
    SoundRequest(SOUND_SONG, MARCH_SONG, SOUND_FULL, 0);
    CutsceneVariablesClear();
    CutsceneTasksClear();
    CutsceneGroundLoad();
}

/*
 * @routine F0:5CB1 CutsceneMarchClearText
 * WHAT IT DOES: Empties the credits' map.
 */
static void CutsceneMarchClearText(void)
{
    map_fill(&credits_map, 0, 0, credits_map.width, credits_map.height, (Cell){ 0 });
}

/*
 * @routine F0:5C70 CutsceneMarchVariables
 * WHAT IT DOES: Sets where the ground and the sky begin, and empties the credits' map.
 */
static void CutsceneMarchVariables(void)
{
    picture.mode7.centre_x = 256;
    picture.mode7.centre_y = 128;
    picture.mode7.scroll_x = 128;
    picture.mode7.scroll_y = 0;
    picture.layer[LAYER_2].scroll_x = 0;
    picture.layer[LAYER_2].scroll_y = 56;
    CutsceneMarchClearText();
}

/*
 * @routine F0:5C45 CutsceneMarchSlantTables
 * WHAT IT DOES: Gives every line, below the screen too, the ground's scale at its distance: flat ground that is seen
 * from above it, straight on. The ground is moved down a little on the screen; the lines above it are the sky's and
 * show none of it.
 */
static void CutsceneMarchSlantTables(void)
{
    enum { GROUND_DOWN = 24 };          /* lines */
    static const WorldGroundView view = {
        .lines = SCREEN_LINES, .scale = 0x4000, .distance_first = 0, .distance_last = 0xFFFF
    };
    static WorldGroundLine rows[LINES_LAST - LINES_FIRST + 1];
    WorldGroundLine *ground = &rows[-LINES_FIRST];
    s32 *a = picture_lines_tall(NSHVC_LINE_M7_A), *b = picture_lines_tall(NSHVC_LINE_M7_B);
    s32 *c = picture_lines_tall(NSHVC_LINE_M7_C), *d = picture_lines_tall(NSHVC_LINE_M7_D);

    WorldDoorGroundStraight(&view, ground);
    for (int line = 0; line <= LINES_LAST; line++) {
        const WorldGroundLine *from = &ground[line < GROUND_DOWN ? 0 : line - GROUND_DOWN];

        a[line] = from->a;
        b[line] = from->b;
        c[line] = from->c;
        d[line] = from->d;
    }
}

/*
 * @routine F0:5B5D CutsceneMarchTransfers
 * WHAT IT DOES: Sets the march's layers and what changes from line to line: sky and credits above, the ground below.
 * HOW: The lines of the sky are in mode 1, the credits in front and added to the sky. Those of the ground are in mode
 * 7, and each loses a shade of its own: a haze that is thickest at the horizon. The original's few steps of it lay
 * over the snow as bands; it is drawn as one smooth haze.
 */
static void CutsceneMarchTransfers(void)
{
    s32 *mode = picture_lines(NSHVC_LINE_MODE);
    s32 *credits_front = picture_lines(NSHVC_LINE_BG3_PRIORITY);
    s32 *subtract = picture_lines(NSHVC_LINE_SUBTRACT), *half = picture_lines(NSHVC_LINE_HALF);
    s32 *use_fixed = picture_lines(NSHVC_LINE_USE_FIXED), *blended = picture_lines(NSHVC_LINE_BLEND_LAYERS);
    s32 *fixed = picture_lines(NSHVC_LINE_FIXED);

    picture.main = SHOW_1 | SHOW_2 | SHOW_3 | SHOW_SPRITES;
    picture.sub = SHOW_2;
    for (unsigned line = 0; line < SCREEN_LINES; line++) {
        bool sky = line < SKY_LINES;

        mode[line] = sky ? 1 : 7;
        credits_front[line] = sky;
        subtract[line] = !sky;
        half[line] = false;
        use_fixed[line] = !sky;
        blended[line] = sky ? SHOW_3 : SHOW_1;
        fixed[line] = march_shades[line];
    }
    picture_shade_smooth(SKY_LINES, SCREEN_LINES);
}

/*
 * @routine F0:58B5 CutsceneMarchStart
 * WHAT IT DOES: First step of the march: ground, sky and the three walkers come up out of the dark.
 */
void CutsceneMarchStart(void)
{
    static const struct { u8 row; CutscenePalette colours; u8 wait_each; } fades[] = {
        { SPRITE_ROW + 1, COLOURS_SNOW, 1 }, { SPRITE_ROW + 3, COLOURS_SNOW, 2 }, { SPRITE_ROW + 4, COLOURS_SNOW, 4 },
        { SPRITE_ROW + 5, COLOURS_SNOW, 6 }, { SPRITE_ROW, COLOURS_WALKERS, 3 },
        { 1, COLOURS_GROUND_1, 2 }, { 2, COLOURS_GROUND_2, 2 }, { 3, COLOURS_GROUND_3, 2 },
        { FLICKER_ROW, COLOURS_FLICKER_1, 4 }
    };
    enum { CREDITS_ROW = 0 };           /* which stays dark until there are credits */
    static const struct { u8 x, y; } places[WALKERS] = { { 104, 192 }, { 72, 128 }, { 120, 144 } };

    CutsceneMarchVariables();
    CutsceneMarchTransfers();
    CutsceneMarchSlantTables();
    CutsceneTasksClear();
    CutscenePaletteCopy(CREDITS_ROW, COLOURS_BLACK);
    for (unsigned i = 0; i < COUNT(fades); i++) {
        CutscenePaletteCopy(fades[i].row, COLOURS_BLACK);
    }

    for (unsigned i = 0; i < WALKERS; i++) {
        march_walker_x[i] = places[i].x;
        march_walker_y[i] = places[i].y;
    }
    CutsceneTaskStart(GROUP_FRONT, CutsceneWalkerBobTask);
    for (u8 i = 0; i < WALKERS; i++) {
        CutsceneWalkerPieces(i);
    }

    for (unsigned i = 0; i < COUNT(fades); i++) {
        CutsceneFadeStart(fades[i].wait_each, fades[i].row, fades[i].colours);
    }
    CutsceneTaskStart(GROUP_FRONT, CutsceneSnowTask);
    CutsceneTaskStart(GROUP_FRONT, CutsceneGroundTask);
    CutsceneWalkerDriftStart(0, 1, 90, -96);
    CutsceneWalkerDriftStart(1, 10, 40, -160);
    CutsceneWalkerDriftStart(2, 7, 45, -128);
    cutscene_step++;
    cutscene_countdown = VER(202, 322);
    picture.off = false;
    picture.brightness = 15;
}

/*
 * @routine F0:5A4C CutsceneMarchCredits
 * WHAT IT DOES: Second step: starts the credits and the flicker of one row of colours, and gives the credits their 110
 * seconds, 102 in Japanese.
 */
void CutsceneMarchCredits(void)
{
    if (cutscene_countdown == 0) {
        cutscene_step++;
        cutscene_countdown = VER(3300, 3060);
        CutsceneTaskStart(GROUP_FRONT, CutsceneCreditsTask);
        CutsceneFlickerStart();
    }
}

/*
 * @routine F0:5A66 CutsceneMarchWait
 * WHAT IT DOES: Third step: waits until the credits are over.
 */
void CutsceneMarchWait(void)
{
    if (cutscene_countdown == 0) {
        cutscene_step++;
    }
}

/*
 * @routine F0:5A70 CutsceneMarchEnd
 * WHAT IT DOES: Last step: ends the scene and notes that no button cut it short.
 */
void CutsceneMarchEnd(void)
{
    cutscene_step = SCENE_OVER;
    menu_request.which = SCENE_RAN_TO_ITS_END;
}
