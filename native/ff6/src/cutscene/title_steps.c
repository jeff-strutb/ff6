/* title_steps.c: the title scene, step by step: the colours, the time each step has and the tasks it starts. */
#include "cutscene/cutscene.h"
#include "cutscene/scenes.h"
#include "sound/sound.h"
#include "system/game.h"

/* Rows of colours. The near wave's four colours are the second four of the logo's row. */
enum {
    ROW_WAVE = 0, ROW_LOGO = 1, ROW_CLOUDS_1 = 2, ROW_CLOUDS_2 = 3, ROW_CLOUDS_3 = 5, ROW_CLOUDS_4 = 6,
    ROW_UPPER_TEXT = SPRITE_ROW, ROW_TEXT = SPRITE_ROW + 1, ROW_BOLTS = SPRITE_ROW + 2
};

/* Shows a text made of sprites. */
static void show_text(CutsceneList list, u8 across, u8 down)
{
    task_place(CutscenePictureStart(list), across, down);
}

/*
 * @routine F0:5093 CutsceneTitleSong
 * WHAT IT DOES: Asks for the title's song at a volume.
 */
static void CutsceneTitleSong(u8 volume)
{
    enum { TITLE_SONG = 2 };

    SoundRequest(SOUND_SONG, TITLE_SONG, volume, 0);
}

/*
 * @routine F0:507F CutsceneTitleSetUp
 * WHAT IT DOES: Prepares the title scene. Its song begins without a sound, so that it is there when the music is due.
 */
void CutsceneTitleSetUp(void)
{
    CutsceneScreenSetup();
    CutsceneTitleSong(0);
    CutsceneVariablesClear();
    CutsceneTasksClear();
    CutsceneTitleGraphics();
}

/*
 * @routine F0:5306 CutsceneTitleShowTexts
 * WHAT IT DOES: Shows sprite text on the title. The US version has two, side by side near the lower edge, and leaves
 * their colours to the caller; the Japanese version has one near the upper edge and fades its colours in.
 */
static void CutsceneTitleShowTexts(void)
{
#if JP
    show_text(LIST_TITLE_TEXT_1, 56, 31);
    CutsceneFadeStart(8, ROW_UPPER_TEXT, COLOURS_TITLE_UPPER_LETTERS);
#else
    show_text(LIST_TITLE_TEXT_1, 64, 160);
    show_text(LIST_TITLE_TEXT_2, 144, 160);
#endif
}

#if !JP
/*
 * @routine F0:5155 CutsceneNoticeStart
 * WHAT IT DOES: First step of the US version's page before the title: two sprite texts come up out of the dark and
 * stay for five seconds.
 */
void CutsceneNoticeStart(void)
{
    CutsceneTitleShowTexts();
    CutscenePaletteCopy(ROW_WAVE, COLOURS_BLACK);
    CutscenePaletteCopy(ROW_LOGO, COLOURS_BLACK);
    CutscenePaletteCopy(ROW_TEXT, COLOURS_BLACK);
    CutsceneFadeStart(1, ROW_TEXT, COLOURS_TITLE_LETTERS);
    CutsceneFadeStart(1, ROW_WAVE, COLOURS_WHITE);
    CutsceneFadeStart(1, ROW_LOGO, COLOURS_NOTICE);
    picture.layer[LAYER_1].scroll_x = SCREEN_WIDTH;     /* the screen beside the sky */
    cutscene_countdown = 300;
    cutscene_step++;
    picture.off = false;
    picture.brightness = 15;
}

/*
 * @routine F0:51A5 CutsceneNoticeWait
 * WHAT IT DOES: Last step of the page before the title: ends it when the time is up.
 */
void CutsceneNoticeWait(void)
{
    if (cutscene_countdown == 0) {
        cutscene_step = SCENE_OVER;
    }
}
#endif

/* Starts the lightning over one row of colours. */
static void start_lightning(u8 row)
{
    CutsceneTaskStart(GROUP_CLOUDS, CutsceneLightningTask)->own.lightning.row = row;
}

/*
 * @routine F0:51AE CutsceneTitleClouds
 * WHAT IT DOES: First step of the title: the clouds come up out of the dark, start to roll by and are lit by
 * lightning.
 */
void CutsceneTitleClouds(void)
{
    static const struct { u8 row; CutscenePalette colours; } clouds[] = {
        { ROW_CLOUDS_4, COLOURS_CLOUDS_6 }, { ROW_CLOUDS_1, COLOURS_CLOUDS }, { ROW_CLOUDS_2, COLOURS_CLOUDS },
        { FLICKER_ROW, COLOURS_FLICKER_1 }, { ROW_CLOUDS_3, COLOURS_CLOUDS_5 }
    };

#if JP
    CutscenePaletteCopy(ROW_UPPER_TEXT, COLOURS_WHITE);
#endif
    CutscenePaletteCopy(ROW_TEXT, COLOURS_TITLE_SPENT);
    CutscenePaletteCopy(ROW_BOLTS, COLOURS_TITLE_LETTERS);
    CutscenePaletteCopy(ROW_WAVE, COLOURS_BLACK);
    CutscenePaletteCopy(ROW_LOGO, COLOURS_TITLE_LOGO_DARK);
    for (unsigned i = 0; i < COUNT(clouds); i++) {
        CutscenePaletteCopy(clouds[i].row, COLOURS_BLACK);
    }
    for (unsigned i = 0; i < COUNT(clouds); i++) {
        CutsceneFadeStart(4, clouds[i].row, clouds[i].colours);
    }
    CutsceneTaskStart(GROUP_CLOUDS, CutsceneCloudTask);
    cutscene_countdown = 60;
    cutscene_step++;
    picture.off = false;
    picture.brightness = 15;
    start_lightning(ROW_CLOUDS_1);
    start_lightning(ROW_CLOUDS_2);
    start_lightning(ROW_CLOUDS_4);
}

/*
 * @routine F0:5280 CutsceneTitleMusic
 * WHAT IT DOES: Second step: starts the music at full volume, then leaves the clouds alone for 18 seconds.
 * HOW: The song that plays is forgotten first, or asking for the same one again would do nothing.
 */
void CutsceneTitleMusic(void)
{
    if (cutscene_countdown != 0) {
        return;
    }
    cutscene_step++;
    cutscene_countdown = 1091;
    SoundForgetPlayingSong();
    CutsceneTitleSong(SOUND_FULL);
}

/*
 * @routine F0:5297 CutsceneTitleWavesOn
 * WHAT IT DOES: Third step: the logo's place and the two layers behind it come into view, all still dark. In the
 * Japanese version the row under the logo begins to come up.
 */
void CutsceneTitleWavesOn(void)
{
    if (cutscene_countdown != 0) {
        return;
    }
    CutsceneLineScrollOn();
#if JP
    CutsceneTaskStart(GROUP_FRONT, CutsceneMapRevealTask);
#endif
    cutscene_countdown = 30;
    cutscene_step++;
}

/*
 * @routine F0:52A6 CutsceneTitleLogo
 * WHAT IT DOES: Fourth step: the logo grows up from its foot while the layers behind it wave.
 */
void CutsceneTitleLogo(void)
{
    if (cutscene_countdown != 0) {
        return;
    }
    CutsceneTaskStart(GROUP_FRONT, CutsceneWaveSideTask);
    CutsceneTaskStart(GROUP_FRONT, CutsceneWaveSlantTask);
    CutsceneTaskStart(GROUP_FRONT, CutsceneLogoGrowTask);
    CutsceneFadeStart(2, ROW_WAVE, COLOURS_TITLE_FAR);
    CutsceneFadeStart(1, ROW_LOGO, COLOURS_TITLE_LOGO);
    cutscene_countdown = 330;
    cutscene_step++;
}

/*
 * @routine F0:52E0 CutsceneTitleRest
 * WHAT IT DOES: Fifth step: gives the finished logo four seconds. In the Japanese version the first sprite text comes
 * up above it.
 */
void CutsceneTitleRest(void)
{
    if (cutscene_countdown != 0) {
        return;
    }
    cutscene_step++;
    cutscene_countdown = 240;
#if JP
    CutsceneTitleShowTexts();
#endif
}

#if JP
/*
 * @routine_jp F0:526A CutsceneTitleTextJp
 * WHAT IT DOES: Sixth step of the Japanese version: the sprite text comes up below the logo and stays for 16 seconds.
 */
void CutsceneTitleTextJp(void)
{
    if (cutscene_countdown != 0) {
        return;
    }
    cutscene_step++;
    cutscene_countdown = 960;
    show_text(LIST_TITLE_TEXT_2, 72, 168);
    CutsceneFadeStart(4, ROW_TEXT, COLOURS_TITLE_LETTERS);
}
#else
/*
 * @routine F0:52EC CutsceneTitleTexts
 * WHAT IT DOES: Sixth step of the US version: the two sprite texts come up below the logo and stay for 16 seconds.
 */
void CutsceneTitleTexts(void)
{
    if (cutscene_countdown != 0) {
        return;
    }
    cutscene_step++;
    cutscene_countdown = 960;
    CutsceneTitleShowTexts();
    CutsceneFadeStart(4, ROW_TEXT, COLOURS_TITLE_LETTERS);
}
#endif

/*
 * @routine F0:533F CutsceneTitleFadeLogo
 * WHAT IT DOES: Seventh step: the logo and the texts fade away, each at its own speed.
 */
void CutsceneTitleFadeLogo(void)
{
    if (cutscene_countdown != 0) {
        return;
    }
    cutscene_step++;
    cutscene_countdown = 256;
    CutsceneFadeStart(2, ROW_UPPER_TEXT, COLOURS_TITLE_SPENT);
    CutsceneFadeStart(4, ROW_TEXT, COLOURS_TITLE_SPENT);
    CutsceneFadeStart(8, ROW_WAVE, COLOURS_TITLE_SPENT);
    CutsceneFadeStart(8, ROW_LOGO, COLOURS_TITLE_SPENT);
}

/*
 * @routine F0:5377 CutsceneTitleTextsOff
 * WHAT IT DOES: Eighth step: takes the sprite texts away and makes one row of colours flicker.
 */
void CutsceneTitleTextsOff(void)
{
    if (cutscene_countdown != 0) {
        return;
    }
    cutscene_pictures_over = true;
    cutscene_step++;
    cutscene_countdown = 1;
    CutsceneFlickerStart();
}

/*
 * @routine F0:538A CutsceneTitleWavesOff
 * WHAT IT DOES: Ninth step: ends the waves, now that the logo has faded: the whole screen is sky again.
 */
void CutsceneTitleWavesOff(void)
{
    if (cutscene_countdown != 0) {
        return;
    }
    cutscene_step++;
    picture_lines_off_all();
    cutscene_waves_over = true;
    cutscene_pictures_over = false;
    cutscene_countdown = 928;
}

/*
 * @routine F0:539C CutsceneTitleScrollOn
 * WHAT IT DOES: Tenth step: the clouds roll on, a line every fourth frame, for as long as the countdown runs.
 */
void CutsceneTitleScrollOn(void)
{
    if (cutscene_countdown == 0) {
        cutscene_countdown = 480;
        cutscene_step++;
        return;
    }
    if (cutscene_frame_count % 4 == 0) {
        picture.layer[LAYER_1].scroll_y++;
    }
}

/*
 * @routine F0:53B5 CutsceneTitleLastWait
 * WHAT IT DOES: Eleventh step: waits for the countdown.
 */
void CutsceneTitleLastWait(void)
{
    if (cutscene_countdown == 0) {
        cutscene_step++;
    }
}

/*
 * @routine F0:53BC CutsceneTitleEnd
 * WHAT IT DOES: Last step: ends the scene and notes that no button cut it short.
 */
void CutsceneTitleEnd(void)
{
    cutscene_step = SCENE_OVER;
    menu_request.which = SCENE_RAN_TO_ITS_END;
}
