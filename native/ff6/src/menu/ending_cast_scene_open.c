/* ending_cast_scene_open.c: how each cast scene of the ending opens: pictures, colours and figures. */
#include "menu/ending_figures.h"

#include "data/ending_figures_tables.h"
#include "menu/ending_scenes.h"
#include "menu/menu_core.h"

/* Numbers of the characters, as in their records. */
enum {
    TERRA = 0, LOCKE = 1, CYAN = 2, SHADOW = 3, EDGAR = 4, STRAGO = 7, RELM = 8, SETZER = 9, MOG = 10, GAU = 11,
    GOGO = 12, UMARO = 13
};

enum { FIRST_PAUSE = 120 };             /* frames until the player's own name comes */

/*
 * @routine C3:E0B9 EndingSceneSetUp
 * WHAT IT DOES: Makes the screen ready for a cast scene: layers, clear maps, the pictures that all scenes share, and
 * black for the eight palettes that will come up.
 */
static void EndingSceneSetUp(void)
{
    static const u8 palettes[] = { 0, 1, 2, 5, 6, 8, 9, 12 };

    EndingPlainSceneRegisters(&ending_scene_tiles, &ending_name_letters);
    MenuClearMap(LAYER_3, SCREEN_FIRST);
    MenuClearMap(LAYER_2, SCREEN_FIRST);
    for (unsigned i = 0; i < COUNT(palettes); i++) {
        MenuPaletteCopy(&picture.colours[palettes[i] * 16], ending_figures_black);
    }
    EndingSceneLetters();
    EndingSceneSharedPictures();
}

/*
 * @routine C3:E13D EndingSceneShow
 * WHAT IT DOES: Goes to the scene's next step and shows the screen.
 */
static void EndingSceneShow(void)
{
    ending_step++;
    EndingShowNow();
}

/*
 * @routine C3:E123 EndingSceneOpen
 * WHAT IT DOES: Ends the opening of a scene with a cast member: makes the names, still black, and shows the screen.
 */
static void EndingSceneOpen(u8 who)
{
    menu_wait_frames = FIRST_PAUSE;
    ending_names_end = false;
    EndingWordAsStart();
    EndingOwnNameLoad(who);
    EndingFullNameStart(who);
    EndingSceneShow();
}

/*
 * @routine C3:E26E EndingShadowOpen
 * WHAT IT DOES: Opens Shadow's scene: a drifting first layer and one figure.
 */
void EndingShadowOpen(void)
{
    EndingSceneSetUp();
    EndingShadowPictures();
    EndingSceneFromBlack();
    EndingFiguresFadeIn();
    EndingSceneDriftIn();
    EndingShadowFigure();
    EndingSceneOpen(SHADOW);
}

/*
 * @routine C3:E2F8 EndingCyanOpen
 * WHAT IT DOES: Opens Cyan's scene: the first layer begins to the side and drifts the whole time; the figures come one
 * after another from a task.
 */
void EndingCyanOpen(void)
{
    EndingSceneSetUp();
    EndingCyanPictures();
    EndingSceneFromBlack();
    EndingFiguresFadeInWarm();
    picture.layer[LAYER_1].scroll_x = -72;
    EndingSceneDriftWhole();
    EndingCyanFiguresStart();
    EndingSceneOpen(CYAN);
}

/*
 * @routine C3:E34B EndingEdgarOpen
 * WHAT IT DOES: Opens the scene of Edgar and Sabin, with Edgar's name: the first layer stands still, and one figure
 * comes in.
 */
void EndingEdgarOpen(void)
{
    EndingSceneSetUp();
    EndingEdgarPictures();
    EndingSceneFromBlack();
    EndingFiguresFadeIn();
    EndingEdgarFigureStart();
    EndingSceneOpen(EDGAR);
}

/*
 * @routine C3:E3E1 EndingMogOpen
 * WHAT IT DOES: Opens Mog's scene: a drifting first layer, one figure and four small ones.
 */
void EndingMogOpen(void)
{
    EndingSceneSetUp();
    EndingMogPictures();
    EndingSceneFromBlack();
    EndingFiguresFadeIn();
    EndingSceneDriftIn();
    EndingMogFigures();
    EndingSceneOpen(MOG);
}

/*
 * @routine C3:E432 EndingGogoOpen
 * WHAT IT DOES: Opens Gogo's scene: the first layer drifts the whole time, and a task of its own lets the figure's
 * colours come and go.
 * HOW: That task first waits 180 frames, which the original reads where it means to set them.
 */
void EndingGogoOpen(void)
{
    enum { COLOURS_COME_AFTER = 180 };

    EndingSceneSetUp();
    EndingGogoPictures();
    EndingSceneFromBlack();
    EndingSceneDriftWhole();
    EndingGogoFigure();
    MenuTaskStart(TASKS_FIGURES, EndingGogoColoursTask)->counter = COLOURS_COME_AFTER;
    EndingSceneOpen(GOGO);
}

/*
 * @routine C3:E4FA EndingGauOpen
 * WHAT IT DOES: Opens Gau's scene: a drifting first layer; the figure comes only with the full name.
 */
void EndingGauOpen(void)
{
    EndingSceneSetUp();
    EndingGauPictures();
    EndingSceneFromBlack();
    EndingFiguresFadeIn();
    EndingSceneDriftIn();
    EndingSceneOpen(GAU);
}

/*
 * @routine C3:E54B EndingTerraOpen
 * WHAT IT DOES: Opens Terra's scene: a drifting first layer, the figures in their other colours; the figure comes only
 * with the full name.
 */
void EndingTerraOpen(void)
{
    EndingSceneSetUp();
    EndingTerraPictures();
    EndingSceneFromBlack();
    EndingFiguresFadeInWarm();
    EndingSceneDriftIn();
    EndingSceneOpen(TERRA);
}

/*
 * @routine C3:E59C EndingLockeOpen
 * WHAT IT DOES: Opens the scene of Locke and Celes, with Locke's name: a drifting first layer, which begins to the
 * side; no figures.
 */
void EndingLockeOpen(void)
{
    EndingSceneSetUp();
    EndingLockePictures();
    EndingSceneFromBlack();
    EndingSceneDriftIn();
    picture.layer[LAYER_1].scroll_x = -32;
    EndingSceneOpen(LOCKE);
}

/*
 * @routine C3:E635 EndingRelmOpen
 * WHAT IT DOES: Opens Relm's scene: a drifting first layer; the figures, in their other colours, come one after another
 * from a task.
 */
void EndingRelmOpen(void)
{
    EndingSceneSetUp();
    EndingRelmPictures();
    EndingSceneFromBlack();
    EndingFiguresFadeInWarm();
    EndingSceneDriftIn();
    EndingRelmFiguresStart();
    EndingSceneOpen(RELM);
}

/*
 * @routine C3:E686 EndingStragoOpen
 * WHAT IT DOES: Opens Strago's scene: the first layer stands still, but for a part of it that moves.
 */
void EndingStragoOpen(void)
{
    EndingSceneSetUp();
    EndingStragoPictures();
    EndingSceneFromBlack();
    EndingMapPiecesStrago();
    EndingSceneOpen(STRAGO);
}

/*
 * @routine C3:E6CE EndingStillSceneOpen
 * WHAT IT DOES: Opens a scene with no cast member: the picture of Strago's scene, at rest for 720 frames.
 */
void EndingStillSceneOpen(void)
{
    EndingSceneSetUp();
    EndingStragoPictures();
    EndingSceneFromBlack();
    menu_wait_frames = 720;
    EndingSceneShow();
}

/*
 * @routine C3:E711 EndingTitleSceneOpen
 * WHAT IT DOES: Opens a second scene with no cast member: the same picture, now with its moving part and a title.
 */
void EndingTitleSceneOpen(void)
{
    EndingSceneSetUp();
    EndingStragoPictures();
    EndingSceneFromBlack();
    EndingMapPiecesTitleScene();
    menu_wait_frames = 180;
    ending_names_end = false;
    EndingOneTitleStart();
    EndingSceneShow();
}

/*
 * @routine C3:E75D EndingSetzerOpen
 * WHAT IT DOES: Opens Setzer's scene: the first layer drifts the whole time, and four figures come up in a palette of
 * their own.
 */
void EndingSetzerOpen(void)
{
    enum { FRAMES_A_STEP = 2 };
    u16 *colours = &picture.colours[ENDING_COLOURS_THIRD];

    EndingSceneSetUp();
    EndingCommonFigures();
    EndingSceneFromBlack();
    MenuPaletteCopy(colours, ending_figures_black);
    MenuPaletteFadeStart(colours, ending_figures_colours[COLOURS_SETZER], FRAMES_A_STEP);
    EndingSceneDriftWhole();
    EndingSetzerFigures();
    EndingSceneOpen(SETZER);
}

/*
 * @routine C3:E7E5 EndingUmaroOpen
 * WHAT IT DOES: Opens Umaro's scene: a drifting first layer, one figure and four small ones that walk in.
 */
void EndingUmaroOpen(void)
{
    EndingSceneSetUp();
    EndingUmaroPictures();
    EndingSceneFromBlack();
    EndingFiguresFadeIn();
    EndingSceneDriftIn();
    EndingUmaroFigure();
    EndingUmaroSmallFigures();
    EndingSceneOpen(UMARO);
}
