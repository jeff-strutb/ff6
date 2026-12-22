/* The title scene, step by step: the palettes, the countdowns and the tasks each step starts. */
#include "ff6.h"

/* Palettes in the program's own data, 16 colours each. */
enum {
    WHITE_COLOURS = VER(0x7445, 0x73D1),
    BLACK_COLOURS = VER(0x7465, 0x73F1)
};

/* Shows sprites: a task that plays a list of pictures at a place on the screen. */
static void show_sprites(u16 pictures, u8 across, u8 down)
{
    u16 task = CutsceneTaskStart(0, at_CutscenePictureTask).x;

    wr16(cutscene_task_list + task, pictures);
    wr8(cutscene_task_x + 1 + task, across);
    wr8(cutscene_task_y + 1 + task, down);
}

/* Fades the 16 colours at `row` towards those at `target`, a shade every wait + 1 frames. */
static void fade_row(u16 row, u16 target, u8 wait)
{
    CutsceneFadeStart(wait, row, target);
}

/*
 * @routine F0:507F CutsceneTitleSetUp
 * WHAT IT DOES: Prepares the title scene.
 * HOW: Registers, the scene's song at volume 0, the program's variables, empty video memory, empty task
 * list, then the graphics.
 * WAITS: as the sound request does.
 * Entry: nothing. Exit: nothing.
 */
void CutsceneTitleSetUp(void)
{
    CutsceneScreenSetup();
    CutsceneTitleSong(0);
    CutsceneVariablesClear();
    CutsceneVideoClear();
    CutsceneTasksClear();
    CutsceneTitleGraphics();
}

/*
 * @routine F0:5093 CutsceneTitleSong
 * WHAT IT DOES: Asks for the title's song at a volume.
 * HOW: Command $10 to the sound program, song 2.
 * WAITS: as the sound request does.
 * Entry: the volume. Exit: nothing.
 */
void CutsceneTitleSong(u8 volume)
{
    enum { PLAY_SONG = 0x10, TITLE_SONG = 0x02 };

    wr8(sound_operand_2, volume);
    wr8(sound_command, PLAY_SONG);
    wr8(sound_operand_1, TITLE_SONG);
    SoundDoorRequest();
}

#if !JP
/*
 * @routine F0:5155 CutsceneNoticeStart
 * WHAT IT DOES: First step of the US version's page before the title: two sprite texts come up out of
 * the dark and stay for five seconds.
 * HOW: Three rows of colours go black and are faded in; layer 1 is scrolled a screen aside. 300 frames.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void CutsceneNoticeStart(void)
{
    CutsceneTitleShowTexts();
    CutscenePaletteCopy(0x3000, BLACK_COLOURS);
    CutscenePaletteCopy(0x3020, BLACK_COLOURS);
    CutscenePaletteCopy(0x3120, BLACK_COLOURS);
    fade_row(0x3120, 0x7B43, 1);
    fade_row(0x3000, WHITE_COLOURS, 1);
    fade_row(0x3020, 0x5135, 1);
    wr16(cutscene_layer1_scroll_x, 0x0100);
    wr16(cutscene_countdown, 300);
    inc8(cutscene_step);
    wr8(cutscene_brightness, 0x0F);
}

/*
 * @routine F0:51A5 CutsceneNoticeWait
 * WHAT IT DOES: Last step of the page before the title: ends it when the time is up.
 * HOW: $FF as the step ends the loop.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void CutsceneNoticeWait(void)
{
    if (rd16(cutscene_countdown) == 0) {
        wr8(cutscene_step, 0xFF);
    }
}
#endif

/* Starts the lightning over one row of colours. */
static void start_lightning(u16 row)
{
    u16 task = CutsceneTaskStart(1, at_CutsceneLightningTask).x;

    wr16(cutscene_task_speed_x + 1 + task, row);
}

/*
 * @routine F0:51AE CutsceneTitleClouds
 * WHAT IT DOES: First step of the title: the clouds come up out of the dark, start to roll by and are lit
 * by lightning.
 * HOW: Sets the rows of colours, five of them black, and fades those five in, a shade every five frames.
 * One task moves the clouds, three make the lightning, each on a row of its own. 60 frames.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void CutsceneTitleClouds(void)
{
    static const u16 cloud_rows[5] = { 0x30C0, 0x3040, 0x3060, 0x30E0, 0x30A0 };
    static const u16 cloud_colours[5] = {
        VER(0x7C03, 0x7BC5), VER(0x7C23, 0x7BE5), VER(0x7C23, 0x7BE5),
        VER(0x7C43, 0x7C05), VER(0x7BE3, 0x7BA5)
    };
    int i;

#if JP
    CutscenePaletteCopy(0x3100, WHITE_COLOURS);
#endif
    CutscenePaletteCopy(0x3120, VER(0x7B63, 0x7B25));
    CutscenePaletteCopy(0x3140, VER(0x7B43, 0x7B05));
    CutscenePaletteCopy(0x3000, BLACK_COLOURS);
    CutscenePaletteCopy(0x3020, VER(0x7BC3, 0x7B85));
    for (i = 0; i < 5; i++) {
        CutscenePaletteCopy(cloud_rows[i], BLACK_COLOURS);
    }
    for (i = 0; i < 5; i++) {
        fade_row(cloud_rows[i], cloud_colours[i], 4);
    }
    CutsceneTaskStart(1, at_CutsceneCloudTask);
    wr16(cutscene_countdown, 60);
    inc8(cutscene_step);
    wr8(cutscene_brightness, 0x0F);
    start_lightning(0x3040);
    start_lightning(0x3060);
    start_lightning(0x30C0);
}

/*
 * @routine F0:5280 CutsceneTitleMusic
 * WHAT IT DOES: Second step: starts the music at full volume, then leaves the clouds alone for 18 seconds.
 * HOW: The song playing is set to none first, or the request for the same song would do nothing. 1091
 * frames.
 * WAITS: as the sound request does.
 * Entry: nothing. Exit: nothing.
 */
void CutsceneTitleMusic(void)
{
    if (rd16(cutscene_countdown) != 0) {
        return;
    }
    inc8(cutscene_step);
    wr16(cutscene_countdown, 0x0443);
    wr8(sound_playing_song, 0xFF);
    CutsceneTitleSong(0xFF);
}

/*
 * @routine F0:5297 CutsceneTitleWavesOn
 * WHAT IT DOES: Third step: turns on the scrolling line by line for the logo and the two layers behind it.
 * HOW: Sets up its three transfers, one for each layer. The Japanese version also starts a task that sends
 * a piece of the map, a cell more each frame. 30 frames.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void CutsceneTitleWavesOn(void)
{
    if (rd16(cutscene_countdown) != 0) {
        return;
    }
    CutsceneLineScrollOn();
#if JP
    CutsceneTaskStart(0, at_CutsceneWaveSideTask);
#endif
    wr16(cutscene_countdown, 30);
    inc8(cutscene_step);
}

/*
 * @routine F0:52A6 CutsceneTitleLogo
 * WHAT IT DOES: Fourth step: the logo grows up from its foot while the layers behind it wave.
 * HOW: Starts the waves of layers 2 and 3 and the stretching of layer 1, and fades two rows of colours in.
 * 330 frames.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void CutsceneTitleLogo(void)
{
    if (rd16(cutscene_countdown) != 0) {
        return;
    }
#if JP
    CutsceneTaskStart(0, at_CutsceneWaveSideTaskJp);
#else
    CutsceneTaskStart(0, at_CutsceneWaveSideTask);
#endif
    CutsceneTaskStart(0, at_CutsceneWaveSlantTask);
    CutsceneTaskStart(0, at_CutsceneLogoGrowTask);
    fade_row(0x3000, VER(0x7B83, 0x7B45), 2);
    fade_row(0x3020, VER(0x7BA3, 0x7B65), 1);
    wr16(cutscene_countdown, 330);
    inc8(cutscene_step);
}

/*
 * @routine F0:52E0 CutsceneTitleRest
 * WHAT IT DOES: Fifth step: gives the finished logo four seconds. In the Japanese version the first sprite
 * text comes up above it.
 * HOW: 240 frames. The Japanese version has no return of its own: it runs on into the routine that shows
 * the text, and its way out while waiting is that routine's return.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void CutsceneTitleRest(void)
{
    if (rd16(cutscene_countdown) != 0) {
#if JP
        CutsceneTitleRestReturn();
#endif
        return;
    }
    inc8(cutscene_step);
    wr16(cutscene_countdown, 240);
#if JP
    CutsceneTitleShowTexts();
#endif
}

#if !JP
/*
 * @routine F0:52EC CutsceneTitleTexts
 * WHAT IT DOES: Sixth step of the US version: the two sprite texts come up below the logo.
 * HOW: Starts them and fades their colours in, a shade every five frames. 960 frames.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void CutsceneTitleTexts(void)
{
    if (rd16(cutscene_countdown) != 0) {
        return;
    }
    inc8(cutscene_step);
    wr16(cutscene_countdown, 960);
    CutsceneTitleShowTexts();
    fade_row(0x3120, 0x7B43, 4);
}
#endif

/*
 * @routine F0:5306 CutsceneTitleShowTexts
 * WHAT IT DOES: Shows sprite text on the title. The US version has two, side by side near the lower edge,
 * and leaves their colours to the caller; the Japanese version has one near the upper edge and fades its
 * colours in.
 * HOW: A sprite task each, with its list of pictures and its place. The Japanese fade takes a shade every
 * nine frames.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void CutsceneTitleShowTexts(void)
{
#if JP
    show_sprites(0x79F6, 0x38, 0x1F);
    fade_row(0x3100, 0x7AE5, 8);
#else
    show_sprites(0x7A5C, 0x40, 0xA0);
    show_sprites(0x7A5F, 0x90, 0xA0);
#endif
}

#if JP
/*
 * @routine_jp F0:5269 CutsceneTitleRestReturn
 * WHAT IT DOES: Nothing: the return at the end of the routine before it, which the fifth step uses too.
 * HOW: A return alone.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void CutsceneTitleRestReturn(void)
{
}

/*
 * @routine_jp F0:526A CutsceneTitleTextJp
 * WHAT IT DOES: Sixth step of the Japanese version: the sprite text comes up below the logo.
 * HOW: Starts it and fades its colours in, a shade every five frames. 960 frames.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void CutsceneTitleTextJp(void)
{
    if (rd16(cutscene_countdown) != 0) {
        return;
    }
    inc8(cutscene_step);
    wr16(cutscene_countdown, 960);
    show_sprites(0x79F9, 0x48, 0xA8);
    fade_row(0x3120, 0x7B05, 4);
}
#endif

/*
 * @routine F0:533F CutsceneTitleFadeLogo
 * WHAT IT DOES: Seventh step: the logo and the texts fade away.
 * HOW: Fades their four rows to the dark colours, each at its own speed. 256 frames.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void CutsceneTitleFadeLogo(void)
{
    enum { SPENT_COLOURS = VER(0x7B63, 0x7B25) };

    if (rd16(cutscene_countdown) != 0) {
        return;
    }
    inc8(cutscene_step);
    wr16(cutscene_countdown, 0x0100);
    fade_row(0x3100, SPENT_COLOURS, 2);
    fade_row(0x3120, SPENT_COLOURS, 4);
    fade_row(0x3000, SPENT_COLOURS, 8);
    fade_row(0x3020, SPENT_COLOURS, 8);
}

/*
 * @routine F0:5377 CutsceneTitleTextsOff
 * WHAT IT DOES: Eighth step: takes the sprite texts away and makes one row of colours flicker.
 * HOW: Bit 6 of $33 ends every sprite task that moves by itself. One frame.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void CutsceneTitleTextsOff(void)
{
    enum { SPRITES_OVER = 0x40 };

    if (rd16(cutscene_countdown) != 0) {
        return;
    }
    set8(cutscene_task_signals, SPRITES_OVER);
    inc8(cutscene_step);
    wr16(cutscene_countdown, 1);
    CutsceneFlickerStart();
}

/*
 * @routine F0:538A CutsceneTitleWavesOff
 * WHAT IT DOES: Ninth step: ends the waves, now that the logo has faded.
 * HOW: Turns the line by line transfers off; $80 in $33 ends the two wave tasks. 928 frames.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void CutsceneTitleWavesOff(void)
{
    enum { WAVES_OVER = 0x80 };

    if (rd16(cutscene_countdown) != 0) {
        return;
    }
    inc8(cutscene_step);
    wr8(cutscene_line_channels, 0);
    wr8(cutscene_task_signals, WAVES_OVER);
    wr16(cutscene_countdown, 0x03A0);
}

/*
 * @routine F0:539C CutsceneTitleScrollOn
 * WHAT IT DOES: Tenth step: scrolls layer 1 on for as long as the countdown runs.
 * HOW: A line every fourth frame. When the countdown is over the next step gets 480 frames.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void CutsceneTitleScrollOn(void)
{
    if (rd16(cutscene_countdown) == 0) {
        wr16(cutscene_countdown, 480);
        inc8(cutscene_step);
        return;
    }
    if ((rd8(cutscene_frame_count) & 3) == 0) {
        inc16(cutscene_layer1_scroll_y);
    }
}

/*
 * @routine F0:53B5 CutsceneTitleLastWait
 * WHAT IT DOES: Eleventh step: waits for the countdown.
 * HOW: Goes to the last step when it is 0.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void CutsceneTitleLastWait(void)
{
    if (rd16(cutscene_countdown) == 0) {
        inc8(cutscene_step);
    }
}

/*
 * @routine F0:53BC CutsceneTitleEnd
 * WHAT IT DOES: Last step: ends the scene and notes that no button cut it short.
 * HOW: $FF as the step ends the loop; $0200 becomes 0.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void CutsceneTitleEnd(void)
{
    wr8(cutscene_step, 0xFF);
    wr8(menu_request, 0);
}
