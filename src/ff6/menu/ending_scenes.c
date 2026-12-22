/*
 * The ending's later scenes: each one sets up its ground, colours, sprites and credits, then waits out
 * its time.
 */
#include "ff6.h"

/*
 * $26 is the state of the ending, $20 the frames it still waits. A scene's camera is $C3 (the way it looks,
 * 256 to a turn), $C5 (its height) and $C7 (how fast the ground nears from line to line); $CF counts the
 * scene's frames for the credits. Sprite tasks have a word in each of the tables from $3249 on: $32C9 and
 * $35CA the list of pictures and its bank, $33CA the place across, $344A down, $354A the middle a swaying
 * sprite moves about.
 */
enum {
    STATE_FADE_OUT = 0,
    STATE_WAIT_FOR_END = 3,
    STATE_OVER = 0xFF,
    LISTS_BANK = 0xC2,
    COLOUR_ROW_0 = 0x3049,
    COLOUR_ROW_12 = 0x31C9,
    COLOUR_ROW_13 = 0x31E9,
    GROUP_FRONT = 0,
    GROUP_SECOND = 1,
    GROUP_THIRD = 2,
    GROUP_BACK = 3
};

static void start_task(u8 group, u16 routine)
{
    (void)MenuTaskStart(group, routine);
}

static void set_pictures(u16 slot, u16 list)
{
    wr16(menu_task_animation + slot, list);
    wr8(menu_task_animation_bank + slot, LISTS_BANK);
}

static void restart_scene_clock(void)
{
    wr16(ending_scene_frame, rd16(zero_word));
}

/*
 * @routine C3:C9CD EndingSceneDesignersOpen
 * WHAT IT DOES: Sets up the scene in which the sound programmer and the graphic designers are named.
 * HOW: Builds the ground and its tables, sets the camera, starts six swaying sprites, a large one that
 * bobs and one that stands, the credits, the camera's recorded moves and the backdrop's slow slide, and
 * leaves the next state to wait $4B0 frames.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EndingSceneDesignersOpen(void)
{
    enum { BOBBING = VER(0x8BB1, 0x8BA1), STANDING = VER(0x8BEC, 0x8BDC), MOVES = VER(0x8B36, 0x8B26) };
    u16 slot;

    EndingGroundSceneRegisters();
    EndingAddToLayer1();
    EndingGroundDesigners();
    EndingBackdropOpen();
    EndingHazeTable();
    EndingHazeLayersTable();
    EndingSceneColours();
    wr16(menu_layer2_down, 0x0028);
    wr16(ending_ground_angle, 0xFF6D);
    wr16(ending_ground_step, 0x034C);
    wr16(ending_ground_distance, 0xFD00);
    EndingGroundTables();
#if JP
    EndingMatrixFirstLine();
#endif
    EndingSwayersSecondSet();

    slot = MenuTaskStart(GROUP_THIRD, at_EndingBobberTask).x;
    set_pictures(slot, BOBBING);
    wr8(menu_task_across + slot, 0x78);
    wr8(menu_task_down + slot, 0x58);
    slot = EndingFigureStart();
    set_pictures(slot, STANDING);
    wr8(menu_task_across + slot, 0x80);
    wr8(menu_task_down + slot, 0x80);

    EndingGroundColours();
    EndingTextsDesigners();
    restart_scene_clock();
    start_task(GROUP_THIRD, at_EndingCreditsDesigners);
    EndingMovesStart(LISTS_BANK, MOVES);
    start_task(GROUP_BACK, at_EndingBackdropSlideBack);
    EndingCameraStart();
    (void)inc8(menu_step);
    wr16(menu_wait_frames, 0x04B0);
    EndingLightenStart();
}

/*
 * @routine C3:CA71 EndingBackdropOpen
 * WHAT IT DOES: Brings in what the scenes with a backdrop above the ground share: the camera at rest, the
 * backdrop, the split of the screen and the colours.
 * HOW: Four routines, then the backdrop's sixteen colours into the first row at $3049.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EndingBackdropOpen(void)
{
    EndingCameraReset();
    EndingSendBackdrop();
    EndingSplitTable();
    EndingCreditColoursBlack();
    MenuPaletteCopy(LISTS_BANK, VER(0x953C, 0x9534), COLOUR_ROW_0);
}

/*
 * @routine C3:CA8C EndingSceneDesignersEnd
 * WHAT IT DOES: Once the designers' scene has had its time, lets a sprite fly a great arc over it and goes on
 * to the scene's end.
 * HOW: Does nothing until $20 is 0; then the state is 3, which waits for $708 frames more.
 * WAITS: no; the wait is counted by the vertical blank.
 * Entry: nothing. Exit: nothing.
 */
void EndingSceneDesignersEnd(void)
{
    if (rd16(menu_wait_frames) != 0) {
        return;
    }
    wr8(menu_step, STATE_WAIT_FOR_END);
    wr16(menu_wait_frames, 0x0708);
    start_task(GROUP_SECOND, at_EndingArcTask);
}

/*
 * @routine C3:CABE EndingWaitThenOver
 * WHAT IT DOES: Ends the ending's loop once the time at $20 has run out.
 * HOW: State $FF makes the loop return.
 * WAITS: no; the wait is counted by the vertical blank.
 * Entry: nothing. Exit: nothing.
 */
void EndingWaitThenOver(void)
{
    if (rd16(menu_wait_frames) == 0) {
        wr8(menu_step, STATE_OVER);
    }
}

/*
 * @routine C3:CD17 EndingSceneEngineersOpen
 * WHAT IT DOES: Sets up the scene in which the sound and system engineers are named.
 * HOW: As the designers' scene, with another way to look, the third set of six swaying sprites, one large
 * sprite that sways up and down about line $58, and the backdrop sliding the other way.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EndingSceneEngineersOpen(void)
{
    enum { SWAYING = VER(0x8C25, 0x8C15), MOVES = VER(0x8B39, 0x8B29) };
    u16 slot;

    EndingGroundSceneRegisters();
    EndingAddToLayer1();
    EndingGroundSea();
    EndingBackdropOpen();
    EndingHazeTable();
    EndingHazeLayersTable();
    EndingSceneColours();
    wr16(menu_layer2_down, 0x0028);
    wr16(ending_ground_angle, 0xFFCD);
    wr16(ending_ground_step, 0x030B);
    wr16(ending_ground_distance, 0xF000);
    EndingGroundTables();
#if JP
    EndingMatrixFirstLine();
#endif
    EndingGroundColours();
    EndingSwayersThirdSet();

    slot = EndingFloaterStart();
    set_pictures(slot, SWAYING);
    wr8(menu_task_across + slot, 0x78);
    wr8(menu_task_bar_step + slot, 0x58);
    EndingMovesStart(LISTS_BANK, MOVES);

    EndingTextsEngineers();
    restart_scene_clock();
    start_task(GROUP_THIRD, at_EndingCreditsEngineers);
    start_task(GROUP_BACK, at_EndingBackdropSlideOn);
    EndingCameraStart();
    (void)inc8(menu_step);
    wr16(menu_wait_frames, 0x04B0);
    EndingLightenStart();
}

/*
 * @routine C3:CDA0 EndingSceneEngineersEnd
 * WHAT IT DOES: Once the engineers' scene has had its time, sends four flying sprites through it and goes on
 * to the scene's end.
 * HOW: Does nothing until $20 is 0; then the state is 3, which waits for $708 frames more, and four tasks
 * start, each from its own place.
 * WAITS: no; the wait is counted by the vertical blank.
 * Entry: nothing. Exit: nothing.
 */
void EndingSceneEngineersEnd(void)
{
    static const u8 start[4][2] = { { 0x00, 0x50 }, { 0x18, 0x40 }, { 0x40, 0x68 }, { 0x10, 0x48 } };
    int i;

    if (rd16(menu_wait_frames) != 0) {
        return;
    }
    wr8(menu_step, STATE_WAIT_FOR_END);
    wr16(menu_wait_frames, 0x0708);
    for (i = 0; i < 4; i++) {
        u16 slot = EndingFlyerStart();

        wr8(menu_task_across + slot, start[i][0]);
        wr8(menu_task_down + slot, start[i][1]);
    }
}

/*
 * @routine C3:CEA6 EndingSceneThanksOpen
 * WHAT IT DOES: Sets up the scene with the test coordinators and the special thanks.
 * HOW: The ground alone, seen from a height of $1800, with the credits and the camera's recorded moves;
 * then state 3 waits for $E10 frames.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EndingSceneThanksOpen(void)
{
    enum { MOVES = VER(0x8AFA, 0x8AEA) };

    EndingGroundSceneRegisters();
    EndingAddToLayer1();
    EndingGroundSea();
    EndingCameraReset();
    EndingGroundWholeChannels();
    wr16(ending_ground_distance, 0x1800);
    EndingGroundTables();
#if JP
    EndingMatrixFirstLine();
#endif
    EndingCreditColoursBlack();
    EndingGroundColours();
    EndingMovesStart(LISTS_BANK, MOVES);
    EndingTextsThanks();
    restart_scene_clock();
    start_task(GROUP_THIRD, at_EndingCreditsThanks);
    EndingCameraStart();
    wr8(menu_step, STATE_WAIT_FOR_END);
    wr16(menu_wait_frames, 0x0E10);
    EndingLightenStart();
}

/*
 * @routine C3:CEEC EndingSceneLastNamesOpen
 * WHAT IT DOES: Sets up the scene with the last names of the credits.
 * HOW: The ground and the backdrop, a low camera that creeps forward, two pairs of swaying sprites, the
 * nearer ones further apart, and one more at the left; then state 3 waits for $8AC frames.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EndingSceneLastNamesOpen(void)
{
    enum { AT_LEFT = VER(0x8C60, 0x8C50) };
    u16 slot;

    EndingGroundSceneRegisters();
    EndingGroundSea();
    EndingSendExtraSprites();
    EndingBackdropOpen();
    EndingHazeTable();
    EndingHazeLayersTable();
    wr16(ending_ground_distance, 0x0100);
    wr16(ending_ground_step, 0x02DC);
    EndingGroundTables();
#if JP
    EndingMatrixFirstLine();
#endif
    wr16(menu_layer2_down, 0x0010);
    EndingCreditColoursBlack();
    EndingSceneColours();
    EndingGroundColours();
    EndingTextsLastNames();
    restart_scene_clock();
    start_task(GROUP_THIRD, at_EndingCreditsLastNames);
    start_task(GROUP_FRONT, at_EndingCreepForward);

    slot = EndingPairLeftStart();
    wr8(menu_task_bar_step + slot, 0x14);
    wr8(menu_task_across + slot, 0x44);
    slot = EndingPairRightStart();
    wr8(menu_task_bar_step + slot, 0x14);
    wr8(menu_task_across + slot, 0xAC);
    slot = EndingPairLeftStart();
    wr8(menu_task_bar_step + slot, 0xE8);
    wr8(menu_task_across + slot, 0x60);
    slot = EndingPairRightStart();
    wr8(menu_task_bar_step + slot, 0xE8);
    wr8(menu_task_across + slot, 0x90);
    slot = EndingFloaterStart();
    set_pictures(slot, AT_LEFT);
    wr8(menu_task_across + slot, 0x48);
    wr8(menu_task_bar_step + slot, 0xF8);

    wr8(menu_step, STATE_WAIT_FOR_END);
    wr16(menu_wait_frames, 0x08AC);
    EndingLightenStart();
}

/*
 * @routine C3:D02F EndingSceneRecedeOpen
 * WHAT IT DOES: Sets up the scene in which the ground, at first seen from quite near, draws away.
 * HOW: The picture outside the ground's map is left empty (bit 7 of M7SEL). The turning tables are not used:
 * both sizes in the matrix start at 1 of 256, and a task lets them grow. Another task flickers two tiles.
 * The next state waits $96 frames.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EndingSceneRecedeOpen(void)
{
    enum { EMPTY_OUTSIDE = 0x80, DRAW_AWAY = VER(0xD122, 0xE0A6) };

    EndingGroundSceneRegisters();
    EndingAddToLayer1();
    wr8(M7SEL, EMPTY_OUTSIDE);
    EndingGroundRecede();
    EndingCameraReset();
    EndingGroundAndSpritesOnly();
    MenuPaletteCopy(LISTS_BANK, VER(0x9754, 0x974C), COLOUR_ROW_12);
    MenuPaletteCopy(LISTS_BANK, VER(0x974C, 0x9744), COLOUR_ROW_13);
    EndingGroundColours();
    EndingColoursAlike();
    wr16(ground_matrix_a, 1);
    wr16(ground_matrix_d, 1);
    wr16(ending_ground_centre_x, 0x0008);
    wr16(ending_ground_centre_y, 0x0018);
    wr16(menu_layer1_across, 0xFFD8);
    wr16(menu_layer1_down, 0xFFD0);
    start_task(GROUP_FRONT, DRAW_AWAY);
    (void)inc8(menu_step);
    wr16(menu_wait_frames, 0x0096);
    start_task(GROUP_FRONT, at_EndingFlickerPairTask);
    EndingLightenStart();
}

/*
 * @routine C3:D096 EndingSceneRecedeEnd
 * WHAT IT DOES: Once the receding scene has had its time, starts its colours fading and goes on to the fade
 * of the whole picture.
 * HOW: Does nothing until $20 is 0; then the state is 0, which waits for $78 frames more, and the two
 * colour fades are started.
 * WAITS: no; the wait is counted by the vertical blank.
 * Entry: nothing. Exit: nothing.
 */
void EndingSceneRecedeEnd(void)
{
    if (rd16(menu_wait_frames) != 0) {
        return;
    }
    wr8(menu_step, STATE_FADE_OUT);
    wr16(menu_wait_frames, 0x0078);
    EndingSceneToBlackHalf();
    EndingOwnNameFadeOut();
}
