/* How each cast scene of the ending opens: pictures, colours and figures. */
#include "ff6.h"

/* Numbers of the characters, as in their records. */
enum {
    TERRA = 0, LOCKE = 1, CYAN = 2, SHADOW = 3, EDGAR = 4, STRAGO = 7,
    RELM = 8, SETZER = 9, MOG = 10, GAU = 11, GOGO = 12, UMARO = 13
};

enum { FIRST_PAUSE = 120 };

/* Colours: all black, for the palettes that will fade in. */
enum { COLOURS_BLACK = VER(0xC310F4, 0xC3115F) };

/*
 * @routine C3:E0B9 EndingSceneSetUp
 * WHAT IT DOES: Makes the screen ready for a cast scene: registers, clear maps, black colours and
 * the pictures that all scenes share.
 * HOW: Eight palettes in work RAM are made black: three of the layers' first, two later ones, and
 * the sprites' first, second and fifth.
 * WAITS: no; the screen is off.
 * Entry: A is the character's number, kept at $28. Exit: nothing.
 */
void EndingSceneSetUp(u8 a)
{
    static const u16 palettes[] = {
        0x3049, 0x3069, 0x3089, 0x30E9, 0x3109, 0x3149, 0x3169, 0x31C9
    };
    unsigned int i;

    wr8(menu_chosen_number, a);
    EndingPlainSceneRegisters();
    MenuClearLayer3();
    (void)MenuClearLayer2();
    for (i = 0; i < sizeof palettes / sizeof palettes[0]; i++) {
        MenuPaletteCopy(BANK(COLOURS_BLACK), PTR(COLOURS_BLACK), palettes[i]);
    }
    EndingSceneLetters();
    EndingSceneSharedPictures();
}

/*
 * @routine C3:E123 EndingSceneOpen
 * WHAT IT DOES: Ends the opening of a scene with a cast member: makes the names and shows the
 * screen.
 * HOW: Clears $47, so that the names' tasks run; starts the word "as", draws the player's own
 * name and sends the third layer's map with bit 0 of $45 off for the time of it, and starts the
 * full name.
 * WAITS: for the vertical blank, in the showing of the screen.
 * Entry: the character's number at $28. Exit: nothing.
 */
void EndingSceneOpen(void)
{
    enum { NAME_LOOK = 0x2C };

    wr8(ending_names_end, 0);
    EndingWordAsStart();
    wr8(menu_text_attribute, NAME_LOOK);
    EndingOwnNameLoad();
    clear8(menu_mode_flags, 1);
    MenuSendVideoSecond();
    set8(menu_mode_flags, 1);
    EndingFullNameStart();
    EndingSceneShow();
}

/*
 * @routine C3:E13D EndingSceneShow
 * WHAT IT DOES: Goes to the scene's next step and shows the screen.
 * HOW: Sets the two maps that each vertical blank sends, and counts the step at $26 up.
 * WAITS: for the vertical blank, in the showing of the screen.
 * Entry: nothing. Exit: nothing.
 */
void EndingSceneShow(void)
{
    EndingSceneMapsToSend();
    (void)inc8(menu_step);
    EndingShowNow();
}

/*
 * @routine C3:E26E EndingShadowOpen
 * WHAT IT DOES: Opens Shadow's scene.
 * HOW: His picture, the colours of scene and figures, a drifting first layer and one figure.
 * WAITS: for the vertical blank at the end.
 * Entry: nothing. Exit: nothing; 120 frames to the next step.
 */
void EndingShadowOpen(void)
{
    EndingSceneSetUp(SHADOW);
    EndingShadowPictures();
    EndingSceneFromBlack();
    EndingFiguresFadeIn();
    EndingSceneDriftIn();
    wr16(menu_wait_frames, FIRST_PAUSE);
    EndingShadowFigure();
    EndingSceneOpen();
}

/*
 * @routine C3:E2F8 EndingCyanOpen
 * WHAT IT DOES: Opens Cyan's scene.
 * HOW: The first layer begins 72 dots to the side and drifts the whole time; the figures come one
 * after another from a task.
 * WAITS: for the vertical blank at the end.
 * Entry: nothing. Exit: nothing; 120 frames to the next step.
 */
void EndingCyanOpen(void)
{
    EndingSceneSetUp(CYAN);
    EndingCyanPictures();
    EndingSceneFromBlack();
    EndingFiguresFadeInWarm();
    wr16(menu_layer1_across, (u16)-72);
    EndingSceneDriftWhole();
    EndingCyanFiguresStart();
    wr16(menu_wait_frames, FIRST_PAUSE);
    EndingSceneOpen();
}

/*
 * @routine C3:E34B EndingEdgarOpen
 * WHAT IT DOES: Opens the scene of Edgar and Sabin, with Edgar's name.
 * HOW: The first layer stands still; one figure crosses by a task of its own.
 * WAITS: for the vertical blank at the end.
 * Entry: nothing. Exit: nothing; 120 frames to the next step.
 */
void EndingEdgarOpen(void)
{
    EndingSceneSetUp(EDGAR);
    EndingEdgarPictures();
    EndingSceneFromBlack();
    EndingFiguresFadeIn();
    EndingEdgarFigureStart();
    wr16(menu_wait_frames, FIRST_PAUSE);
    EndingSceneOpen();
}

/*
 * @routine C3:E3E1 EndingMogOpen
 * WHAT IT DOES: Opens Mog's scene.
 * HOW: Drifting first layer, one figure and four small ones.
 * WAITS: for the vertical blank at the end.
 * Entry: nothing. Exit: nothing; 120 frames to the next step.
 */
void EndingMogOpen(void)
{
    EndingSceneSetUp(MOG);
    EndingMogPictures();
    EndingSceneFromBlack();
    EndingFiguresFadeIn();
    EndingSceneDriftIn();
    EndingMogFigures();
    wr16(menu_wait_frames, FIRST_PAUSE);
    EndingSceneOpen();
}

/*
 * @routine C3:E432 EndingGogoOpen
 * WHAT IT DOES: Opens Gogo's scene.
 * HOW: The first layer drifts the whole time. A task of its own fades the figure's colours in and
 * out again. An original bug: the task's first pause, 180 frames, is meant to be stored but is
 * loaded instead, so the pause is what the slot held.
 * WAITS: for the vertical blank at the end.
 * Entry: nothing. Exit: nothing; 120 frames to the next step.
 */
void EndingGogoOpen(void)
{
    u16 task;

    EndingSceneSetUp(GOGO);
    EndingGogoPictures();
    EndingSceneFromBlack();
    EndingSceneDriftWhole();
    EndingGogoFigure();
    task = MenuTaskStart(2, at_EndingGogoColoursTask).x;
    (void)rd8(menu_task_counter + task);
    wr16(menu_wait_frames, FIRST_PAUSE);
    EndingSceneOpen();
}

/*
 * @routine C3:E4FA EndingGauOpen
 * WHAT IT DOES: Opens Gau's scene.
 * HOW: Drifting first layer; the figure comes only with the full name.
 * WAITS: for the vertical blank at the end.
 * Entry: nothing. Exit: nothing; 120 frames to the next step.
 */
void EndingGauOpen(void)
{
    EndingSceneSetUp(GAU);
    EndingGauPictures();
    EndingSceneFromBlack();
    EndingFiguresFadeIn();
    EndingSceneDriftIn();
    wr16(menu_wait_frames, FIRST_PAUSE);
    EndingSceneOpen();
}

/*
 * @routine C3:E54B EndingTerraOpen
 * WHAT IT DOES: Opens Terra's scene.
 * HOW: Drifting first layer, the figures in their other colours; the figure comes only with the
 * full name.
 * WAITS: for the vertical blank at the end.
 * Entry: nothing. Exit: nothing; 120 frames to the next step.
 */
void EndingTerraOpen(void)
{
    EndingSceneSetUp(TERRA);
    EndingTerraPictures();
    EndingSceneFromBlack();
    EndingFiguresFadeInWarm();
    EndingSceneDriftIn();
    wr16(menu_wait_frames, FIRST_PAUSE);
    EndingSceneOpen();
}

/*
 * @routine C3:E59C EndingLockeOpen
 * WHAT IT DOES: Opens the scene of Locke and Celes, with Locke's name.
 * HOW: Drifting first layer, which begins 32 dots to the side; no figures.
 * WAITS: for the vertical blank at the end.
 * Entry: nothing. Exit: nothing; 120 frames to the next step.
 */
void EndingLockeOpen(void)
{
    EndingSceneSetUp(LOCKE);
    EndingLockePictures();
    EndingSceneFromBlack();
    EndingSceneDriftIn();
    wr16(menu_layer1_across, (u16)-32);
    wr16(menu_wait_frames, FIRST_PAUSE);
    EndingSceneOpen();
}

/*
 * @routine C3:E635 EndingRelmOpen
 * WHAT IT DOES: Opens Relm's scene.
 * HOW: Drifting first layer; the figures, in their other colours, come one after another from a
 * task.
 * WAITS: for the vertical blank at the end.
 * Entry: nothing. Exit: nothing; 120 frames to the next step.
 */
void EndingRelmOpen(void)
{
    EndingSceneSetUp(RELM);
    EndingRelmPictures();
    EndingSceneFromBlack();
    EndingFiguresFadeInWarm();
    EndingSceneDriftIn();
    EndingRelmFiguresStart();
    wr16(menu_wait_frames, FIRST_PAUSE);
    EndingSceneOpen();
}

/*
 * @routine C3:E686 EndingStragoOpen
 * WHAT IT DOES: Opens Strago's scene.
 * HOW: The first layer stands still, with a part of its map that changes from picture to picture.
 * WAITS: for the vertical blank at the end.
 * Entry: nothing. Exit: nothing; 120 frames to the next step.
 */
void EndingStragoOpen(void)
{
    EndingSceneSetUp(STRAGO);
    EndingStragoPictures();
    EndingSceneFromBlack();
    EndingMapPiecesStrago();
    wr16(menu_wait_frames, FIRST_PAUSE);
    EndingSceneOpen();
}

/*
 * @routine C3:E6CE EndingStillSceneOpen
 * WHAT IT DOES: Opens a scene with no cast member: the picture of Strago's scene, at rest.
 * HOW: What stands in A, twice the number of the ending's step, is taken for the character's
 * number; nothing looks at it.
 * WAITS: for the vertical blank at the end.
 * Entry: A as the ending's loop has it. Exit: nothing; 720 frames to the next step.
 */
void EndingStillSceneOpen(u8 a)
{
    EndingSceneSetUp(a);
    EndingStragoPictures();
    EndingSceneFromBlack();
    wr16(menu_wait_frames, 720);
    EndingSceneShow();
}

/*
 * @routine C3:E711 EndingTitleSceneOpen
 * WHAT IT DOES: Opens a second scene with no cast member: the same picture, now with its moving
 * part and a title.
 * HOW: As the first; the title's task needs $47 clear.
 * WAITS: for the vertical blank at the end.
 * Entry: A as the ending's loop has it. Exit: nothing; 180 frames to the next step.
 */
void EndingTitleSceneOpen(u8 a)
{
    EndingSceneSetUp(a);
    EndingStragoPictures();
    EndingSceneFromBlack();
    EndingMapPiecesTitleScene();
    wr16(menu_wait_frames, 180);
    wr8(ending_names_end, 0);
    EndingOneTitleStart();
    EndingSceneShow();
}

/*
 * @routine C3:E75D EndingSetzerOpen
 * WHAT IT DOES: Opens Setzer's scene.
 * HOW: The first layer drifts the whole time. Four figures have a sprite palette of their own, the
 * third, which is made black and faded in here.
 * WAITS: for the vertical blank at the end.
 * Entry: nothing. Exit: nothing; 120 frames to the next step.
 */
void EndingSetzerOpen(void)
{
    enum { PALETTE_THIRD = 0x3189, COLOURS = VER(0xC29774, 0xC2976C) };

    EndingSceneSetUp(SETZER);
    EndingCommonFigures();
    EndingSceneFromBlack();
    MenuPaletteCopy(BANK(COLOURS_BLACK), PTR(COLOURS_BLACK), PALETTE_THIRD);
    wr8(menu_scratch_bank_2, BANK(COLOURS));
    wr16(menu_scratch_address_1, PALETTE_THIRD);
    wr16(menu_scratch_address_2, PTR(COLOURS));
    MenuPaletteFadeStart(2, PTR(COLOURS), PALETTE_THIRD);
    EndingSceneDriftWhole();
    EndingSetzerFigures();
    wr16(menu_wait_frames, FIRST_PAUSE);
    EndingSceneOpen();
}

/*
 * @routine C3:E7E5 EndingUmaroOpen
 * WHAT IT DOES: Opens Umaro's scene.
 * HOW: Drifting first layer, one figure and four small ones that walk in.
 * WAITS: for the vertical blank at the end.
 * Entry: nothing. Exit: nothing; 120 frames to the next step.
 */
void EndingUmaroOpen(void)
{
    EndingSceneSetUp(UMARO);
    EndingUmaroPictures();
    EndingSceneFromBlack();
    EndingFiguresFadeIn();
    EndingSceneDriftIn();
    EndingUmaroFigure();
    EndingUmaroSmallFigures();
    wr16(menu_wait_frames, FIRST_PAUSE);
    EndingSceneOpen();
}
